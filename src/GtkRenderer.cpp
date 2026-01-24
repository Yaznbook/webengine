#include "GtkRenderer.h"
#include "Node.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gdk/gdk.h>
#include <iostream>
#include <algorithm>

GtkRenderer::GtkRenderer() {
    // Constructor - initialize any members if needed
}

// GtkRenderer destructor to clean up image cache
GtkRenderer::~GtkRenderer() {
    for (auto const& [key, val] : image_cache) {
        g_object_unref(val);
    }
    image_cache.clear();
}

void GtkRenderer::render(cairo_t* cr, Node* root) {
    double x = 40;
    double y = 40;
    renderNode(cr, root, x, y);
}

void GtkRenderer::loadImage(Node* node, const std::string& src) {
    if (image_cache.count(src)) {
        node->image_data = image_cache[src];
        return;
    }

    GError* error = nullptr;
    GdkPixbuf* pixbuf = gdk_pixbuf_new_from_file(src.c_str(), &error);

    if (error) {
        std::cerr << "Error loading image " << src << ": " << error->message << std::endl;
        g_error_free(error);
        node->image_data = nullptr;
        return;
    }

    // Resize image if width/height attributes are present
    int width = -1, height = -1;
    if (node->hasAttribute("width")) {
        try { width = std::stoi(node->getAttribute("width")); } catch (...) {} 
    }
    if (node->hasAttribute("height")) {
        try { height = std::stoi(node->getAttribute("height")); } catch (...) {} 
    }

    if (width != -1 && height != -1) {
        GdkPixbuf* scaled_pixbuf = gdk_pixbuf_scale_simple(pixbuf, width, height, GDK_INTERP_BILINEAR);
        g_object_unref(pixbuf);
        pixbuf = scaled_pixbuf;
    } else if (width != -1) { // Maintain aspect ratio if only width is given
        int original_width = gdk_pixbuf_get_width(pixbuf);
        int original_height = gdk_pixbuf_get_height(pixbuf);
        height = (int)((double)width / original_width * original_height);
        GdkPixbuf* scaled_pixbuf = gdk_pixbuf_scale_simple(pixbuf, width, height, GDK_INTERP_BILINEAR);
        g_object_unref(pixbuf);
        pixbuf = scaled_pixbuf;
    } else if (height != -1) { // Maintain aspect ratio if only height is given
        int original_width = gdk_pixbuf_get_width(pixbuf);
        int original_height = gdk_pixbuf_get_height(pixbuf);
        width = (int)((double)height / original_height * original_width);
        GdkPixbuf* scaled_pixbuf = gdk_pixbuf_scale_simple(pixbuf, width, height, GDK_INTERP_BILINEAR);
        g_object_unref(pixbuf);
        pixbuf = scaled_pixbuf;
    }

    node->image_data = pixbuf;
    image_cache[src] = pixbuf;
}

void GtkRenderer::parseColor(const std::string& colorStr, double& r, double& g, double& b) {
    if (colorStr == "red") { r = 1; g = 0; b = 0; }
    else if (colorStr == "green") { r = 0; g = 0.6; b = 0; }
    else if (colorStr == "blue") { r = 0; g = 0; b = 1; }
    else if (colorStr == "purple") { r = 0.5; g = 0; b = 0.5; }
    else if (colorStr == "darkred") { r = 0.5; g = 0; b = 0; }
    else if (colorStr == "lightblue") { r = 0.68; g = 0.85; b = 0.9; }
    else if (colorStr.length() == 7 && colorStr[0] == '#') { // Hex color #RRGGBB
        std::string hex = colorStr.substr(1);
        r = std::stoul(hex.substr(0, 2), nullptr, 16) / 255.0;
        g = std::stoul(hex.substr(2, 2), nullptr, 16) / 255.0;
        b = std::stoul(hex.substr(4, 2), nullptr, 16) / 255.0;
    } else if (colorStr.rfind("rgb(", 0) == 0) { // rgb(R, G, B)
        std::string rgb_str = colorStr.substr(4, colorStr.length() - 5);
        size_t comma1 = rgb_str.find(',');
        size_t comma2 = rgb_str.find(',', comma1 + 1);
        r = std::stoul(rgb_str.substr(0, comma1)) / 255.0;
        g = std::stoul(rgb_str.substr(comma1 + 1, comma2 - comma1 - 1)) / 255.0;
        b = std::stoul(rgb_str.substr(comma2 + 1)) / 255.0;
    }
    else { r = 0; g = 0; b = 0; } // default black
}

void GtkRenderer::drawBorder(cairo_t* cr, Node* node, double x, double y, double width, double height) {
    if (node->style.props.count("border")) {
        // Very basic border parsing: assuming "1px solid black"
        std::string border_str = node->style.props["border"];
        double border_width = 1.0;
        double r = 0, g = 0, b = 0; // Default black

        // Extract width
        size_t pxPos = border_str.find("px");
        if (pxPos != std::string::npos) {
            try { border_width = std::stod(border_str.substr(0, pxPos)); } catch (...) {}
        }

        // Extract color (simplified, just checking for known color words or hex)
        if (border_str.find("red") != std::string::npos) parseColor("red", r, g, b);
        else if (border_str.find("green") != std::string::npos) parseColor("green", r, g, b);
        else if (border_str.find("blue") != std::string::npos) parseColor("blue", r, g, b);
        else if (border_str.find("black") != std::string::npos) parseColor("black", r, g, b);
        else if (border_str.find("#") != std::string::npos) {
             size_t hashPos = border_str.find('#');
             if (hashPos != std::string::npos) {
                 parseColor(border_str.substr(hashPos, 7), r, g, b);
             }
        }

        cairo_set_source_rgb(cr, r, g, b);
        cairo_set_line_width(cr, border_width);
        cairo_rectangle(cr, x, y, width, height);
        cairo_stroke(cr);
    }
}

void GtkRenderer::renderNode(cairo_t* cr, Node* node, double& x, double& y) {
    if (!node || node->display_type == NONE) return;

    double current_x = x;
    double current_y = y;

    // Skip document/html/head/title
    if (node->tag == "document" || node->tag == "html" || node->tag == "head" || node->tag == "title") {
        for (const auto& child : node->children) {
            renderNode(cr, child.get(), x, y);
        }
        return;
    }

    // Apply CSS styles
    double font_size = 16;
    if (node->style.props.count("font-size")) {
        std::string size = node->style.props["font-size"];
        try {
            font_size = std::stod(size.substr(0, size.size()-2)); // assumes px
        } catch (...) {
            font_size = 16;
        }
    }
    cairo_set_font_size(cr, font_size);

    double r = 0, g = 0, b = 0; // Default black
    if (node->style.props.count("color")) {
        parseColor(node->style.props["color"], r, g, b);
    }

    // Handle block vs. inline layout
    if (node->display_type == BLOCK) {
        x = 40; // Reset x for block elements
        y += 20; // Add some padding for block elements
        current_x = x;
        current_y = y;
    }

    // Background color
    if (node->style.props.count("background-color")) {
        double bg_r, bg_g, bg_b;
        parseColor(node->style.props["background-color"], bg_r, bg_g, bg_b);
        cairo_set_source_rgb(cr, bg_r, bg_g, bg_b);
        // Simplified: assuming fixed width for now
        cairo_rectangle(cr, current_x, current_y - font_size, 700, font_size + 10);
        cairo_fill(cr);
    }

    // Draw border
    if (node->style.props.count("border")) {
        drawBorder(cr, node, current_x, current_y - font_size, 700, font_size + 10);
    }

    // Draw text or image
    if (node->tag == "img" && node->hasAttribute("src")) {
        loadImage(node, node->getAttribute("src"));
        if (node->image_data) {
            int img_width = gdk_pixbuf_get_width(node->image_data);
            int img_height = gdk_pixbuf_get_height(node->image_data);

            if (node->style.props.count("width")) {
                try { img_width = std::stod(node->style.props["width"].substr(0, node->style.props["width"].size()-2)); } catch(...) {}
            }
            if (node->style.props.count("height")) {
                try { img_height = std::stod(node->style.props["height"].substr(0, node->style.props["height"].size()-2)); } catch(...) {}
            }
            
            GdkPixbuf* pixbuf_to_draw = node->image_data;
            if (img_width != gdk_pixbuf_get_width(node->image_data) || img_height != gdk_pixbuf_get_height(node->image_data)) {
                pixbuf_to_draw = gdk_pixbuf_scale_simple(node->image_data, img_width, img_height, GDK_INTERP_BILINEAR);
            }

            gdk_cairo_set_source_pixbuf(cr, pixbuf_to_draw, current_x, current_y - font_size); // Adjust y for baseline
            cairo_rectangle(cr, current_x, current_y - font_size, img_width, img_height);
            cairo_fill(cr);

            if (pixbuf_to_draw != node->image_data) {
                g_object_unref(pixbuf_to_draw);
            }

            if (node->display_type == BLOCK) {
                y += img_height + 10; 
            } else { // Inline
                x += img_width + 10;
            }
        }
    } else if (!node->text.empty()) {
        cairo_set_source_rgb(cr, r, g, b);
        cairo_move_to(cr, current_x, current_y);
        cairo_show_text(cr, node->text.c_str());

        if (node->display_type == BLOCK) {
            y += font_size + 10; 
        } else { // Inline
            cairo_text_extents_t extents;
            cairo_text_extents(cr, node->text.c_str(), &extents);
            x += extents.width + 10;
        }
    }

    // Render children
    for (const auto& child : node->children) {
        renderNode(cr, child.get(), x, y);
    }
}

