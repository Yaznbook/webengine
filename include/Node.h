// Node.h
#pragma once
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <gdk-pixbuf/gdk-pixbuf.h>

enum DisplayType {
    BLOCK,
    INLINE,
    NONE
};

struct Style {
    std::map<std::string, std::string> props;
};

struct Node {
    std::string tag;
    std::string text;
    std::map<std::string, std::string> attributes;
    Style style;
    Node* parent;  // Weak reference - parent owns children
    std::vector<std::unique_ptr<Node>> children;  // Smart pointers for memory safety
    GdkPixbuf* image_data; // For image elements
    DisplayType display_type;

    Node() : parent(nullptr), image_data(nullptr), display_type(BLOCK) {}
    Node(const std::string& t) : tag(t), parent(nullptr), image_data(nullptr), display_type(BLOCK) {}
    ~Node() = default;  // Smart pointers handle cleanup automatically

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
    std::vector<std::string> getClasses() const;
    bool hasClass(const std::string& className) const;
    std::string getDisplayText() const;

    // Check if node matches CSS selector
    bool matchesSelector(const std::string& selector) const;

    // Helper to add child safely
    Node* addChild(std::unique_ptr<Node> child) {
        if (child) {
            child->parent = this;
            Node* ptr = child.get();
            children.push_back(std::move(child));
            return ptr;
        }
        return nullptr;
    }

    // Prevent copying to avoid double deletion issues
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
};

// Type alias for convenience
using NodePtr = std::unique_ptr<Node>;
