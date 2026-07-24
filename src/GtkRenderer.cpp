#include "GtkRenderer.h"
#include "Node.h"
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gdk/gdk.h>
#include <pango/pangocairo.h>
#include <iostream>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <unistd.h>

namespace {
std::string shell_escape_for_cmd(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size() + 2);
    for (char ch : value) {
        if (ch == '\'') {
            escaped += "'\\''";
        } else {
            escaped.push_back(ch);
        }
    }
    return escaped;
}
}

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
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    double x = 40;
    double y = 40;
    renderNode(cr, root, x, y);
}

void GtkRenderer::loadImage(Node* node, const std::string& src) {
    if (image_cache.count(src)) {
        node->image_data = image_cache[src];
        return;
    }

    std::string image_path = src;
    if (src.rfind("http://", 0) == 0 || src.rfind("https://", 0) == 0) {
        char temp_path[] = "/tmp/yaznbook-img-XXXXXX";
        int fd = mkstemp(temp_path);
        if (fd >= 0) {
            close(fd);
            std::string command = "curl -L --max-time 20 --silent --show-error '" + shell_escape_for_cmd(src) + "' -o '" + shell_escape_for_cmd(temp_path) + "'";
            int exit_code = std::system(command.c_str());
            if (exit_code == 0) {
                image_path = temp_path;
            } else {
                std::remove(temp_path);
            }
        }
    }

    GError* error = nullptr;
    GdkPixbuf* pixbuf = gdk_pixbuf_new_from_file(image_path.c_str(), &error);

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

bool GtkRenderer::shouldDrawDefaultBorder(const Node* node) const {
    if (!node) return false;
    if (node->display_type != BLOCK) return false;

    const std::string tag = node->tag;
    static const std::vector<std::string> containerTags = {
        "body", "div", "section", "article", "main", "header", "footer", "aside",
        "p", "ul", "ol", "li", "table", "tr", "th", "td", "form", "fieldset"
    };

    for (const auto& containerTag : containerTags) {
        if (tag == containerTag) return true;
    }

    return false;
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
    auto resolveStyle = [&](const std::string& propName, const std::string& fallback) -> std::string {
        const Node* cursor = node;
        while (cursor) {
            auto it = cursor->style.props.find(propName);
            if (it != cursor->style.props.end() && !it->second.empty()) {
                return it->second;
            }
            cursor = cursor->parent;
        }
        return fallback;
    };

    double font_size = 16;
    std::string font_size_value = resolveStyle("font-size", "16px");
    try {
        font_size = std::stod(font_size_value.substr(0, font_size_value.size()-2)); // assumes px
    } catch (...) {
        font_size = 16;
    }

    std::string font_family = "DejaVu Sans";
    std::string family = resolveStyle("font-family", "DejaVu Sans");
    if (family.find("mono") != std::string::npos) {
        font_family = "DejaVu Sans Mono";
    } else if (family.find("serif") != std::string::npos) {
        font_family = "DejaVu Serif";
    } else if (family.find("arabic") != std::string::npos || family.find("rtl") != std::string::npos || family.find("utf") != std::string::npos) {
        font_family = "Noto Sans Arabic";
    } else if (family.find("sans") != std::string::npos) {
        font_family = "DejaVu Sans";
    }

    cairo_font_weight_t font_weight = CAIRO_FONT_WEIGHT_NORMAL;
    if (resolveStyle("font-weight", "normal") == "bold") {
        font_weight = CAIRO_FONT_WEIGHT_BOLD;
    }
    cairo_select_font_face(cr, font_family.c_str(), CAIRO_FONT_SLANT_NORMAL, font_weight);
    cairo_set_font_size(cr, font_size);

    double r = 0, g = 0, b = 0; // Default black
    std::string color_value = resolveStyle("color", "#111111");
    parseColor(color_value, r, g, b);
    if (color_value.empty()) {
        r = 0.1; g = 0.1; b = 0.1;
    }

    double padding_top = 0.0;
    double padding_bottom = 0.0;
    double padding_left = 0.0;
    double padding_right = 0.0;
    double position_left = 0.0;
    double position_top = 0.0;
    double margin_top = 0.0;
    double margin_bottom = 0.0;
    double margin_left = 0.0;
    double margin_right = 0.0;

    auto parse_spacing = [&](const std::string& propName, double& top, double& right, double& bottom, double& left) {
        std::string value = resolveStyle(propName, "");
        if (value.empty()) return;
        std::vector<std::string> values;
        std::stringstream ss(value);
        std::string item;
        while (std::getline(ss, item, ' ')) {
            if (!item.empty()) values.push_back(item);
        }
        if (values.empty()) return;
        try {
            double first = std::stod(values[0].substr(0, values[0].size()-2));
            if (values.size() == 1) {
                top = right = bottom = left = first;
            } else if (values.size() == 2) {
                top = bottom = first;
                right = left = std::stod(values[1].substr(0, values[1].size()-2));
            } else if (values.size() == 3) {
                top = first;
                right = left = std::stod(values[1].substr(0, values[1].size()-2));
                bottom = std::stod(values[2].substr(0, values[2].size()-2));
            } else if (values.size() >= 4) {
                top = first;
                right = std::stod(values[1].substr(0, values[1].size()-2));
                bottom = std::stod(values[2].substr(0, values[2].size()-2));
                left = std::stod(values[3].substr(0, values[3].size()-2));
            }
        } catch (...) {}
    };

    parse_spacing("padding", padding_top, padding_right, padding_bottom, padding_left);
    parse_spacing("margin", margin_top, margin_right, margin_bottom, margin_left);

    if (resolveStyle("position", "static") == "absolute") {
        try { position_left = std::stod(resolveStyle("left", "0px").substr(0, resolveStyle("left", "0px").size()-2)); } catch (...) {}
        try { position_top = std::stod(resolveStyle("top", "0px").substr(0, resolveStyle("top", "0px").size()-2)); } catch (...) {}
        current_x = 40 + position_left + padding_left;
        current_y = 40 + position_top + padding_top;
        x = current_x;
        y = current_y;
    } else if (resolveStyle("position", "static") == "relative") {
        try { position_left = std::stod(resolveStyle("left", "0px").substr(0, resolveStyle("left", "0px").size()-2)); } catch (...) {}
        try { position_top = std::stod(resolveStyle("top", "0px").substr(0, resolveStyle("top", "0px").size()-2)); } catch (...) {}
        current_x += position_left;
        current_y += position_top;
        x = current_x;
        y = current_y;
    }

    // Handle block vs. inline layout
    if (node->display_type == BLOCK) {
        y += margin_top + 12;
        x = 40 + padding_left + margin_left;
        current_x = x;
        current_y = y + padding_top;
    } else {
        current_x = x;
        current_y = y + padding_top;
    }

    double box_width = 760;
    double box_height = font_size + 10 + padding_top + padding_bottom;
    std::string width_value = resolveStyle("width", "");
    if (!width_value.empty()) {
        try { box_width = std::stod(width_value.substr(0, width_value.size()-2)); } catch (...) {}
    }
    std::string height_value = resolveStyle("height", "");
    if (!height_value.empty()) {
        try { box_height = std::stod(height_value.substr(0, height_value.size()-2)); } catch (...) {}
    }

    // Flexbox layout support
    bool is_flex_container = resolveStyle("display", "") == "flex" || resolveStyle("display", "") == "inline-flex";
    if (is_flex_container) {
        double gap = 0.0;
        try { gap = std::stod(resolveStyle("gap", "0px").substr(0, resolveStyle("gap", "0px").size()-2)); } catch (...) {}
        double child_x = current_x;
        double child_y = current_y;
        for (const auto& child : node->children) {
            if (!child) continue;
            renderNode(cr, child.get(), child_x, child_y);
            child_x += 140 + gap;
        }
        if (node->display_type == BLOCK) {
            y += 40 + gap;
        }
        return;
    }

    // Background color
    std::string background_value = resolveStyle("background-color", "");
    if (!background_value.empty()) {
        double bg_r, bg_g, bg_b;
        parseColor(background_value, bg_r, bg_g, bg_b);
        cairo_set_source_rgb(cr, bg_r, bg_g, bg_b);
        cairo_rectangle(cr, current_x, current_y - font_size, box_width, box_height);
        cairo_fill(cr);
    } else if (node->tag == "body" || node->tag == "document" || node->tag == "html") {
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, 900, 700);
        cairo_fill(cr);
    }

    // Draw border
    if (resolveStyle("border", "").empty() && resolveStyle("border-color", "").empty() && resolveStyle("border-width", "").empty()) {
        if (shouldDrawDefaultBorder(node)) {
            cairo_set_source_rgb(cr, 0.92, 0.92, 0.92);
            cairo_set_line_width(cr, 1.0);
            cairo_rectangle(cr, current_x - 4, current_y - font_size - 4, 760, font_size + 12 + padding_top + padding_bottom);
            cairo_stroke(cr);
        }
    } else {
        drawBorder(cr, node, current_x, current_y - font_size, 760, font_size + 10 + padding_top + padding_bottom);
    }

    if (!background_value.empty()) {
        cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
        cairo_rectangle(cr, current_x - 2, current_y - font_size - 2, box_width, box_height);
        cairo_stroke(cr);
    }

    if (node->style.props.count("border")) {
        drawBorder(cr, node, current_x, current_y - font_size, 760, font_size + 10 + padding_top + padding_bottom);
    } else if (shouldDrawDefaultBorder(node)) {
        cairo_set_source_rgb(cr, 0.92, 0.92, 0.92);
        cairo_set_line_width(cr, 1.0);
        cairo_rectangle(cr, current_x - 4, current_y - font_size - 4, 760, font_size + 12 + padding_top + padding_bottom);
        cairo_stroke(cr);
    }

    if (node->tag == "br") {
        y += font_size + 4;
        x = 40 + padding_left + margin_left;
        return;
    }

    if (node->tag == "input") {
        double input_width = 220.0;
        double input_height = 28.0;
        std::string input_width_value = resolveStyle("width", "");
        if (!input_width_value.empty()) {
            try { input_width = std::stod(input_width_value.substr(0, input_width_value.size()-2)); } catch (...) {}
        }
        std::string input_height_value = resolveStyle("height", "");
        if (!input_height_value.empty()) {
            try { input_height = std::stod(input_height_value.substr(0, input_height_value.size()-2)); } catch (...) {}
        }
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, current_x, current_y - input_height + 6, input_width, input_height);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.55, 0.65, 0.85);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        std::string input_type = node->hasAttribute("type") ? node->getAttribute("type") : "text";
        std::string input_text = node->getDisplayText();
        if (input_text.empty() && node->hasAttribute("placeholder")) input_text = node->getAttribute("placeholder");
        if (!input_text.empty()) {
            cairo_set_source_rgb(cr, 0.1, 0.1, 0.1);
            cairo_move_to(cr, current_x + 6, current_y);
            cairo_show_text(cr, input_text.c_str());
        } else if (input_type == "password") {
            cairo_set_source_rgb(cr, 0.7, 0.7, 0.7);
            cairo_move_to(cr, current_x + 6, current_y);
            cairo_show_text(cr, "••••••");
        }

        if (node->display_type == BLOCK) {
            y += input_height + 8;
        } else {
            x += input_width + 10;
        }
    } else if (node->tag == "img" && node->hasAttribute("src")) {
        loadImage(node, node->getAttribute("src"));
        if (node->image_data) {
            int img_width = gdk_pixbuf_get_width(node->image_data);
            int img_height = gdk_pixbuf_get_height(node->image_data);

            std::string img_width_value = resolveStyle("width", "");
            if (!img_width_value.empty()) {
                try { img_width = std::stod(img_width_value.substr(0, img_width_value.size()-2)); } catch(...) {}
            }
            std::string img_height_value = resolveStyle("height", "");
            if (!img_height_value.empty()) {
                try { img_height = std::stod(img_height_value.substr(0, img_height_value.size()-2)); } catch(...) {}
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
                y += img_height + 12; 
            } else { // Inline
                x += img_width + 10;
            }
        }
    } else {
        std::string display_text = node->getDisplayText();
        if (!display_text.empty()) {
            cairo_set_source_rgb(cr, r, g, b);
            bool rtl_text = false;
            bool arabic_text = false;
            for (unsigned char ch : display_text) {
                if (ch >= 0xD0 && ch <= 0xDF) {
                    rtl_text = true;
                    arabic_text = true;
                    break;
                }
                if (ch >= 0x80) {
                    arabic_text = true;
                }
            }

            PangoLayout* layout = pango_cairo_create_layout(cr);
            PangoFontDescription* desc = pango_font_description_from_string(font_family.c_str());
            pango_font_description_set_size(desc, static_cast<int>(font_size * PANGO_SCALE));
            pango_layout_set_font_description(layout, desc);
            pango_layout_set_text(layout, display_text.c_str(), -1);
            pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
            pango_layout_set_width(layout, box_width > 0 ? static_cast<int>(box_width * PANGO_SCALE) : -1);
            if (rtl_text || arabic_text) {
                pango_layout_set_alignment(layout, PANGO_ALIGN_RIGHT);
                pango_context_set_base_dir(pango_layout_get_context(layout), PANGO_DIRECTION_RTL);
            } else if (resolveStyle("text-align", "left") == "center") {
                pango_layout_set_alignment(layout, PANGO_ALIGN_CENTER);
            } else {
                pango_layout_set_alignment(layout, PANGO_ALIGN_LEFT);
            }

            cairo_move_to(cr, current_x, current_y - font_size + 2);
            pango_cairo_update_layout(cr, layout);
            pango_cairo_show_layout(cr, layout);

            g_object_unref(layout);
            pango_font_description_free(desc);

            if (node->display_type == BLOCK) {
                y += font_size + 16 + padding_bottom + margin_bottom; 
            } else { // Inline
                cairo_text_extents_t extents;
                cairo_text_extents(cr, display_text.c_str(), &extents);
                x += extents.width + 10;
            }
        }
    }

    // Render children with a fresh cursor for each child to prevent overlap
    double child_x = current_x + padding_left + margin_left;
    double child_y = current_y + padding_top + margin_top;
    for (const auto& child : node->children) {
        if (!child) continue;
        renderNode(cr, child.get(), child_x, child_y);
        if (child->display_type == BLOCK) {
            child_y += 24;
            child_x = current_x + padding_left + margin_left;
        } else {
            child_x += 12;
        }
    }
}

