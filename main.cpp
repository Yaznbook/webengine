#include "HtmlParser.h"
#include "CssParser.h"
#include "GtkRenderer.h"  // استخدم Renderer الخاص بـ GTK
#include <iostream>
#include <gtk/gtk.h>

// Forward declaration for paint callback
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data);

// بيانات تمرر للـ GTK callback
struct GtkRenderData {
    GtkRenderer* renderer;
    Node* dom;
};

int main(int argc, char* argv[]) {
    std::string html =
        "<html>"
        "<head><title>Test Page</title></head>"
        "<body>"
        "<h1 id='main-title' class='header'>Welcome to WebEngine</h1>"
        "<p class='intro'>This is a <strong>powerful</strong> web rendering engine.</p>"
        "<div class='container'>"
        "<span>Inline text</span>"
        "<p>More content with <em>emphasis</em></p>"
        "</div>"
        "<img src='https://market.yaznbook.com/icon.png' alt='Logo' />"
        "</body>"
        "</html>";

    std::string css =
        "h1 { color: blue; font-size: 24px; font-weight: bold; }\n"
        ".header { background-color: lightblue; padding: 10px; }\n"
        ".intro { color: green; font-style: italic; }\n"
        "strong { font-weight: bold; color: darkred; }\n"
        ".container { border: 1px solid black; margin: 20px; padding: 15px; }\n"
        "span { color: blue; }\n"
        "em { font-style: italic; color: purple; }\n"
        "p { margin: 10px 0; }\n"
        "img { width: 100px; height: 100px; border: 2px solid gray; }";

    HtmlParser htmlParser;
    CssParser cssParser;
    GtkRenderer renderer;  // استخدم GtkRenderer هنا

    Node* dom = htmlParser.parse(html);
    cssParser.apply(dom, css);

    // Initialize GTK
    gtk_init(&argc, &argv);

    GtkWidget* window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "GTK WebEngine Demo");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);

    GtkWidget* drawing_area = gtk_drawing_area_new();
    gtk_container_add(GTK_CONTAINER(window), drawing_area);

    // Set up user data for rendering
    GtkRenderData* render_data = new GtkRenderData{ &renderer, dom };

    // Connect the draw event to our callback
    g_signal_connect(G_OBJECT(drawing_area), "draw", G_CALLBACK(on_draw_event), render_data);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    gtk_widget_show_all(window);

    gtk_main();

    // Cleanup
    delete dom;
    delete render_data;
    return 0;
}

// GTK paint callback; يرسم باستخدام GtkRenderer
gboolean on_draw_event(GtkWidget* widget, cairo_t* cr, gpointer user_data) {
    GtkRenderData* render_data = static_cast<GtkRenderData*>(user_data);
    if (render_data && render_data->renderer && render_data->dom) {
        render_data->renderer->render(cr, render_data->dom);
    }
    return FALSE;
}
