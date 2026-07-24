// CssParser.cpp
#include "CssParser.h"
#include "CssRule.h"
#include <sstream>
#include <algorithm>
#include <cctype>

void CssParser::apply(Node* root, const std::string& css) {
    auto rules = parse(css);
    applyRules(root, rules);
}

namespace {
std::string trimCss(const std::string& value) {
    auto start = std::find_if(value.begin(), value.end(), [](unsigned char ch) { return !std::isspace(ch); });
    if (start == value.end()) return "";
    auto end = std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base();
    return std::string(start, end);
}

size_t findMatchingBrace(const std::string& text, size_t openBrace) {
    int depth = 0;
    for (size_t i = openBrace; i < text.size(); ++i) {
        if (text[i] == '{') {
            ++depth;
        } else if (text[i] == '}') {
            --depth;
            if (depth == 0) return i;
        }
    }
    return std::string::npos;
}

bool matchesMediaQuery(const std::string& query, int viewportWidth) {
    std::string q = trimCss(query);
    if (q.empty()) return true;
    if (q.rfind("@media", 0) == 0) {
        q = trimCss(q.substr(6));
    }

    if (q.find("max-width") != std::string::npos) {
        size_t colon = q.find(':');
        if (colon != std::string::npos) {
            std::string value = trimCss(q.substr(colon + 1));
            if (!value.empty() && value.back() == 'p') value.pop_back();
            try { return viewportWidth <= std::stoi(value); } catch (...) { return true; }
        }
    }

    if (q.find("min-width") != std::string::npos) {
        size_t colon = q.find(':');
        if (colon != std::string::npos) {
            std::string value = trimCss(q.substr(colon + 1));
            if (!value.empty() && value.back() == 'p') value.pop_back();
            try { return viewportWidth >= std::stoi(value); } catch (...) { return true; }
        }
    }
    return true;
}

}

void CssParser::parseCssBlocksInternal(const std::string& text, std::vector<CssRule>& rules, int viewportWidth, const std::string& mediaQuery) {
    std::string cleaned;
    cleaned.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text.compare(i, 2, "/*") == 0) {
            size_t end = text.find("*/", i + 2);
            if (end == std::string::npos) break;
            i = end + 1;
        } else {
            cleaned.push_back(text[i]);
        }
    }

    size_t pos = 0;
    while (pos < cleaned.size()) {
        size_t openBrace = cleaned.find('{', pos);
        if (openBrace == std::string::npos) break;
        size_t closeBrace = findMatchingBrace(cleaned, openBrace);
        if (closeBrace == std::string::npos) break;

        std::string blockText = trimCss(cleaned.substr(pos, openBrace - pos));
        std::string body = cleaned.substr(openBrace + 1, closeBrace - openBrace - 1);
        if (blockText.rfind("@media", 0) == 0) {
            std::string query = blockText.substr(6);
            if (matchesMediaQuery(query, viewportWidth)) {
                parseCssBlocksInternal(body, rules, viewportWidth, query);
            }
        } else if (!blockText.empty()) {
            CssRule rule;
            rule.selectors = parseSelectors(blockText);
            rule.properties = parseProperties(body);
            if (!rule.selectors.empty()) {
                rules.push_back(rule);
            }
        }
        pos = closeBrace + 1;
    }
}

std::vector<CssRule> CssParser::parse(const std::string& css) {
    std::vector<CssRule> rules;
    parseCssBlocksInternal(css, rules, 900);
    return rules;
}

void CssParser::parseRule(const std::string& ruleText, CssRule& rule) {
    size_t bracePos = ruleText.find('{');
    if (bracePos == std::string::npos) return;

    std::string selectorPart = ruleText.substr(0, bracePos);
    std::string propertyPart = ruleText.substr(bracePos + 1);

    // Remove closing brace
    if (!propertyPart.empty() && propertyPart.back() == '}') {
        propertyPart = propertyPart.substr(0, propertyPart.length() - 1);
    }

    rule.selectors = parseSelectors(selectorPart);
    rule.properties = parseProperties(propertyPart);
}

std::vector<std::string> CssParser::parseSelectors(const std::string& selectorString) {
    std::vector<std::string> selectors;
    std::stringstream ss(selectorString);
    std::string selector;

    while (std::getline(ss, selector, ',')) {
        // Trim whitespace
        selector.erase(selector.begin(), std::find_if(selector.begin(), selector.end(), [](int ch) { return !std::isspace(ch); }));
        selector.erase(std::find_if(selector.rbegin(), selector.rend(), [](int ch) { return !std::isspace(ch); }).base(), selector.end());

        if (!selector.empty()) {
            selectors.push_back(selector);
        }
    }

    return selectors;
}

std::map<std::string, std::string> CssParser::parseProperties(const std::string& propertyString) {
    std::map<std::string, std::string> properties;
    std::stringstream ss(propertyString);
    std::string property;

    while (std::getline(ss, property, ';')) {
        size_t colonPos = property.find(':');
        if (colonPos != std::string::npos) {
            std::string name = trimCss(property.substr(0, colonPos));
            std::string value = trimCss(property.substr(colonPos + 1));

            if (!name.empty() && !value.empty()) {
                properties[name] = value;
                if (name == "background") {
                    properties["background-color"] = value;
                }
                if (name == "border") {
                    properties["border-width"] = value;
                }
            }
        }
    }

    return properties;
}

bool CssParser::matchesSelector(const Node* element, const std::string& selector) const {
    return element->matchesSelector(selector);
}

void CssParser::applyRules(Node* root, const std::vector<CssRule>& rules) {
    applyRulesRecursive(root, rules);
}

void CssParser::applyRulesRecursive(Node* node, const std::vector<CssRule>& rules) {
    if (!node) return;

    // Apply matching rules to this node
    for (const auto& rule : rules) {
        if (rule.matchesElement(node)) {
            for (const auto& prop : rule.properties) {
                node->style.props[prop.first] = prop.second;
                if (prop.first == "display") {
                    applyDisplayProperty(node, prop.second);
                }
            }
        }
    }

    // Inline styles from HTML attributes should override CSS rules.
    if (node->hasAttribute("style")) {
        std::stringstream styleStream(node->getAttribute("style"));
        std::string declaration;
        while (std::getline(styleStream, declaration, ';')) {
            std::size_t colonPos = declaration.find(':');
            if (colonPos != std::string::npos) {
                std::string propName = trimCss(declaration.substr(0, colonPos));
                std::string propValue = trimCss(declaration.substr(colonPos + 1));
                if (!propName.empty() && !propValue.empty()) {
                    node->style.props[propName] = propValue;
                    if (propName == "display") {
                        applyDisplayProperty(node, propValue);
                    }
                }
            }
        }
    }

    // Recursively apply to children
    for (const auto& child : node->children) {
        applyRulesRecursive(child.get(), rules);
    }
}

void CssParser::applyDisplayProperty(Node* node, const std::string& displayValue) {
    if (displayValue == "block") {
        node->display_type = BLOCK;
    } else if (displayValue == "inline") {
        node->display_type = INLINE;
    } else if (displayValue == "none") {
        node->display_type = NONE;
    }
    // Default to BLOCK if not specified or invalid
    else {
        node->display_type = BLOCK;
    }
}
