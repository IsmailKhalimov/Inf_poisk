#ifndef MONGO_DOCUMENT_LOADER_H
#define MONGO_DOCUMENT_LOADER_H

#include <string>
#include <vector>

struct RawDocument;

class MongoDocumentLoader {
public:
    static std::vector<RawDocument> loadFromDatabase(
        const std::string& uri,
        const std::string& db_name,
        const std::string& collection_name
    );
    static std::string removeMarkup(const std::string& html);
    static std::string convertEntities(const std::string& text);
};

#endif
