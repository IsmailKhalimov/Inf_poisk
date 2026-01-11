#ifndef CUSTOM_HASH_MAP_H
#define CUSTOM_HASH_MAP_H

#include <vector>
#include <string>

template<typename V>
class CustomHashMap {
private:
    struct MapEntry {
        std::string key;
        V value;
        bool in_use;
        bool removed;
        
        MapEntry() : in_use(false), removed(false) {}
    };
    
    std::vector<MapEntry> data_table;
    size_t table_size;
    size_t entry_count;
    
    size_t primary_hash(const std::string& key) const {
        size_t h = 0;
        for (char c : key) {
            h = h * 37 + static_cast<unsigned char>(c);
        }
        return h % table_size;
    }
    
    size_t secondary_hash(const std::string& key) const {
        size_t h = 0;
        for (char c : key) {
            h = h * 53 + static_cast<unsigned char>(c);
        }
        return (h % (table_size - 1)) + 1;
    }
    
    void resize_table() {
        std::vector<MapEntry> old_data = data_table;
        table_size *= 2;
        data_table.clear();
        data_table.resize(table_size);
        entry_count = 0;
        
        for (const auto& entry : old_data) {
            if (entry.in_use && !entry.removed) {
                put(entry.key, entry.value);
            }
        }
    }
    
public:
    CustomHashMap(size_t initial_size = 16384) 
        : table_size(initial_size), entry_count(0) {
        data_table.resize(table_size);
    }
    
    void put(const std::string& key, const V& value) {
        if (entry_count * 2 >= table_size) {
            resize_table();
        }
        
        size_t h1 = primary_hash(key);
        size_t h2 = secondary_hash(key);
        size_t i = 0;
        
        while (i < table_size) {
            size_t idx = (h1 + i * h2) % table_size;
            
            if (!data_table[idx].in_use || data_table[idx].removed) {
                data_table[idx].key = key;
                data_table[idx].value = value;
                data_table[idx].in_use = true;
                data_table[idx].removed = false;
                entry_count++;
                return;
            }
            
            if (data_table[idx].key == key) {
                data_table[idx].value = value;
                return;
            }
            
            i++;
        }
    }
    
    bool lookup(const std::string& key, V& value) const {
        size_t h1 = primary_hash(key);
        size_t h2 = secondary_hash(key);
        size_t i = 0;
        
        while (i < table_size) {
            size_t idx = (h1 + i * h2) % table_size;
            
            if (!data_table[idx].in_use) {
                return false;
            }
            
            if (!data_table[idx].removed && data_table[idx].key == key) {
                value = data_table[idx].value;
                return true;
            }
            
            i++;
        }
        
        return false;
    }
    
    V* fetch(const std::string& key) {
        size_t h1 = primary_hash(key);
        size_t h2 = secondary_hash(key);
        size_t i = 0;
        
        while (i < table_size) {
            size_t idx = (h1 + i * h2) % table_size;
            
            if (!data_table[idx].in_use) {
                return nullptr;
            }
            
            if (!data_table[idx].removed && data_table[idx].key == key) {
                return &data_table[idx].value;
            }
            
            i++;
        }
        
        return nullptr;
    }
    
    size_t size() const { return entry_count; }
    
    template<typename Callback>
    void foreach(Callback callback) const {
        for (const auto& entry : data_table) {
            if (entry.in_use && !entry.removed) {
                callback(entry.key, entry.value);
            }
        }
    }
};

#endif
