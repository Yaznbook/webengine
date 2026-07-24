// Node.cpp
#include "Node.h"
#include <algorithm>
#include <cctype>
#include <sstream>

std::vector<std::string> Node::getClasses() const {
    std::vector<std::string> classes;
    std::string classAttr = getClass();
    std::stringstream ss(classAttr);
    std::string item;
    while (std::getline(ss, item, ' ')) {
        if (!item.empty()) classes.push_back(item);
    }
    return classes;
}

bool Node::hasClass(const std::string& className) const {
    if (className.empty()) return false;
    for (const auto& cls : getClasses()) {
        if (cls == className) return true;
    }
    return false;
}

std::string Node::getDisplayText() const {
    if (tag == "input") {
        if (hasAttribute("value")) return getAttribute("value");
        if (hasAttribute("placeholder")) return getAttribute("placeholder");
        return "input";
    }

    if (tag == "button") {
        if (!text.empty()) return text;
        if (hasAttribute("value")) return getAttribute("value");
        return "Button";
    }

    if (tag == "img") {
        if (hasAttribute("alt")) return getAttribute("alt");
        return "Image";
    }

    if (tag == "textarea" || tag == "option" || tag == "label" || tag == "select") {
        if (!text.empty()) return text;
    }

    std::string combined;
    if (!text.empty()) {
        combined = text;
    }

    for (const auto& child : children) {
        if (!child) continue;
        std::string childText = child->getDisplayText();
        if (!childText.empty()) {
            if (!combined.empty()) combined += " ";
            combined += childText;
        }
    }

    return combined;
}

bool Node::matchesSelector(const std::string& selector) const {
    if (selector.empty()) return false;

    std::string normalized = selector;
    size_t pseudoPos = normalized.find(':');
    if (pseudoPos != std::string::npos) {
        normalized = normalized.substr(0, pseudoPos);
    }

    std::vector<std::string> parts;
    std::string part;
    for (char ch : normalized) {
        if (std::isspace(static_cast<unsigned char>(ch)) || ch == '>') {
            if (!part.empty()) {
                parts.push_back(part);
                part.clear();
            }
        } else {
            part.push_back(ch);
        }
    }
    if (!part.empty()) {
        parts.push_back(part);
    }
    if (parts.empty()) {
        parts.push_back(normalized);
    }
    if (parts.empty()) return false;

    auto matchesSimpleSelector = [](const Node* node, const std::string& simpleSelector) {
        std::string simple = simpleSelector;
        if (simple.empty()) return false;

        std::string tagName;
        std::string id;
        std::vector<std::string> classes;
        std::string token;
        bool readingTag = true;

        for (size_t i = 0; i < simple.size(); ++i) {
            char ch = simple[i];
            if (ch == '.') {
                if (!token.empty()) {
                    if (tagName.empty() && readingTag) tagName = token;
                    else if (id.empty() && token.find_first_not_of("0123456789") == std::string::npos) {}
                    token.clear();
                }
                readingTag = false;
                size_t start = i + 1;
                size_t end = simple.find_first_of(".#", start);
                if (end == std::string::npos) end = simple.size();
                classes.push_back(simple.substr(start, end - start));
                i = end - 1;
            } else if (ch == '#') {
                if (!token.empty()) {
                    if (tagName.empty() && readingTag) tagName = token;
                    token.clear();
                }
                readingTag = false;
                size_t start = i + 1;
                size_t end = simple.find_first_of(".#", start);
                if (end == std::string::npos) end = simple.size();
                id = simple.substr(start, end - start);
                i = end - 1;
            } else if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '-' || ch == '_') {
                token.push_back(ch);
            } else {
                if (!token.empty()) {
                    if (tagName.empty() && readingTag) tagName = token;
                    token.clear();
                }
            }
        }

        if (!token.empty() && tagName.empty() && readingTag) tagName = token;

        if (!tagName.empty() && tagName != node->tag) return false;
        if (!id.empty() && node->getId() != id) return false;
        for (const auto& cls : classes) {
            if (!node->hasClass(cls)) return false;
        }
        return true;
    };

    const Node* current = this;
    for (int i = static_cast<int>(parts.size()) - 1; i >= 0; --i) {
        if (!matchesSimpleSelector(current, parts[i])) return false;
        if (i > 0) {
            current = current->parent;
            if (!current) return false;
        }
    }
    return true;
}
