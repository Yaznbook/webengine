// HtmlParser.h
#pragma once
#include "Node.h"
#include <map>
#include <memory>
#include <vector>

class HtmlParser {
public:
    std::unique_ptr<Node> parse(const std::string& html);
    const std::vector<std::string>& getJavaScriptCode() const { return jsCode; }

private:
    void parseAttributes(const std::string& attrString, std::map<std::string, std::string>& attributes);
    bool isSelfClosingTag(const std::string& tagName);
    std::vector<std::string> jsCode;  // Collect JavaScript from script tags
};
