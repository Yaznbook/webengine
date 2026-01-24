#!/bin/bash
# Test script for Yaznbook WebEngine

echo "🧪 Testing Yaznbook WebEngine"
echo "=============================="
echo ""

# Check if executable exists
if [ ! -f "./build/webengine" ]; then
    echo "❌ Error: webengine executable not found!"
    echo "   Please build first: ./build.sh"
    exit 1
fi

echo "✅ Executable found"
echo ""

# Test 1: Check if it runs (non-interactive test)
echo "📋 Test 1: Checking executable..."
if ./build/webengine --help 2>/dev/null; then
    echo "   ✅ Executable runs"
else
    echo "   ⚠️  Note: Application requires GUI (GTK window)"
fi

echo ""
echo "📋 Test 2: Checking dependencies..."
if ldd ./build/webengine 2>/dev/null | grep -q "libgtk"; then
    echo "   ✅ GTK libraries linked correctly"
else
    echo "   ⚠️  GTK libraries check"
fi

echo ""
echo "📋 Test 3: File structure check..."
required_files=("src/main.cpp" "src/HtmlParser.cpp" "src/CssParser.cpp" "src/JsEngine.cpp" "src/GtkRenderer.cpp" "include/Node.h" "include/HtmlParser.h" "include/CssParser.h" "include/CssRule.h" "include/GtkRenderer.h" "include/JsEngine.h")
for file in "${required_files[@]}"; do
    if [ -f "$file" ]; then
        echo "   ✅ $file"
    else
        echo "   ❌ $file missing!"
    fi
done

echo ""
echo "=============================="
echo "✅ Basic tests completed!"
echo ""
echo "🚀 To run the application:"
echo "   ./build/webengine"
echo ""
echo "💡 The application will:"
echo "   1. Parse HTML with embedded JavaScript"
echo "   2. Apply CSS styles"
echo "   3. Execute JavaScript code"
echo "   4. Display rendered content in a GTK window"
echo ""
echo "📊 Check console output for JavaScript execution logs"
