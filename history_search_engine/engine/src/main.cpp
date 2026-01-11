#include "tokenizer.h"
#include "stemmer.h"
#include "inverted_index.h"
#include "boolean_search.h"
#include "zipf_analyzer.h"
#include "json_reader.h"
#include <iostream>
#include <chrono>

int main() {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "=== HISTORY SEARCH ENGINE ===" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    
    std::cout << "\nReading documents from: /app/data/documents.json" << std::endl;
    
    auto raw_docs = JsonDocumentLoader::loadFile("/app/data/documents.json");
    
    if (raw_docs.empty()) {
        std::cerr << "\nERROR: No documents found!" << std::endl;
        return 1;
    }
    
    std::cout << "\nSuccessfully loaded " << raw_docs.size() << " documents\n" << std::endl;
    
    TextSplitter word_processor;
    WordNormalizer word_normalizer;
    ReverseIndex reverse_idx;
    FrequencyAnalyzer frequency_analyzer;
    
    auto begin_time = std::chrono::high_resolution_clock::now();
    
    std::cout << "Processing documents..." << std::endl;
    
    for (size_t i = 0; i < raw_docs.size(); ++i) {
        const auto& doc = raw_docs[i];
        
        std::string plain_content = JsonDocumentLoader::removeMarkup(doc.markup_content);
        auto words = word_processor.split(plain_content);
        
        std::vector<WordUnit> normalized_words;
        for (auto& word : words) {
            std::string stem = word_normalizer.normalize(word.text);
            frequency_analyzer.recordWord(stem);
            
            WordUnit normalized_word;
            normalized_word.text = stem;
            normalized_word.offset = word.offset;
            normalized_words.push_back(normalized_word);
        }
        
        reverse_idx.insertDocument(doc.url, normalized_words);
        
        if ((i + 1) % 500 == 0) {
            std::cout << "✓ Processed " << (i + 1) << "/" << raw_docs.size() 
                      << " documents" << std::endl;
        }
    }
    
    auto finish_time = std::chrono::high_resolution_clock::now();
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        finish_time - begin_time).count();
    
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "=== INDEX STATISTICS ===" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "Vocabulary size: " << reverse_idx.vocabularyCount() << std::endl;
    std::cout << "Indexed documents: " << raw_docs.size() << std::endl;
    std::cout << "Processing time: " << elapsed_ms / 1000.0 << " seconds" << std::endl;
    
    std::cout << "\n💾 Saving results..." << std::endl;
    reverse_idx.serialize("/app/output/inverted_index.bin");
    frequency_analyzer.exportCSV("/app/output/zipf_analysis.csv");
    frequency_analyzer.displayStats();
    
    std::cout << "\n✅ Processing complete!" << std::endl;
    
    return 0;
}
