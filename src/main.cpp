#include "HtmlParser.h"
#include "CssParser.h"
#include "GtkRenderer.h"
#include "JsEngine.h" 
#include <iostream>
#include <memory>
#include <gtk/gtk.h>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <locale>

// Forward declaration for paint callback
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data);

// Browser state and logic
struct BrowserState {
    std::unique_ptr<Node> dom;
    std::string html;
    std::string css;
    std::vector<std::string> jsCode;
    std::string pageTitle;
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

std::string trim_string(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::string shell_escape(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size() + 2);
    for (char ch : value) {
        if (ch == '\'') {
            escaped += "'\\''";
        } else {
            escaped.push_back(ch);
        }
    }
    return escaped;
}

std::string fetch_url_content(const std::string& url) {
    std::string command = "curl -L --max-time 12 --silent --show-error '" + shell_escape(url) + "'";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) return "";

    std::string output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }

    const int exit_code = pclose(pipe);
    if (exit_code != 0) return "";
    return output;
}

bool looks_like_remote_url(const std::string& value) {
    return value.rfind("http://", 0) == 0 || value.rfind("https://", 0) == 0 || value.rfind("file://", 0) == 0;
}

bool looks_like_local_path(const std::string& value) {
    if (value.empty()) return false;
    if (looks_like_remote_url(value)) return false;
    if (value[0] == '/' || value[0] == '.') return true;
    if (value.find('/') != std::string::npos || value.find('\\') != std::string::npos) return true;

    static const std::vector<std::string> localExtensions = {
        ".html", ".htm", ".css", ".js", ".txt", ".xml", ".json", ".svg",
        ".png", ".jpg", ".jpeg", ".gif", ".ico", ".pdf"
    };

    const std::string lower = value;
    for (const auto& ext : localExtensions) {
        if (lower.size() >= ext.size() && lower.compare(lower.size() - ext.size(), ext.size(), ext) == 0) {
            return true;
        }
    }
    return false;
}

std::string normalize_url(const std::string& input) {
    std::string value = trim_string(input);
    if (value.empty()) return "";

    if (looks_like_remote_url(value)) {
        return value;
    }

    if (looks_like_local_path(value)) {
        return value;
    }

    return "https://" + value;
}

std::string read_file_or_url(const std::string& location) {
    std::string normalized = normalize_url(location);
    if (looks_like_remote_url(normalized)) {
        std::string content = fetch_url_content(normalized);
        if (!content.empty()) return content;
        return "<html><body><p>Unable to load remote page.</p></body></html>";
    }

    std::ifstream input(normalized);
    if (input) {
        std::stringstream ss;
        ss << input.rdbuf();
        return ss.str();
    }

    return "";
}

// Helper to load file contents
std::string read_file(const std::string& path) {
    return read_file_or_url(path);
}

std::string extract_page_title(Node* root) {
    if (!root) return "";
    if (root->tag == "title") return root->getDisplayText();
    for (const auto& child : root->children) {
        std::string title = extract_page_title(child.get());
        if (!title.empty()) return title;
    }
    return "";
}

void apply_window_title(GtkWidget* window, const std::string& title) {
    if (window) {
        gtk_window_set_title(GTK_WINDOW(window), title.empty() ? "Yaznbook Browser" : title.c_str());
    }
}

// Forward navigation
void browser_load_url(BrowserState& state, const std::string& htmlPath, const std::string& cssPath) {
    // Load HTML and CSS or fallback hardcoded if files missing
    std::string html = read_file(htmlPath);
    std::string css  = read_file(cssPath);
    if (html.empty()) {
        html =
        "<html>"
        "<head><title>Welcome to Yaznbook Webengine</title></head>"
        "<body>"
        "<h1 id='main-title' class='header'>Welcome to Yaznbook Webengine</h1>"
        "<p class='intro'>Yaznbook WebEngine is your entry to a modern, lightweight browser engine demo.</p>"
        "<div class='container'>"
        "<div class='card'>"
        "<h2>Live Layout Demo</h2>"
        "<div class='flex-row'>"
        "<div class='box one'>One</div><div class='box two'>Two</div><div class='box three'>Three</div>"
        "</div>"
        "<button class='btn'>Hover Me</button>"
        "</div>"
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
        "body { font-family: Arial, sans-serif; background: #ffffff; color: #111111; margin: 0; padding: 16px; }\n"
        "h1 { color: #3366cc; font-size: 32px; font-weight: bold; margin: 20px 0 12px 0; }\n"
        ".header { background-color: #e0ebff; padding: 14px; border-radius: 8px; }\n"
        ".intro { color: #009966; font-size: 17px; font-style: italic; margin-bottom: 18px; }\n"
        "strong { font-weight: bold; color: #b22222; }\n"
        ".container { border: 1px solid #d9d9d9; background: #ffffff; margin: 28px 0 0 0; padding: 20px 26px; border-radius: 10px; }\n"
        "ul { margin-top: 16px; }\n"
        "li { color: #333; margin-bottom: 6px; font-size: 15px; }\n"
        "em { font-style: italic; color: purple; }\n"
        "p { margin: 10px 2px; }\n"
        "img { width: 90px; height: 90px; border: 2px solid #849bc2; border-radius: 6px; margin-top: 8px; margin-bottom: 8px; display: block; }"
        ".flex-row { display: flex; gap: 12px; margin-top: 14px; align-items: center; }"
        ".box { padding: 12px 16px; border-radius: 6px; background: #eef4ff; color: #123; }"
        ".box.two { background: #e7fff0; }"
        ".card { position: relative; border: 1px solid #d3dce6; padding: 16px; border-radius: 10px; background: #fcfdff; }"
        ".btn { padding: 8px 12px; border: 1px solid #5a7ecf; background: #5a7ecf; color: white; border-radius: 6px; cursor: pointer; }"
        ".btn:hover { background: #4168b7; }"
        ".btn:active { background: #304f90; transform: scale(0.98); }"
        "@media max-width: 600px { .flex-row { display: block; } .box { margin-bottom: 8px; } }";
    }
    state.html = html;
    state.css = css;

    state.dom = state.htmlParser.parse(html);
    state.cssParser.apply(state.dom.get(), css);
    state.pageTitle = extract_page_title(state.dom.get());
    if (state.pageTitle.empty()) state.pageTitle = "Yaznbook Browser";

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
    std::locale::global(std::locale(""));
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
    GtkWidget* scrolled_window = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    GtkWidget* drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing_area, 900, 2000);
    gtk_container_add(GTK_CONTAINER(scrolled_window), drawing_area);
    gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 0);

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

    apply_window_title(window, browser.pageTitle);
    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
// Paint the DOM tree
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data) {
    GtkRenderData* render_data = static_cast<GtkRenderData*>(user_data);
    if (render_data && render_data->renderer && render_data->dom) {
        GtkWidget* parent = gtk_widget_get_parent(widget);
        if (parent && GTK_IS_SCROLLED_WINDOW(parent)) {
            GtkAdjustment* adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(parent));
            if (adjustment) {
                cairo_translate(cr, 0, -gtk_adjustment_get_value(adjustment));
            }
        }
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
        browser->currentUrl = normalize_url(url);
        browser_load_url(*browser, browser->currentUrl, "style.css");
        render_data->dom = browser->dom.get();
        apply_window_title(window, browser->pageTitle);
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
