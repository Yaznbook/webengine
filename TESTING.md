# Testing Guide - Yaznbook WebEngine

## Quick Start Testing

### Step 1: Build
```bash
./build.sh
```

### Step 2: Run Tests
```bash
./test.sh
```

### Step 3: Run Application
```bash
./webengine
```

## What Gets Tested

### ✅ HTML Parsing
- Nested elements
- Attributes (id, class, src, alt, etc.)
- Self-closing tags (img, br, etc.)
- Text content

### ✅ CSS Styling
- Tag selectors (`h1`, `p`, `div`)
- Class selectors (`.header`, `.intro`)
- ID selectors (`#main-title`)
- Property application (color, font-size, background-color, etc.)

### ✅ JavaScript Execution
- Variable declarations (`var`, `let`)
- DOM API calls (`document.getElementById()`)
- Element manipulation (`setAttribute()`, `setStyle()`)
- Console logging (`console.log()`)

### ✅ Memory Safety
- Smart pointers prevent memory leaks
- Automatic cleanup on exit
- No manual memory management needed

### ✅ GPU Rendering
- Cairo with hardware acceleration
- Antialiased text rendering
- Efficient drawing operations

## Expected Console Output

```
=== Executing JavaScript ===
JS> var element = document.getElementById('main-title');
JS> element.setAttribute('data-js', 'modified');
[JS] Set attribute 'data-js' = 'modified' on element 'main-title'
JS> element.setStyle('color', 'red');
[JS] Set style 'color' = 'red' on element 'main-title'
JS> console.log('JavaScript executed successfully!');
[JS] JavaScript executed successfully!
=== JavaScript execution completed ===
```

## Expected Visual Output

A GTK window displaying:
- **Heading**: "Welcome to WebEngine" with light blue background (changed to red by JS)
- **Paragraph**: Green italic text with "powerful" in bold dark red
- **Container**: Black border with blue and purple styled text
- **Image**: Placeholder for image (if URL is accessible)

## Manual Testing Checklist

- [ ] Application builds without errors
- [ ] GTK window opens successfully
- [ ] HTML content is rendered
- [ ] CSS styles are applied correctly
- [ ] JavaScript executes (check console)
- [ ] JavaScript modifies DOM (check element attributes/styles)
- [ ] No memory leaks (use valgrind: `valgrind ./webengine`)
- [ ] Window closes cleanly

## Advanced Testing

### Test with Valgrind (Memory Leak Detection)
```bash
valgrind --leak-check=full ./webengine
```

### Test with GDB (Debugging)
```bash
gdb ./webengine
(gdb) run
```

### Test Different HTML/CSS/JS

Edit `main.cpp` and modify:
1. HTML string - add more elements
2. CSS string - add more styles
3. JavaScript in script tags - add more DOM manipulation

## Common Issues

**Issue**: Window doesn't open
- **Solution**: Ensure you're in a GUI environment (X11/Wayland)

**Issue**: JavaScript not executing
- **Solution**: Check script tag format, verify element IDs exist

**Issue**: Styles not applying
- **Solution**: Verify CSS selector syntax, check property names

**Issue**: Build errors
- **Solution**: Install dependencies: `sudo apt-get install libgtk-3-dev pkg-config`
