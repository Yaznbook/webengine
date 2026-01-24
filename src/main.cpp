#include "HtmlParser.h"
#include "CssParser.h"
#include "GtkRenderer.h"
#include "JsEngine.h" 
#include <iostream>
#include <memory>
#include <gtk/gtk.h>
#include <fstream>
#include <sstream>

// Forward declaration for paint callback
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data);

// Browser state and logic
struct BrowserState {
    std::unique_ptr<Node> dom;
    std::string html;
    std::string css;
    std::vector<std::string> jsCode;
    GtkRenderer renderer;
    HtmlParser htmlParser;
    CssParser cssParser;
    std::string currentUrl;
    bool loaded = false;
};

struct GtkRenderData {
    GtkRenderer* renderer;
    Node* dom;
};

// Helper to load file contents
std::string read_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) return "";
    std::stringstream ss;
    ss << input.rdbuf();
    return ss.str();
}

// Forward navigation
void browser_load_url(BrowserState& state, const std::string& htmlPath, const std::string& cssPath) {
    // Load HTML and CSS or fallback hardcoded if files missing
    std::string html = read_file(htmlPath);
    std::string css  = read_file(cssPath);
    if (html.empty()) {
        // Fallback: Hardcoded example HTML if file not found
        html =
        "<html>"
        "<head><title>Welcome to Yaznbook Webengine</title></head>"
        "<body>"
        "<h1 id='main-title' class='header'>Welcome to Yaznbook Webengine</h1>"
        "<p class='intro'>Yaznbook WebEngine is your entry to a modern, lightweight browser engine demo.</p>"
        "<div class='container'>"
        "<p>Experience a simple <strong>web renderer</strong> with support for HTML, CSS, and JavaScript.</p>"
        "<img src='https://market.yaznbook.com/icon.png' alt='Yaznbook Logo' />"
        "<p style='border: 2px solid green; padding: 5px;'>This paragraph has a green border.</p>"
        "<span id=\"inline-span\" style=\"display: inline; background-color: yellow;\">Inline Element</span>"
        "<ul>"
        "<li>✅ HTML Parsing</li>"
        "<li>✅ CSS Styling</li>"
        "<li>✅ JavaScript Execution</li>"
        "<li>✅ Memory Safety</li>"
        "</ul>"
        "</div>"
        "<script>"
        "var element = document.getElementById('main-title');"
        "element.setAttribute('data-js', 'greeting');"
        "element.setStyle('color', 'red');"
        "console.log('Welcome to Yaznbook Webengine!');"
        ""
        "// New JavaScript to demonstrate createElement and appendChild"
        "var newDiv = document.createElement('div');"
        "newDiv.setAttribute('id', 'js-created-div');"
        "newDiv.setStyle('background-color', 'lightgreen');"
        "newDiv.setStyle('padding', '10px');"
        "newDiv.setStyle('margin-top', '20px');"
        "newDiv.text = 'This div was created and appended by JavaScript!';"
        ""
        "var body = document.getElementsByTagName('body');"
        "if (body.length > 0) {\n    body[0].appendChild(newDiv);\n}"
        ""
        "// Another JS example modifying an existing element"
        "var mainTitle = document.getElementById('main-title');"
        "if (mainTitle) {\n    mainTitle.setStyle('color', 'purple'); // Override previous red color\n    mainTitle.setAttribute('title', 'Modified by JavaScript');\n}"
        "</script>"
        "</body>"
        "</html>";
    }
    if (css.empty()) {
        css =
        "body { font-family: Arial, sans-serif; background: #f9fafd; }\n"
        "h1 { color: #3366cc; font-size: 32px; font-weight: bold; margin: 20px 0 12px 0; }\n"
        ".header { background-color: #e0ebff; padding: 14px; border-radius: 8px; }\n"
        ".intro { color: #009966; font-size: 17px; font-style: italic; margin-bottom: 18px; }\n"
        "strong { font-weight: bold; color: #b22222; }\n"
        ".container { border: 1px solid #bbbbbb; background: #f1f7fe; margin: 28px 0 0 0; padding: 20px 26px; border-radius: 10px; }\n"
        "ul { margin-top: 16px; }\n"
        "li { color: #333; margin-bottom: 6px; font-size: 15px; }\n"
        "em { font-style: italic; color: purple; }\n"
        "p { margin: 10px 2px; }\n"
        "img { width: 90px; height: 90px; border: 2px solid #849bc2; border-radius: 6px; margin-top: 8px; margin-bottom: 8px; display: block; }";
    }
    state.html = html;
    state.css = css;

    state.dom = state.htmlParser.parse(html);
    state.cssParser.apply(state.dom.get(), css);

    state.jsCode = state.htmlParser.getJavaScriptCode();
    if (!state.jsCode.empty()) {
        std::cout << "=== Executing JavaScript ===" << std::endl;
        JsEngine jsEngine(state.dom.get());
        for (const auto& code : state.jsCode) {
            std::cout << "JS> " << code << std::endl;
            jsEngine.execute(code);
        }
        std::cout << "=== JavaScript execution completed ===" << std::endl << std::endl;
    }
    state.loaded = true;
}

// UI callbacks forward
static void on_go_button_clicked(GtkButton* button, gpointer user_data);
static void on_reload_button_clicked(GtkButton* button, gpointer user_data);
static void on_url_entry_activate(GtkEntry* entry, gpointer user_data);

// Main browser window logic
int main(int argc, char* argv[]) {
    gtk_init(&argc, &argv);

    BrowserState browser;
    browser.currentUrl = "page.html";
    browser_load_url(browser, browser.currentUrl, "style.css");

    // --- GTK UI ---
    GtkWidget* window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Yaznbook Browser");
    gtk_window_set_default_size(GTK_WINDOW(window), 900, 700);

    GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    // URL toolbar
    GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);
    GtkWidget* url_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(url_entry), browser.currentUrl.c_str());
    GtkWidget* go_button = gtk_button_new_with_label("Go");
    GtkWidget* reload_button = gtk_button_new_with_label("Reload");
    gtk_box_pack_start(GTK_BOX(hbox), url_entry,   TRUE, TRUE, 2);
    gtk_box_pack_start(GTK_BOX(hbox), go_button,   FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(hbox), reload_button, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 2);

    // HTML/CSS viewport
    GtkWidget* drawing_area = gtk_drawing_area_new();
    gtk_box_pack_start(GTK_BOX(vbox), drawing_area, TRUE, TRUE, 0);

    gtk_container_add(GTK_CONTAINER(window), vbox);

    // Set up render data for painting
    auto render_data = std::make_unique<GtkRenderData>();
    render_data->renderer = &browser.renderer;
    render_data->dom = browser.dom.get();

    g_signal_connect(G_OBJECT(drawing_area), "draw", G_CALLBACK(on_draw_event), render_data.get());
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    // Save pointers to UI and state
    g_object_set_data(G_OBJECT(window),      "browser_state", &browser);
    g_object_set_data(G_OBJECT(window),      "drawing_area", drawing_area);
    g_object_set_data(G_OBJECT(window),      "render_data", render_data.get());
    g_object_set_data(G_OBJECT(url_entry),   "browser_state", &browser);
    g_object_set_data(G_OBJECT(url_entry),   "window", window);

    // UI callbacks for controls
    g_signal_connect(go_button,    "clicked", G_CALLBACK(on_go_button_clicked), url_entry);
    g_signal_connect(url_entry,    "activate", G_CALLBACK(on_url_entry_activate), url_entry);
    g_signal_connect(reload_button,"clicked", G_CALLBACK(on_reload_button_clicked), url_entry);

    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
// Paint the DOM tree
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data) {
    GtkRenderData* render_data = static_cast<GtkRenderData*>(user_data);
    if (render_data && render_data->renderer && render_data->dom) {
        cairo_set_antialias(cr, CAIRO_ANTIALIAS_BEST);
        render_data->renderer->render(cr, render_data->dom);
    }
    return FALSE;
}

// Handle Go (navigate)
static void on_go_button_clicked(GtkButton* /*button*/, gpointer entry_widget) {
    GtkEntry* entry = GTK_ENTRY(entry_widget);
    GtkWidget* window = GTK_WIDGET(g_object_get_data(G_OBJECT(entry), "window"));
    BrowserState* browser = (BrowserState*)g_object_get_data(G_OBJECT(window), "browser_state");
    GtkWidget* drawing_area = GTK_WIDGET(g_object_get_data(G_OBJECT(window), "drawing_area"));
    GtkRenderData* render_data = (GtkRenderData*)g_object_get_data(G_OBJECT(window), "render_data");

    std::string url = gtk_entry_get_text(entry);
    if (!url.empty()) {
        browser->currentUrl = url;
        browser_load_url(*browser, url, "style.css");
        render_data->dom = browser->dom.get();
        gtk_widget_queue_draw(drawing_area);
    }
}

// Handle Reload button
static void on_reload_button_clicked(GtkButton* /*button*/, gpointer entry_widget) {
    GtkEntry* entry = GTK_ENTRY(entry_widget);
    GtkWidget* window = GTK_WIDGET(g_object_get_data(G_OBJECT(entry), "window"));
    BrowserState* browser = (BrowserState*)g_object_get_data(G_OBJECT(window), "browser_state");
    GtkWidget* drawing_area = GTK_WIDGET(g_object_get_data(G_OBJECT(window), "drawing_area"));
    GtkRenderData* render_data = (GtkRenderData*)g_object_get_data(G_OBJECT(window), "render_data");

    if (!browser->currentUrl.empty()) {
        browser_load_url(*browser, browser->currentUrl, "style.css");
        render_data->dom = browser->dom.get();
        gtk_widget_queue_draw(drawing_area);
    }
}

// Handle pressing Enter in the URL bar
static void on_url_entry_activate(GtkEntry* entry, gpointer entry_widget) {
    on_go_button_clicked(nullptr, entry_widget);
}
