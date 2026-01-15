// Node.h
#pragma once
#include <string>
#include <vector>
#include <map>
#include <unordered_map>

struct Style {
    std::map<std::string, std::string> props;
};

struct Node {
    std::string tag;
    std::string text;
    std::map<std::string, std::string> attributes;
    Style style;
    Node* parent;
    std::vector<Node*> children;

    Node() : parent(nullptr) {}
    Node(const std::string& t) : tag(t), parent(nullptr) {}
    ~Node() {
        // Recursively delete all children to prevent memory leaks
        for (auto* child : children) {
            delete child;
        }
        children.clear();
    }

    // Helper methods for Chromium-like behavior
    std::string getAttribute(const std::string& name) const {
        auto it = attributes.find(name);
        return it != attributes.end() ? it->second : "";
    }

    void setAttribute(const std::string& name, const std::string& value) {
        attributes[name] = value;
    }

    bool hasAttribute(const std::string& name) const {
        return attributes.find(name) != attributes.end();
    }

    std::string getId() const { return getAttribute("id"); }
    std::string getClass() const { return getAttribute("class"); }

    // Check if node matches CSS selector
    bool matchesSelector(const std::string& selector) const;

    // Prevent copying to avoid double deletion issues
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
};
