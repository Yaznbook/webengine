# WebEngine - Yaznbook WebEngine HTML/CSS Rendering Engine

A powerful, educational web rendering engine built in C++ that demonstrates modern web browser architecture. This engine parses HTML, applies CSS styles, and renders content in a visual format similar to browser developer tools. MIT LICENSE

## 🌟 Features

- **Complete HTML Parser**: Supports nested elements, attributes, self-closing tags
- **Advanced CSS Engine**: Parses selectors (tag, class, id) and applies cascading styles
- **DOM Tree Structure**: Proper parent-child relationships with memory management
- **Chromium-Style Renderer**: Visual output with element type indicators and computed styles
- **Semantic HTML Support**: Special handling for links, images, forms, and more
- **Memory Safe**: Automatic cleanup prevents memory leaks

## 🚀 Quick Start

### Build the Engine
```bash
g++ -std=c++17 -o webengine main.cpp HtmlParser.cpp CssParser.cpp CssRule.cpp Node.cpp GtkRenderer.cpp $(pkg-config --cflags --libs gtk+-3.0)
```

### Run the Engine
```bash
./webengine
```


## 🎯 How It Works

1. **HTML Parsing**: The `HtmlParser` converts HTML string into a DOM tree structure
2. **CSS Processing**: The `CssParser` parses CSS rules and applies them to matching elements
3. **DOM Tree**: Nodes contain tag names, attributes, text content, and styling information
4. **Rendering**: The `Renderer` displays the DOM tree in a visual, browser-like format

## 🏗️ Architecture

- **Node**: Represents DOM elements with hierarchical relationships
- **HtmlParser**: Converts HTML markup to DOM tree
- **CssParser**: Parses CSS and applies styles via selector matching
- **Renderer**: Visual output engine with semantic element classification

## 📋 Requirements

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- Standard C++ libraries (iostream, string, vector, map, algorithm)

## 🤝 Contributing

This is an educational project demonstrating web browser internals. Feel free to:
- Add more CSS properties and selectors
- Implement JavaScript-like functionality
- Add graphical rendering capabilities
- Extend HTML element support

## 📜 License

Educational project - feel free to learn and modify!

---

**Open Source For Ever...**
