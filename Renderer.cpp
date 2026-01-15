// Renderer.cpp
#include "Renderer.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>

void Renderer::render(Node* root) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "                WebEngine Render Output" << std::endl;
    std::cout << "         (WebEngine HTML/CSS Engine)" << std::endl;
    std::cout << std::string(60, '=') << std::endl << std::endl;

    renderNode(root, 0);
    std::cout << "\n" << std::string(60, '=') << std::endl;
}

void Renderer::renderNode(Node* node, int depth) {
    if (!node) return;

    // Skip document root and html wrapper
    if (node->tag == "document" || node->tag == "html") {
        for (auto* child : node->children) {
            renderNode(child, depth);
        }
        return;
    }

    // Skip head and title
    if (node->tag == "head" || node->tag == "title") return;

    // Indentation for visual hierarchy (like browser dev tools)
    std::string indent(depth * 4, ' ');
    std::string branch = (depth > 0) ? "└── " : "";

    // Element type indicator
    std::string elementType = getElementType(node->tag);

    // Render element with computed styles
    std::cout << indent << branch << elementType << " " << node->tag;

    // Show attributes
    if (!node->attributes.empty()) {
        std::cout << " [";
        bool first = true;
        for (const auto& attr : node->attributes) {
            if (!first) std::cout << " ";
            std::cout << attr.first << "=\"" << attr.second << "\"";
            first = false;
        }
        std::cout << "]";
    }

    std::cout << std::endl;

    // Show special semantic information for certain elements
    showSemanticInfo(node, indent);

    // Show computed styles (like browser inspector)
    if (!node->style.props.empty()) {
        std::cout << indent << "    " << "Computed Styles:" << std::endl;
        for (const auto& prop : node->style.props) {
            std::cout << indent << "      " << std::left << std::setw(15)
                      << prop.first << ": " << prop.second << std::endl;
        }
    }

    // Render text content with styling indicators
    if (!node->text.empty()) {
        std::cout << indent << "    " << "Text: \"";
        // Show text with style indicators
        if (node->style.props.count("color")) {
            std::cout << "[" << node->style.props["color"] << "]";
        }
        std::cout << node->text << "\"" << std::endl;
    }

    // Render children
    for (size_t i = 0; i < node->children.size(); ++i) {
        renderNode(node->children[i], depth + 1);
    }

    // Add spacing between elements
    if (depth == 0 && !node->children.empty()) {
        std::cout << std::endl;
    }
}

void Renderer::showSemanticInfo(Node* node, const std::string& indent) {
    // Show special semantic information for certain elements
    if (node->tag == "a" && node->hasAttribute("href")) {
        std::cout << indent << "    " << "🔗 Links to: " << node->getAttribute("href") << std::endl;
    } else if (node->tag == "img") {
        if (node->hasAttribute("alt")) {
            std::cout << indent << "    " << "🖼️ Alt text: \"" << node->getAttribute("alt") << "\"" << std::endl;
        }
        if (node->hasAttribute("src")) {
            std::cout << indent << "    " << "📁 Source: " << node->getAttribute("src") << std::endl;
        }
    } else if (node->tag == "input") {
        std::string type = node->getAttribute("type");
        if (type.empty()) type = "text";
        std::cout << indent << "    " << "📝 Input type: " << type;
        if (node->hasAttribute("placeholder")) {
            std::cout << " (placeholder: \"" << node->getAttribute("placeholder") << "\")";
        }
        std::cout << std::endl;
    } else if (node->tag == "meta") {
        if (node->hasAttribute("name") && node->hasAttribute("content")) {
            std::cout << indent << "    " << "⚙️ " << node->getAttribute("name")
                      << ": " << node->getAttribute("content") << std::endl;
        }
    } else if (node->tag.substr(0, 1) == "h" && node->tag.size() == 2 && isdigit(node->tag[1])) {
        // Heading level indicator
        int level = node->tag[1] - '0';
        std::string headingIndicator(level, '#');
        std::cout << indent << "    " << "🏷️ Heading Level " << level << " (" << headingIndicator << ")" << std::endl;
    }
}

std::string Renderer::getElementType(const std::string& tag) {
    // Classify elements with semantic meaning like Chromium dev tools
    if (tag == "body") return "📄"; // Document body
    if (tag == "head") return "🎯"; // Document head
    if (tag.substr(0, 1) == "h" && tag.size() == 2 && isdigit(tag[1])) return "🏷️"; // Headings

    // Semantic layout elements
    if (tag == "div") return "📦"; // Generic container
    if (tag == "section") return "📑"; // Section
    if (tag == "article") return "📝"; // Article
    if (tag == "header") return "📋"; // Header
    if (tag == "footer") return "📄"; // Footer
    if (tag == "main") return "🎯"; // Main content
    if (tag == "aside") return "💭"; // Sidebar
    if (tag == "nav") return "🧭"; // Navigation

    // Text content elements
    if (tag == "p") return "📄"; // Paragraph
    if (tag == "span") return "🔤"; // Inline text
    if (tag == "strong" || tag == "b") return "💪"; // Strong emphasis
    if (tag == "em" || tag == "i") return "✨"; // Emphasis
    if (tag == "code") return "💻"; // Code
    if (tag == "mark") return "🔍"; // Marked text
    if (tag == "blockquote") return "💬"; // Blockquote

    // Interactive elements
    if (tag == "a") return "🔗"; // Link
    if (tag == "button") return "🔘"; // Button
    if (tag == "input") return "📝"; // Input

    // Media elements
    if (tag == "img") return "🖼️"; // Image
    if (tag == "video") return "🎬"; // Video
    if (tag == "audio") return "🎵"; // Audio

    // List elements
    if (tag == "ul" || tag == "ol") return "📋"; // List
    if (tag == "li") return "•"; // List item

    // Table elements
    if (tag == "table") return "📊"; // Table
    if (tag == "tr") return "➡️"; // Table row
    if (tag == "td" || tag == "th") return "📦"; // Table cell

    // Form elements
    if (tag == "form") return "📝"; // Form
    if (tag == "label") return "🏷️"; // Label

    // Metadata and embed
    if (tag == "meta" || tag == "link") return "⚙️"; // Metadata
    if (tag == "script") return "📜"; // Script
    if (tag == "style") return "🎨"; // Stylesheet

    // Special elements
    if (tag == "br") return "⏎"; // Line break
    if (tag == "hr") return "➖"; // Horizontal rule

    return "🏗️"; // Generic/unknown element
}
