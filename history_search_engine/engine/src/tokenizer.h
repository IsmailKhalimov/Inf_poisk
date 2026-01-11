#ifndef TEXT_SPLITTER_H
#define TEXT_SPLITTER_H

#include <string>
#include <vector>

struct WordUnit {
    std::string text;
    size_t offset;
};

struct SplitterMetrics {
    size_t word_count;
    double mean_length;
    size_t distinct_count;
};

class TextSplitter {
private:
    SplitterMetrics metrics;
    size_t cumulative_len;
    
    bool isCyrillicByte(unsigned char c) const;
    bool isEnglishChar(char c) const;
    bool isNumeric(char c) const;
    std::string convertToLower(const std::string& str) const;
    
public:
    TextSplitter();
    std::vector<WordUnit> split(const std::string& text);
    SplitterMetrics fetchMetrics() const;
};

#endif
