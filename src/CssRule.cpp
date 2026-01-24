// CssRule.cpp
#include "CssRule.h"
#include "Node.h"

bool CssRule::matchesElement(const Node* element) const {
    for (const auto& selector : selectors) {
        if (element->matchesSelector(selector)) {
            return true;
        }
    }
    return false; 
}
 