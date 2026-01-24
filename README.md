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

### Prerequisites
```bash
# Install required dependencies (Ubuntu/Debian)
sudo apt-get update
sudo apt-get install build-essential libgtk-3-dev pkg-config

# Or on Fedora/RHEL
sudo dnf install gcc-c++ gtk3-devel pkg-config
```

### Build the Engine
```bash
# Compile all source files with GTK support
g++ -std=c++17 -o build/webengine \
    src/main.cpp \
    src/HtmlParser.cpp \
    src/CssParser.cpp \
    src/CssRule.cpp \
    src/Node.cpp \
    src/GtkRenderer.cpp \
    src/JsEngine.cpp \
    -Iinclude $(pkg-config --cflags --libs gtk+-3.0)

# Or use this one-liner (less readable for many files):
g++ -std=c++17 -o build/webengine src/*.cpp -Iinclude $(pkg-config --cflags --libs gtk+-3.0)
```

### Run the Engine
```bash
./build/webengine
```

### Test the Application

1. **Basic Test**: Run the application - a GTK window should open showing rendered HTML
2. **Check Console Output**: Look for JavaScript execution messages:
   ```
   === Executing JavaScript ===
   JS> var element = document.getElementById('main-title');
   [JS] JavaScript executed successfully!
   === JavaScript execution completed ===
   ```
3. **Verify Rendering**: The window should display:
   - A heading with blue background (modified to red by JavaScript)
   - Styled paragraphs and text
   - Proper CSS styling applied

### Testing Different HTML/CSS/JS

Edit `main.cpp` to test different HTML, CSS, or JavaScript:

```cpp
std::string html = "<html>...</html>";  // Modify HTML here
std::string css = "...";                // Modify CSS here
// JavaScript is embedded in <script> tags in HTML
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
- **JsEngine**: Lightweight JavaScript interpreter for DOM manipulation
- **GtkRenderer**: GTK-based renderer for visual output

## 📋 Requirements

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- GTK+3.0 development libraries
- pkg-config
- Standard C++ libraries (iostream, string, vector, map, algorithm)

## 🧪 Testing the Application

### Quick Test

1. **Build the application:**
   ```bash
   ./build.sh
   # Or manually:
   g++ -std=c++17 -o build/webengine src/*.cpp -Iinclude $(pkg-config --cflags --libs gtk+-3.0)
   ```

2. **Run basic tests:**
   ```bash
   ./test.sh
   ```

3. **Run the application:**
   ```bash
   ./build/webengine
   ```

### What to Expect

When you run `./webengine`, you should see:

1. **Console Output:**
   ```
   === Executing JavaScript ===
   JS> var element = document.getElementById('main-title');
   JS> element.setAttribute('data-js', 'modified');
   JS> element.setStyle('color', 'red');
   [JS] Set attribute 'data-js' = 'modified' on element 'main-title'
   [JS] Set style 'color' = 'red' on element 'main-title'
   [JS] JavaScript executed successfully!
   === JavaScript execution completed ===
   ```

2. **GTK Window:**
   - A window titled "Yaznbook WebEngine - HTML/CSS/JS"
   - Rendered HTML content with:
     - Heading with background color (modified by JavaScript)
     - Styled paragraphs
     - CSS-applied colors and fonts

### Testing Different Scenarios

**Test 1: Basic HTML/CSS**
```cpp
// In main.cpp, modify the HTML string:
std::string html = "<html><body><h1>Test</h1></body></html>";
```

**Test 2: JavaScript DOM Manipulation**
```cpp
// Add more JavaScript in script tags:
"<script>"
"var el = document.getElementById('main-title');"
"el.setStyle('font-size', '32px');"
"</script>"
```

**Test 3: Multiple Elements**
```cpp
// Test with multiple elements and complex CSS
```

### Troubleshooting

**Problem: Build fails with "gtk+-3.0 not found"**
```bash
# Ubuntu/Debian:
sudo apt-get install libgtk-3-dev pkg-config

# Fedora/RHEL:
sudo dnf install gtk3-devel pkg-config
```

**Problem: Window doesn't appear**
- Check if you're running in a GUI environment
- Check console for error messages
- Verify GTK is properly installed: `pkg-config --modversion gtk+-3.0`

**Problem: JavaScript not executing**
- Check console output for JS execution logs
- Verify script tags are properly formatted in HTML
- Check that element IDs match in HTML and JavaScript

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
