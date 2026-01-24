#!/bin/bash
# Build script for Yaznbook WebEngine

echo "🔨 Building Yaznbook WebEngine..."

# Check if pkg-config is available
if ! command -v pkg-config &> /dev/null; then
    echo "❌ Error: pkg-config not found. Please install it."
    exit 1
fi

# Check if GTK+3 is installed
if ! pkg-config --exists gtk+-3.0; then
    echo "❌ Error: GTK+3.0 not found. Please install libgtk-3-dev"
    echo "   Ubuntu/Debian: sudo apt-get install libgtk-3-dev"
    echo "   Fedora/RHEL: sudo dnf install gtk3-devel"
    exit 1
fi

# Compile
echo "📦 Compiling source files..."
g++ -std=c++17 -Wall -Wextra -o build/webengine \
    src/main.cpp \
    src/HtmlParser.cpp \
    src/CssParser.cpp \
    src/CssRule.cpp \
    src/Node.cpp \
    src/GtkRenderer.cpp \
    src/JsEngine.cpp \
    -Iinclude $(pkg-config --cflags --libs gtk+-3.0)

if [ $? -eq 0 ]; then
    echo "✅ Build successful! Executable: ./build/webengine"
    echo ""
    echo "🚀 To run the application:"
    echo "   ./build/webengine"
else
    echo "❌ Build failed!"
    exit 1
fi
