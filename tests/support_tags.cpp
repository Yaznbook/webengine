#include "HtmlParser.h"
#include "CssParser.h"
#include <cassert>
#include <iostream>

static Node* findNodeByTag(Node* root, const std::string& tagName) {
    if (!root) return nullptr;
    if (root->tag == tagName) return root;
    for (const auto& child : root->children) {
        Node* result = findNodeByTag(child.get(), tagName);
        if (result) return result;
    }
    return nullptr;
}

int main() {
    HtmlParser parser;
    auto dom = parser.parse(
        "<html><body><table><tr><th>Header</th><td>Cell</td></tr></table>"
        "<input value='Search' checked disabled /><button>Click me</button>"
        "<div class='card'><span class='label'>Nested</span></div>"
        "<article><h2>مرحبا بالعالم</h2><p>هذا نص عربي</p></article></body></html>"
    );

    Node* th = findNodeByTag(dom.get(), "th");
    Node* td = findNodeByTag(dom.get(), "td");
    Node* input = findNodeByTag(dom.get(), "input");
    Node* button = findNodeByTag(dom.get(), "button");
    Node* label = findNodeByTag(dom.get(), "span");

    assert(th != nullptr && th->getDisplayText() == "Header");
    assert(td != nullptr && td->getDisplayText() == "Cell");
    assert(input != nullptr && input->getDisplayText() == "Search");
    assert(button != nullptr && button->getDisplayText() == "Click me");

    CssParser cssParser;
    cssParser.apply(dom.get(), ".card .label { color: red; }");
    assert(label != nullptr && label->matchesSelector(".card .label"));

    std::cout << "All tag support tests passed" << std::endl;
    return 0;
}
