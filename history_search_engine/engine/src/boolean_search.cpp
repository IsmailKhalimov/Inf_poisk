#include "boolean_search.h"
#include <algorithm>
#include <sstream>
#include <cctype>

LogicalQueryProcessor::LogicalQueryProcessor(ReverseIndex* idx, WordNormalizer* norm) 
    : term_index(idx), normalizer(norm) {}

std::vector<SearchToken> LogicalQueryProcessor::tokenizeQuery(const std::string& query) {
    std::vector<SearchToken> tokens;
    std::istringstream iss(query);
    std::string word;
    LogicOp active_operator = LogicOp::NONE;
    
    while (iss >> word) {
        std::string upper = word;
        std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
        
        if (upper == "AND") {
            active_operator = LogicOp::AND;
        } else if (upper == "OR") {
            active_operator = LogicOp::OR;
        } else if (upper == "NOT") {
            active_operator = LogicOp::NOT;
        } else {
            SearchToken token;
            token.term = word;
            token.op = active_operator;
            tokens.push_back(token);
            active_operator = LogicOp::AND;
        }
    }
    
    return tokens;
}

std::vector<std::string> LogicalQueryProcessor::computeIntersection(
    const std::vector<std::string>& a,
    const std::vector<std::string>& b) {
    
    std::vector<std::string> result;
    size_t i = 0, j = 0;
    
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            result.push_back(a[i]);
            ++i; ++j;
        } else if (a[i] < b[j]) {
            ++i;
        } else {
            ++j;
        }
    }
    
    return result;
}

std::vector<std::string> LogicalQueryProcessor::computeUnion(
    const std::vector<std::string>& a,
    const std::vector<std::string>& b) {
    
    std::vector<std::string> result;
    size_t i = 0, j = 0;
    
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            result.push_back(a[i]);
            ++i; ++j;
        } else if (a[i] < b[j]) {
            result.push_back(a[i]);
            ++i;
        } else {
            result.push_back(b[j]);
            ++j;
        }
    }
    
    while (i < a.size()) result.push_back(a[i++]);
    while (j < b.size()) result.push_back(b[j++]);
    
    return result;
}

std::vector<std::string> LogicalQueryProcessor::computeDifference(
    const std::vector<std::string>& a,
    const std::vector<std::string>& b) {
    
    std::vector<std::string> result;
    size_t i = 0, j = 0;
    
    while (i < a.size()) {
        if (j >= b.size() || a[i] < b[j]) {
            result.push_back(a[i]);
            ++i;
        } else if (a[i] == b[j]) {
            ++i; ++j;
        } else {
            ++j;
        }
    }
    
    return result;
}

std::vector<std::string> LogicalQueryProcessor::processTokens(
    const std::vector<SearchToken>& tokens) {
    
    if (tokens.empty()) return {};
    
    std::vector<std::string> result;
    
    for (const auto& token : tokens) {
        std::string normalized = normalizer->normalize(token.term);
        
        TermEntry* entry = term_index->fetchTermEntry(normalized);
        if (!entry) continue;
        
        std::vector<std::string> matching_docs = entry->document_refs;
        std::sort(matching_docs.begin(), matching_docs.end());
        
        if (result.empty()) {
            if (token.op != LogicOp::NOT) {
                result = matching_docs;
            }
        } else {
            switch (token.op) {
                case LogicOp::AND:
                    result = computeIntersection(result, matching_docs);
                    break;
                case LogicOp::OR:
                    result = computeUnion(result, matching_docs);
                    break;
                case LogicOp::NOT:
                    result = computeDifference(result, matching_docs);
                    break;
                case LogicOp::NONE:
                    result = computeIntersection(result, matching_docs);
                    break;
            }
        }
    }
    
    return result;
}

std::vector<QueryMatch> LogicalQueryProcessor::find(const std::string& query) {
    auto query_tokens = tokenizeQuery(query);
    auto doc_ids = processTokens(query_tokens);
    
    std::vector<QueryMatch> results;
    for (const auto& doc_id : doc_ids) {
        QueryMatch match;
        match.url = doc_id;
        match.match_weight = 1;
        results.push_back(match);
    }
    
    return results;
}

std::vector<QueryMatch> LogicalQueryProcessor::findRanked(const std::string& query) {
    auto query_tokens = tokenizeQuery(query);
    auto doc_ids = processTokens(query_tokens);
    
    std::vector<QueryMatch> results;
    
    for (const auto& doc_id : doc_ids) {
        QueryMatch match;
        match.url = doc_id;
        match.match_weight = 0;
        
        for (const auto& token : query_tokens) {
            std::string normalized = normalizer->normalize(token.term);
            TermEntry* entry = term_index->fetchTermEntry(normalized);
            
            if (entry) {
                for (size_t i = 0; i < entry->document_refs.size(); ++i) {
                    if (entry->document_refs[i] == doc_id) {
                        match.match_weight += entry->term_counts[i];
                        break;
                    }
                }
            }
        }
        
        results.push_back(match);
    }
    
    std::sort(results.begin(), results.end(),
              [](const QueryMatch& a, const QueryMatch& b) {
                  return a.match_weight > b.match_weight;
              });
    
    return results;
}
