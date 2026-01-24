// HtmlParser.cpp
#include "HtmlParser.h"
#include <algorithm>
#include <iostream>
#include <stack>
#include <cctype>

std::unique_ptr<Node> HtmlParser::parse(const std::string& html) {
    auto root = std::make_unique<Node>("document");
    std::stack<Node*> elementStack;
    elementStack.push(root.get());

    size_t pos = 0;
    while (pos < html.length()) {
        // Skip whitespace
        while (pos < html.length() && std::isspace(html[pos])) pos++;

        if (pos >= html.length()) break;

        if (html[pos] == '<') {
            if (pos + 1 < html.length() && html[pos + 1] == '/') {
                // Closing tag
                size_t endPos = html.find('>', pos);
                if (endPos != std::string::npos) {
                    std::string tagName = html.substr(pos + 2, endPos - pos - 2);
                    // Remove whitespace from tag name
                    tagName.erase(tagName.begin(), std::find_if(tagName.begin(), tagName.end(), [](int ch) { return !std::isspace(ch); }));
                    tagName.erase(std::find_if(tagName.rbegin(), tagName.rend(), [](int ch) { return !std::isspace(ch); }).base(), tagName.end());

                    // Pop elements until we find the matching opening tag
                    while (!elementStack.empty() && elementStack.top()->tag != tagName) {
                        elementStack.pop();
                    }
                    if (!elementStack.empty()) {
                        elementStack.pop();
                    }
                    pos = endPos + 1;
                }
            } else if (pos + 1 < html.length() && html[pos + 1] == '!') {
                // Comment or DOCTYPE - skip
                size_t endPos = html.find('>', pos);
                if (endPos != std::string::npos) {
                    pos = endPos + 1;
                } else {
                    pos++;
                }
            } else {
                // Opening tag
                size_t endPos = html.find('>', pos);
                if (endPos != std::string::npos) {
                    std::string tagContent = html.substr(pos + 1, endPos - pos - 1);
                    bool selfClosing = false;

                    // Check for self-closing tag
                    if (!tagContent.empty() && tagContent.back() == '/') {
                        selfClosing = true;
                        tagContent = tagContent.substr(0, tagContent.length() - 1);
                    }

                    // Parse tag name and attributes
                    size_t spacePos = tagContent.find(' ');
                    std::string tagName = tagContent.substr(0, spacePos);
                    std::map<std::string, std::string> attributes;

                    if (spacePos != std::string::npos) {
                        std::string attrString = tagContent.substr(spacePos + 1);
                        parseAttributes(attrString, attributes);
                    }

                    // Create new node with smart pointer
                    auto newNode = std::make_unique<Node>(tagName);
                    newNode->attributes = attributes;
                    Node* newNodePtr = newNode.get();

                    // Add to parent using safe method
                    if (!elementStack.empty()) {
                        elementStack.top()->addChild(std::move(newNode));
                    }

                    // Push to stack unless self-closing
                    if (!selfClosing && !isSelfClosingTag(tagName)) {
                        elementStack.push(newNodePtr);
                    }

                    pos = endPos + 1;
                }
            }
        } else {
            // Text content
            size_t endPos = html.find('<', pos);
            if (endPos == std::string::npos) endPos = html.length();

            std::string text = html.substr(pos, endPos - pos);
            // Trim whitespace
            text.erase(text.begin(), std::find_if(text.begin(), text.end(), [](int ch) { return !std::isspace(ch); }));
            text.erase(std::find_if(text.rbegin(), text.rend(), [](int ch) { return !std::isspace(ch); }).base(), text.end());

            if (!text.empty() && !elementStack.empty()) {
                Node* current = elementStack.top();
                
                // Handle script tag content
                if (current->tag == "script") {
                    jsCode.push_back(text);
                } else {
                    // Create text node or add to current element
                    if (!current->text.empty()) {
                        current->text += " ";
                    }
                    current->text += text;
                }
            }

            pos = endPos;
        }
    }

    return root;
}

void HtmlParser::parseAttributes(const std::string& attrString, std::map<std::string, std::string>& attributes) {
    size_t pos = 0;
    while (pos < attrString.length()) {
        // Skip whitespace
        while (pos < attrString.length() && std::isspace(attrString[pos])) pos++;
        if (pos >= attrString.length()) break;

        // Find attribute name
        size_t equalsPos = attrString.find('=', pos);
        if (equalsPos == std::string::npos) break;

        std::string attrName = attrString.substr(pos, equalsPos - pos);
        // Trim whitespace
        attrName.erase(attrName.begin(), std::find_if(attrName.begin(), attrName.end(), [](int ch) { return !std::isspace(ch); }));
        attrName.erase(std::find_if(attrName.rbegin(), attrName.rend(), [](int ch) { return !std::isspace(ch); }).base(), attrName.end());

        pos = equalsPos + 1;

        // Skip whitespace
        while (pos < attrString.length() && std::isspace(attrString[pos])) pos++;

        // Find attribute value
        char quote = '\0';
        if (pos < attrString.length() && (attrString[pos] == '"' || attrString[pos] == '\'')) {
            quote = attrString[pos];
            pos++;
        }

        size_t endPos;
        if (quote) {
            endPos = attrString.find(quote, pos);
        } else {
            endPos = attrString.find(' ', pos);
            if (endPos == std::string::npos) endPos = attrString.length();
        }

        if (endPos != std::string::npos) {
            std::string attrValue = attrString.substr(pos, endPos - pos);
            attributes[attrName] = attrValue;
            pos = (quote ? endPos + 1 : endPos);
        }
    }
}

bool HtmlParser::isSelfClosingTag(const std::string& tagName) {
    static const std::vector<std::string> selfClosingTags = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr"
    };

    for (const auto& tag : selfClosingTags) {
        if (tag == tagName) return true;
    }
    return false;
}