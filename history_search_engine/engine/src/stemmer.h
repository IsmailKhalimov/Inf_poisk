#ifndef WORD_NORMALIZER_H
#define WORD_NORMALIZER_H

#include <string>
#include <vector>

class WordNormalizer {
private:
    struct SuffixPattern {
        std::string text;
        size_t min_root_len;
    };
    
    std::vector<SuffixPattern> perfective_endings;
    std::vector<SuffixPattern> reflexive_endings;
    std::vector<SuffixPattern> adjective_endings;
    std::vector<SuffixPattern> participle_endings;
    std::vector<SuffixPattern> verb_endings;
    std::vector<SuffixPattern> noun_endings;
    std::vector<SuffixPattern> superlative_endings;
    std::vector<SuffixPattern> derivational_endings;
    
    bool hasSuffix(const std::string& word, const std::string& suffix) const;
    bool stripSuffix(std::string& word, const std::vector<SuffixPattern>& suffixes) const;
    bool checkVowel(unsigned char c1, unsigned char c2) const;
    size_t locateRV(const std::string& word) const;
    void stripI(std::string& word) const;
    
public:
    WordNormalizer();
    std::string normalize(const std::string& word);
};

#endif
