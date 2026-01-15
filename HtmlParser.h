// HtmlParser.h
#pragma once
#include "Node.h"
#include <map>

class HtmlParser {
public:
    Node* parse(const std::string& html);

private:
    void parseAttributes(const std::string& attrString, std::map<std::string, std::string>& attributes);
    bool isSelfClosingTag(const std::string& tagName);
};
