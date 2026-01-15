// Renderer.h
#pragma once
#include "Node.h"
#include <string>

class Renderer {
public:
    void render(Node* root);

private:
    void renderNode(Node* node, int depth);
    void showSemanticInfo(Node* node, const std::string& indent);
    std::string getElementType(const std::string& tag);
};
