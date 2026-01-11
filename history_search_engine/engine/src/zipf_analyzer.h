#ifndef FREQUENCY_ANALYZER_H
#define FREQUENCY_ANALYZER_H

#include <string>
#include <vector>
#include "hash_table.h"

struct WordCount {
    std::string term;
    int frequency;
};

class FrequencyAnalyzer {
private:
    CustomHashMap<int> word_frequencies;
    size_t total_words;
    
public:
    FrequencyAnalyzer();
    void recordWord(const std::string& term);
    void exportCSV(const std::string& filename);
    void displayStats();
};

#endif
