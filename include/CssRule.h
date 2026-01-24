// CssRule.h
#pragma once
#include <string>
#include <vector>
#include <map>
#include "Node.h"

struct CssRule {
    std::vector<std::string> selectors;
    std::map<std::string, std::string> properties;

    bool matchesElement(const Node* element) const;
};
