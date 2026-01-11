#include "tokenizer.h"

TextSplitter::TextSplitter() : cumulative_len(0) {
    metrics.word_count = 0;
    metrics.mean_length = 0.0;
    metrics.distinct_count = 0;
}

bool TextSplitter::isCyrillicByte(unsigned char c) const {
    return (c >= 0xD0 && c <= 0xD1);
}

bool TextSplitter::isEnglishChar(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool TextSplitter::isNumeric(char c) const {
    return c >= '0' && c <= '9';
}

std::string TextSplitter::convertToLower(const std::string& str) const {
    std::string result;
    result.reserve(str.length());
    
    for (size_t i = 0; i < str.length(); ++i) {
        unsigned char c = str[i];
        
        if (c >= 'A' && c <= 'Z') {
            result += (c + 32);
        }
        else if (i + 1 < str.length()) {
            unsigned char next = str[i + 1];
            
            if (c == 0xD0 && next >= 0x90 && next <= 0xAF) {
                result += c;
                result += (next + 0x20);
                ++i;
            }
            else if (c == 0xD0 && next == 0x81) {
                result += "\xD1\x91";
                ++i;
            }
            else {
                result += c;
                if (isCyrillicByte(c)) {
                    result += next;
                    ++i;
                }
            }
        }
        else {
            result += c;
        }
    }
    
    return result;
}

std::vector<WordUnit> TextSplitter::split(const std::string& text) {
    std::vector<WordUnit> words;
    std::string buffer;
    size_t offset = 0;
    size_t i = 0;
    
    while (i < text.length()) {
        unsigned char c = text[i];
        
        if (c <= 32 || c == ',' || c == '.' || c == '!' || c == '?' ||
            c == ';' || c == ':' || c == '"' || c == '\'' || c == '(' ||
            c == ')' || c == '[' || c == ']' || c == '{' || c == '}' ||
            c == '<' || c == '>' || c == '/' || c == '\\' || c == '|' ||
            c == '=' || c == '+' || c == '*' || c == '&') {
            
            if (buffer.length() >= 2) {
                bool only_digits = true;
                for (char ch : buffer) {
                    if (!isNumeric(ch)) {
                        only_digits = false;
                        break;
                    }
                }
                
                if (!only_digits) {
                    WordUnit word;
                    word.text = convertToLower(buffer);
                    word.offset = offset;
                    words.push_back(word);
                    
                    cumulative_len += word.text.length();
                }
            }
            
            buffer.clear();
            offset = i + 1;
            ++i;
            continue;
        }
        
        if (c == 0xD0 || c == 0xD1) {
            if (i + 1 < text.length()) {
                buffer += text[i];
                buffer += text[i + 1];
                i += 2;
            } else {
                ++i;
            }
        }
        else if (isEnglishChar(c) || (isNumeric(c) && !buffer.empty()) || 
                 (c == '-' && !buffer.empty())) {
            buffer += text[i];
            ++i;
        }
        else {
            if (buffer.length() >= 2) {
                bool only_digits = true;
                for (char ch : buffer) {
                    if (!isNumeric(ch)) {
                        only_digits = false;
                        break;
                    }
                }
                
                if (!only_digits) {
                    WordUnit word;
                    word.text = convertToLower(buffer);
                    word.offset = offset;
                    words.push_back(word);
                    
                    cumulative_len += word.text.length();
                }
            }
            
            buffer.clear();
            offset = i + 1;
            ++i;
        }
    }
    
    if (buffer.length() >= 2) {
        bool only_digits = true;
        for (char ch : buffer) {
            if (!isNumeric(ch)) {
                only_digits = false;
                break;
            }
        }
        
        if (!only_digits) {
            WordUnit word;
            word.text = convertToLower(buffer);
            word.offset = offset;
            words.push_back(word);
            
            cumulative_len += word.text.length();
        }
    }
    
    metrics.word_count += words.size();
    if (metrics.word_count > 0) {
        metrics.mean_length = static_cast<double>(cumulative_len) / metrics.word_count;
    }
    
    return words;
}

SplitterMetrics TextSplitter::fetchMetrics() const {
    return metrics;
}
