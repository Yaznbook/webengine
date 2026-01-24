// CssParser.cpp
#include "CssParser.h"
#include "CssRule.h"
#include <sstream>
#include <algorithm>

void CssParser::apply(Node* root, const std::string& css) {
    auto rules = parse(css);
    applyRules(root, rules);
}

std::vector<CssRule> CssParser::parse(const std::string& css) {
    std::vector<CssRule> rules;
    std::stringstream ss(css);
    std::string line;
    std::string currentRule;

    while (std::getline(ss, line)) {
        // Remove comments
        size_t commentPos = line.find("/*");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        // Trim whitespace
        line.erase(line.begin(), std::find_if(line.begin(), line.end(), [](int ch) { return !std::isspace(ch); }));
        line.erase(std::find_if(line.rbegin(), line.rend(), [](int ch) { return !std::isspace(ch); }).base(), line.end());

        if (line.empty()) continue;

        currentRule += line;

        // Check if rule is complete (ends with '}')
        if (!currentRule.empty() && currentRule.back() == '}') {
            CssRule rule;
            parseRule(currentRule, rule);
            if (!rule.selectors.empty()) {
                rules.push_back(rule);
            }
            currentRule.clear();
        }
    }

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
            std::string name = property.substr(0, colonPos);
            std::string value = property.substr(colonPos + 1);

            // Trim whitespace
            name.erase(name.begin(), std::find_if(name.begin(), name.end(), [](int ch) { return !std::isspace(ch); }));
            name.erase(std::find_if(name.rbegin(), name.rend(), [](int ch) { return !std::isspace(ch); }).base(), name.end());

            value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](int ch) { return !std::isspace(ch); }));
            value.erase(std::find_if(value.rbegin(), value.rend(), [](int ch) { return !std::isspace(ch); }).base(), value.end());

            if (!name.empty() && !value.empty()) {
                properties[name] = value;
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
