#ifndef LOGICAL_QUERY_PROCESSOR_H
#define LOGICAL_QUERY_PROCESSOR_H

#include <string>
#include <vector>
#include "inverted_index.h"
#include "stemmer.h"

enum class LogicOp {
    NONE,
    AND,
    OR,
    NOT
};

struct SearchToken {
    std::string term;
    LogicOp op;
};

struct QueryMatch {
    std::string url;
    int match_weight;
};

class LogicalQueryProcessor {
private:
    ReverseIndex* term_index;
    WordNormalizer* normalizer;
    
    std::vector<SearchToken> tokenizeQuery(const std::string& query);
    std::vector<std::string> computeIntersection(const std::vector<std::string>& a, 
                                       const std::vector<std::string>& b);
    std::vector<std::string> computeUnion(const std::vector<std::string>& a,
                                       const std::vector<std::string>& b);
    std::vector<std::string> computeDifference(const std::vector<std::string>& a,
                                        const std::vector<std::string>& b);
    std::vector<std::string> processTokens(const std::vector<SearchToken>& tokens);
    
public:
    LogicalQueryProcessor(ReverseIndex* idx, WordNormalizer* norm);
    std::vector<QueryMatch> find(const std::string& query);
    std::vector<QueryMatch> findRanked(const std::string& query);
};

#endif
