#pragma once
#include "Node.h"
#include <cairo.h>

class GtkRenderer {
public:
    void render(cairo_t* cr, Node* root);

private:
    void renderNode(cairo_t* cr, Node* node, double& y);
};
