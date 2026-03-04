#include <gtk/gtk.h>
#include "style.h"

void vexto_quick_settings_style_init(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    GdkDisplay *display = gdk_display_get_default();
    GdkScreen *screen = gdk_display_get_default_screen(display);

    gtk_style_context_add_provider_for_screen(screen,
                                              GTK_STYLE_PROVIDER(provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    const gchar *css_path = "/usr/share/vexto-quick-settings/styles/main.css";
    GError *error = NULL;
    if (!gtk_css_provider_load_from_path(provider, css_path, &error)) {
        g_warning("CSS Load Error: %s (falling back to local data/styles/main.css)", error->message);
        g_error_free(error);
        /* Fallback para desenvolvimento local */
        gtk_css_provider_load_from_path(provider, "data/styles/main.css", NULL);
    }
    g_object_unref(provider);
}

void vexto_quick_settings_style_apply(GtkWidget *widget) {
    /* Aplicado via CSS Provider global */
}
