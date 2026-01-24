// Node.cpp
#include "Node.h"
#include <algorithm>

bool Node::matchesSelector(const std::string& selector) const {
    // Simple selector matching - supports tag, #id, .class
    if (selector.empty()) return false;

    if (selector[0] == '#') {
        // ID selector
        return getId() == selector.substr(1);
    } else if (selector[0] == '.') {
        // Class selector - check if class contains the selector
        std::string nodeClass = getClass();
        std::string className = selector.substr(1);
        return nodeClass.find(className) != std::string::npos;
    } else {
        // Tag selector
        return tag == selector;
    }
}
