#include "mongo_reader.h"
#include "json_reader.h"
#include <iostream>
#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <bsoncxx/json.hpp>

std::vector<RawDocument> MongoDocumentLoader::loadFromDatabase(
    const std::string& uri,
    const std::string& db_name,
    const std::string& collection_name) {
    
    std::vector<RawDocument> documents;
    
    try {
        static mongocxx::instance instance{};
        
        mongocxx::client client{mongocxx::uri{uri}};
        auto db = client[db_name];
        auto collection = db[collection_name];
        
        std::cout << "Connected to MongoDB: " << uri << std::endl;
        
        int64_t total = collection.count_documents({});
        std::cout << "Total documents in collection: " << total << std::endl;
        
        auto cursor = collection.find({});
        
        int processed = 0;
        for (auto&& doc : cursor) {
            RawDocument data;
            
            auto url_elem = doc["url"];
            if (url_elem && url_elem.type() == bsoncxx::type::k_utf8) {
                data.url = std::string(url_elem.get_utf8().value);
            }
            
            auto html_elem = doc["html_content"];
            if (html_elem && html_elem.type() == bsoncxx::type::k_utf8) {
                data.markup_content = std::string(html_elem.get_utf8().value);
            }
            
            auto source_elem = doc["source"];
            if (source_elem && source_elem.type() == bsoncxx::type::k_utf8) {
                data.source = std::string(source_elem.get_utf8().value);
            }
            
            if (!data.url.empty() && !data.markup_content.empty()) {
                documents.push_back(data);
                processed++;
                
                if (processed % 1000 == 0) {
                    std::cout << "Loaded " << processed << "/" << total << " documents" << std::endl;
                }
            }
        }
        
        std::cout << "Successfully loaded " << documents.size() << " documents from MongoDB" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "MongoDB error: " << e.what() << std::endl;
    }
    
    return documents;
}

std::string MongoDocumentLoader::convertEntities(const std::string& text) {
    std::string result = text;
    
    struct EntityMapping {
        std::string encoded;
        std::string decoded;
    };
    
    std::vector<EntityMapping> entities = {
        {"&nbsp;", " "},
        {"&amp;", "&"},
        {"&lt;", "<"},
        {"&gt;", ">"},
        {"&quot;", "\""},
        {"&#39;", "'"},
        {"&mdash;", "—"},
        {"&ndash;", "–"}
    };
    
    for (const auto& entity : entities) {
        size_t pos = 0;
        while ((pos = result.find(entity.encoded, pos)) != std::string::npos) {
            result.replace(pos, entity.encoded.length(), entity.decoded);
            pos += entity.decoded.length();
        }
    }
    
    return result;
}

std::string MongoDocumentLoader::removeMarkup(const std::string& html) {
    std::string result;
    bool inside_element = false;
    bool inside_script = false;
    bool inside_style = false;
    
    for (size_t i = 0; i < html.length(); ++i) {
        if (html[i] == '<') {
            inside_element = true;
            
            if (i + 6 < html.length() && html.substr(i, 7) == "<script") {
                inside_script = true;
            } else if (i + 5 < html.length() && html.substr(i, 6) == "<style") {
                inside_style = true;
            }
        } else if (html[i] == '>') {
            inside_element = false;
            
            if (i >= 8 && html.substr(i - 8, 9) == "</script>") {
                inside_script = false;
            } else if (i >= 7 && html.substr(i - 7, 8) == "</style>") {
                inside_style = false;
            }
            
            result += " ";
        } else if (!inside_element && !inside_script && !inside_style) {
            result += html[i];
        }
    }
    
    return convertEntities(result);
}
