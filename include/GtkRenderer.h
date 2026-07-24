#pragma once
#include "Node.h"
#include <cairo.h>
#include <string>
#include <map>
#include <memory>
#include <gdk-pixbuf/gdk-pixbuf.h>

class GtkRenderer {
public:
    GtkRenderer();
    ~GtkRenderer();
    void render(cairo_t* cr, Node* root);

private:
    void renderNode(cairo_t* cr, Node* node, double& x, double& y);
    void loadImage(Node* node, const std::string& src);
    void parseColor(const std::string& colorStr, double& r, double& g, double& b);
    void drawBorder(cairo_t* cr, Node* node, double x, double y, double width, double height);
    bool shouldDrawDefaultBorder(const Node* node) const;
    std::map<std::string, GdkPixbuf*> image_cache; // Cache loaded images
};
