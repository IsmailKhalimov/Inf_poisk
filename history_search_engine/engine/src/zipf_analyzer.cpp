#include "zipf_analyzer.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cmath>

FrequencyAnalyzer::FrequencyAnalyzer() : total_words(0) {}

void FrequencyAnalyzer::recordWord(const std::string& term) {
    int count = 0;
    if (word_frequencies.lookup(term, count)) {
        word_frequencies.put(term, count + 1);
    } else {
        word_frequencies.put(term, 1);
    }
    total_words++;
}

void FrequencyAnalyzer::exportCSV(const std::string& filename) {
    std::vector<WordCount> freq_list;
    
    word_frequencies.foreach([&freq_list](const std::string& term, const int& freq) {
        WordCount wc;
        wc.term = term;
        wc.frequency = freq;
        freq_list.push_back(wc);
    });
    
    std::sort(freq_list.begin(), freq_list.end(),
              [](const WordCount& a, const WordCount& b) {
                  return a.frequency > b.frequency;
              });
    
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cerr << "Cannot open file: " << filename << std::endl;
        return;
    }
    
    out << "rank,term,frequency,zipf_prediction,log_rank,log_frequency\n";
    
    int highest_freq = freq_list.empty() ? 1 : freq_list[0].frequency;
    
    for (size_t i = 0; i < freq_list.size() && i < 5000; ++i) {
        int rank = i + 1;
        double expected_freq = static_cast<double>(highest_freq) / rank;
        double rank_log = std::log10(rank);
        double freq_log = std::log10(freq_list[i].frequency);
        
        out << rank << ","
            << freq_list[i].term << ","
            << freq_list[i].frequency << ","
            << expected_freq << ","
            << rank_log << ","
            << freq_log << "\n";
    }
    
    out.close();
    std::cout << "Zipf analysis saved to: " << filename << std::endl;
}

void FrequencyAnalyzer::displayStats() {
    std::cout << "\n=== Zipf Law Statistics ===" << std::endl;
    std::cout << "Total terms processed: " << total_words << std::endl;
    std::cout << "Unique terms: " << word_frequencies.size() << std::endl;
    std::cout << "Vocabulary richness: " 
              << (100.0 * word_frequencies.size() / total_words) << "%" << std::endl;
}
