#include "inverted_index.h"
#include <fstream>
#include <iostream>

ReverseIndex::ReverseIndex() : doc_count(0) {}

void ReverseIndex::insertDocument(const std::string& doc_id, const std::vector<WordUnit>& words) {
    indexed_docs.push_back(doc_id);
    doc_count++;
    
    CustomHashMap<int> word_frequency;
    
    for (const auto& word : words) {
        int freq = 0;
        if (word_frequency.lookup(word.text, freq)) {
            word_frequency.put(word.text, freq + 1);
        } else {
            word_frequency.put(word.text, 1);
        }
    }
    
    word_frequency.foreach([this, &doc_id](const std::string& term, const int& freq) {
        TermEntry entry;
        if (term_index.lookup(term, entry)) {
            entry.document_refs.push_back(doc_id);
            entry.term_counts.push_back(freq);
            term_index.put(term, entry);
        } else {
            TermEntry new_entry;
            new_entry.document_refs.push_back(doc_id);
            new_entry.term_counts.push_back(freq);
            term_index.put(term, new_entry);
        }
    });
}

TermEntry* ReverseIndex::fetchTermEntry(const std::string& term) {
    return term_index.fetch(term);
}

size_t ReverseIndex::vocabularyCount() const {
    return term_index.size();
}

size_t ReverseIndex::documentCount() const {
    return doc_count;
}

void ReverseIndex::serialize(const std::string& filename) {
    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "Cannot open file for writing: " << filename << std::endl;
        return;
    }
    
    size_t num_docs = indexed_docs.size();
    out.write(reinterpret_cast<const char*>(&num_docs), sizeof(size_t));
    
    for (const auto& doc : indexed_docs) {
        size_t len = doc.length();
        out.write(reinterpret_cast<const char*>(&len), sizeof(size_t));
        out.write(doc.c_str(), len);
    }
    
    size_t vocab_size = term_index.size();
    out.write(reinterpret_cast<const char*>(&vocab_size), sizeof(size_t));
    
    term_index.foreach([&out](const std::string& term, const TermEntry& entry) {
        size_t term_len = term.length();
        out.write(reinterpret_cast<const char*>(&term_len), sizeof(size_t));
        out.write(term.c_str(), term_len);
        
        size_t posting_count = entry.document_refs.size();
        out.write(reinterpret_cast<const char*>(&posting_count), sizeof(size_t));
        
        for (size_t i = 0; i < posting_count; ++i) {
            size_t doc_len = entry.document_refs[i].length();
            out.write(reinterpret_cast<const char*>(&doc_len), sizeof(size_t));
            out.write(entry.document_refs[i].c_str(), doc_len);
            
            int freq = entry.term_counts[i];
            out.write(reinterpret_cast<const char*>(&freq), sizeof(int));
        }
    });
    
    out.close();
    std::cout << "Index saved to: " << filename << std::endl;
}

void ReverseIndex::deserialize(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open()) {
        std::cerr << "Cannot open file for reading: " << filename << std::endl;
        return;
    }
    
    size_t num_docs;
    in.read(reinterpret_cast<char*>(&num_docs), sizeof(size_t));
    
    indexed_docs.clear();
    for (size_t i = 0; i < num_docs; ++i) {
        size_t len;
        in.read(reinterpret_cast<char*>(&len), sizeof(size_t));
        
        std::string doc;
        doc.resize(len);
        in.read(&doc[0], len);
        indexed_docs.push_back(doc);
    }
    
    doc_count = indexed_docs.size();
    
    size_t vocab_size;
    in.read(reinterpret_cast<char*>(&vocab_size), sizeof(size_t));
    
    for (size_t i = 0; i < vocab_size; ++i) {
        size_t term_len;
        in.read(reinterpret_cast<char*>(&term_len), sizeof(size_t));
        
        std::string term;
        term.resize(term_len);
        in.read(&term[0], term_len);
        
        size_t posting_count;
        in.read(reinterpret_cast<char*>(&posting_count), sizeof(size_t));
        
        TermEntry entry;
        for (size_t j = 0; j < posting_count; ++j) {
            size_t doc_len;
            in.read(reinterpret_cast<char*>(&doc_len), sizeof(size_t));
            
            std::string doc_id;
            doc_id.resize(doc_len);
            in.read(&doc_id[0], doc_len);
            
            int freq;
            in.read(reinterpret_cast<char*>(&freq), sizeof(int));
            
            entry.document_refs.push_back(doc_id);
            entry.term_counts.push_back(freq);
        }
        
        term_index.put(term, entry);
    }
    
    in.close();
    std::cout << "Index loaded from: " << filename << std::endl;
}
