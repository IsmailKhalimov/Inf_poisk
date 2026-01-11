#ifndef JSON_DOCUMENT_LOADER_H
#define JSON_DOCUMENT_LOADER_H

#include <string>
#include <vector>

struct RawDocument {
    std::string url;
    std::string markup_content;
    std::string source;
};

class JsonDocumentLoader {
public:
    static std::vector<RawDocument> loadFile(const std::string& filename);
    static std::string removeMarkup(const std::string& html);
    static std::string convertEntities(const std::string& text);
};

#endif
