#include "GtkRenderer.h"

void GtkRenderer::render(cairo_t* cr, Node* root) {
    double y = 40;
    for (auto* child : root->children) {
        renderNode(cr, child, y);
    }
}

void GtkRenderer::renderNode(cairo_t* cr, Node* node, double& y) {
    if (!node) return;

    double x = 40; // إزاحة افتراضية

    // حجم الخط
    double font_size = 16;
    if (node->style.props.count("font-size")) {
        std::string size = node->style.props["font-size"];
        font_size = std::stod(size.substr(0, size.size()-2)); // يفترض px
    }
    cairo_set_font_size(cr, font_size);

    // لون النص
    if (node->style.props.count("color")) {
        std::string color = node->style.props["color"];
        if (color == "red") cairo_set_source_rgb(cr, 1, 0, 0);
        else if (color == "green") cairo_set_source_rgb(cr, 0, 0.6, 0);
        else if (color == "blue") cairo_set_source_rgb(cr, 0, 0, 1);
        else if (color == "purple") cairo_set_source_rgb(cr, 0.5, 0, 0.5);
    } else {
        cairo_set_source_rgb(cr, 0, 0, 0);
    }

    // background-color
    if (node->style.props.count("background-color")) {
        std::string bg = node->style.props["background-color"];
        if (bg == "lightblue") {
            cairo_set_source_rgb(cr, 0.68, 0.85, 0.9);
            cairo_rectangle(cr, x-5, y-20, 700, font_size+10); // مستطيل خلف النص
            cairo_fill(cr);
        }
    }

    // إعادة لون النص بعد الخلفية
    if (node->style.props.count("color")) {
        std::string color = node->style.props["color"];
        if (color == "red") cairo_set_source_rgb(cr, 1, 0, 0);
        else if (color == "green") cairo_set_source_rgb(cr, 0, 0.6, 0);
        else if (color == "blue") cairo_set_source_rgb(cr, 0, 0, 1);
        else if (color == "purple") cairo_set_source_rgb(cr, 0.5, 0, 0.5);
    } else {
        cairo_set_source_rgb(cr, 0, 0, 0);
    }

    // رسم النص
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, node->text.c_str());

    y += font_size + 20; // مسافة بعد السطر

    // رسم الأطفال
    for (auto* child : node->children) {
        renderNode(cr, child, y);
    }
}

