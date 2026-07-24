// CssParser.h
#pragma once
#include "Node.h"
#include "CssRule.h"
#include <vector>
#include <string>
#include <map>

class CssParser {
public:
    void apply(Node* root, const std::string& css);
    std::vector<CssRule> parse(const std::string& css);
    void applyRules(Node* root, const std::vector<CssRule>& rules);

private:
    void parseRule(const std::string& ruleText, CssRule& rule);
    std::vector<std::string> parseSelectors(const std::string& selectorString);
    std::map<std::string, std::string> parseProperties(const std::string& propertyString);
    bool matchesSelector(const Node* element, const std::string& selector) const;
    void parseCssBlocksInternal(const std::string& text, std::vector<CssRule>& rules, int viewportWidth, const std::string& mediaQuery = "");
    void applyRulesRecursive(Node* node, const std::vector<CssRule>& rules);
    void applyDisplayProperty(Node* node, const std::string& displayValue);
};
