// HtmlParser.cpp
#include "HtmlParser.h"
#include <algorithm>
#include <iostream>
#include <stack>
#include <cctype>
#include <unordered_set>

namespace {
std::string toLowerCopy(const std::string& value) {
    std::string out = value;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return out;
}

bool isBlockTag(const std::string& tagName) {
    static const std::unordered_set<std::string> blockTags = {
        "address", "article", "aside", "blockquote", "body", "button", "canvas", "dd", "div", "dl", "dt",
        "fieldset", "figcaption", "figure", "footer", "form", "h1", "h2", "h3", "h4", "h5", "h6",
        "header", "hr", "html", "li", "main", "nav", "ol", "p", "pre", "section", "table", "tbody",
        "td", "tfoot", "th", "thead", "tr", "ul", "video"
    };
    return blockTags.count(toLowerCopy(tagName)) > 0;
}

bool isInlineTag(const std::string& tagName) {
    static const std::unordered_set<std::string> inlineTags = {
        "a", "b", "br", "code", "em", "i", "img", "input", "label", "span", "strong", "sub", "sup",
        "textarea", "time", "u", "select", "option"
    };
    return inlineTags.count(toLowerCopy(tagName)) > 0;
}
}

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
                    if (!tagContent.empty() && tagContent.back() == '/') {
                        selfClosing = true;
                        tagContent = tagContent.substr(0, tagContent.length() - 1);
                    }

                    // Handle attributes with no value (e.g. disabled, checked)
                    std::string tagName = tagContent;
                    std::map<std::string, std::string> attributes;
                    size_t firstSpace = tagContent.find(' ');
                    size_t firstTab = tagContent.find('\t');
                    size_t firstNewline = tagContent.find('\n');
                    size_t split = std::string::npos;
                    if (firstSpace != std::string::npos) split = firstSpace;
                    if (firstTab != std::string::npos && (split == std::string::npos || firstTab < split)) split = firstTab;
                    if (firstNewline != std::string::npos && (split == std::string::npos || firstNewline < split)) split = firstNewline;
                    if (split != std::string::npos) {
                        tagName = tagContent.substr(0, split);
                        parseAttributes(tagContent.substr(split + 1), attributes);
                    }
                    if (tagName.empty()) {
                        tagName = "div";
                    }

                    // Normalize tag name and ignore invalid tokens
                    tagName.erase(tagName.begin(), std::find_if(tagName.begin(), tagName.end(), [](int ch) { return !std::isspace(ch); }));
                    tagName.erase(std::find_if(tagName.rbegin(), tagName.rend(), [](int ch) { return !std::isspace(ch); }).base(), tagName.end());
                    if (!tagName.empty()) {
                        if (tagName.find('/') != std::string::npos) {
                            tagName = tagName.substr(0, tagName.find('/'));
                        }
                    }

                    // Create new node with smart pointer
                    auto newNode = std::make_unique<Node>(tagName);
                    newNode->attributes = attributes;
                    if (isBlockTag(tagName)) {
                        newNode->display_type = BLOCK;
                    } else if (isInlineTag(tagName)) {
                        newNode->display_type = INLINE;
                    } else {
                        newNode->display_type = BLOCK;
                    }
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
                    // Preserve text for elements like th/td/button/input values.
                    if (current->tag == "input" || current->tag == "button") {
                        current->text = text;
                    } else {
                        if (!current->text.empty()) {
                            current->text += " ";
                        }
                        current->text += text;
                    }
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
        while (pos < attrString.length() && std::isspace(static_cast<unsigned char>(attrString[pos]))) pos++;
        if (pos >= attrString.length()) break;

        size_t nameStart = pos;
        while (pos < attrString.length() && !std::isspace(static_cast<unsigned char>(attrString[pos])) && attrString[pos] != '=' && attrString[pos] != '/') {
            ++pos;
        }

        std::string attrName = attrString.substr(nameStart, pos - nameStart);
        attrName.erase(attrName.begin(), std::find_if(attrName.begin(), attrName.end(), [](int ch) { return !std::isspace(ch); }));
        attrName.erase(std::find_if(attrName.rbegin(), attrName.rend(), [](int ch) { return !std::isspace(ch); }).base(), attrName.end());
        if (attrName.empty()) {
            if (pos < attrString.length() && attrString[pos] == '/') ++pos;
            continue;
        }

        while (pos < attrString.length() && std::isspace(static_cast<unsigned char>(attrString[pos]))) pos++;
        if (pos < attrString.length() && attrString[pos] == '=') {
            ++pos;
            while (pos < attrString.length() && std::isspace(static_cast<unsigned char>(attrString[pos]))) pos++;

            char quote = '\0';
            if (pos < attrString.length() && (attrString[pos] == '"' || attrString[pos] == '\'')) {
                quote = attrString[pos];
                ++pos;
            }

            size_t valueStart = pos;
            size_t valueEnd = pos;
            while (valueEnd < attrString.length() && ((quote && attrString[valueEnd] != quote) || (!quote && !std::isspace(static_cast<unsigned char>(attrString[valueEnd]))))) {
                ++valueEnd;
            }
            if (valueStart < attrString.length()) {
                std::string attrValue = attrString.substr(valueStart, valueEnd - valueStart);
                attributes[attrName] = attrValue;
                pos = (quote ? valueEnd + 1 : valueEnd);
            }
        } else {
            attributes[attrName] = "true";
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