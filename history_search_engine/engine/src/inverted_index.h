#ifndef REVERSE_INDEX_H
#define REVERSE_INDEX_H

#include <string>
#include <vector>
#include "hash_table.h"
#include "tokenizer.h"

struct TermEntry {
    std::vector<std::string> document_refs;
    std::vector<int> term_counts;
};

class ReverseIndex {
private:
    CustomHashMap<TermEntry> term_index;
    std::vector<std::string> indexed_docs;
    size_t doc_count;
    
public:
    ReverseIndex();
    void insertDocument(const std::string& doc_id, const std::vector<WordUnit>& words);
    TermEntry* fetchTermEntry(const std::string& term);
    size_t vocabularyCount() const;
    size_t documentCount() const;
    void serialize(const std::string& filename);
    void deserialize(const std::string& filename);
};

#endif
