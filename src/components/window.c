#include "../vexto-quick-settings.h"

static void on_volume_changed(GtkRange *range, gpointer data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)data;
    double vol = gtk_range_get_value(range) / 100.0;
    vexto_quick_settings_audio_set_volume(qs, vol);
}

static void on_network_clicked(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)data;
    if (qs) vexto_quick_settings_network_toggle(qs);
}

static void on_bluetooth_clicked(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)data;
    if (qs) vexto_quick_settings_bluetooth_toggle(qs);
}

static void on_settings_clicked(GtkButton *btn, gpointer data) {
    g_spawn_command_line_async("xfce4-settings-manager", NULL);
}

static void on_header_clicked(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)data;
    if (!qs) return;

    if (qs->calendar_window && gtk_widget_get_visible(qs->calendar_window)) {
        gtk_widget_hide(qs->calendar_window);
    } else {
        if (!qs->calendar_window) {
            qs->calendar_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
            gtk_window_set_decorated(GTK_WINDOW(qs->calendar_window), FALSE);
            gtk_window_set_resizable(GTK_WINDOW(qs->calendar_window), FALSE);
            gtk_window_set_type_hint(GTK_WINDOW(qs->calendar_window), GDK_WINDOW_TYPE_HINT_POPUP_MENU);
            gtk_widget_set_name(qs->calendar_window, "quick-settings-calendar-window");
            
            GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
            gtk_container_set_border_width(GTK_CONTAINER(box), 8);
            gtk_container_add(GTK_CONTAINER(qs->calendar_window), box);
            
            qs->calendar = gtk_calendar_new();
            gtk_box_pack_start(GTK_BOX(box), qs->calendar, TRUE, TRUE, 0);
            
            GdkScreen *screen = gtk_widget_get_screen(qs->calendar_window);
            GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
            if (visual) gtk_widget_set_visual(qs->calendar_window, visual);
        }
        
        gint x, y, w, h;
        gtk_window_get_position(GTK_WINDOW(qs->window), &x, &y);
        gtk_window_get_size(GTK_WINDOW(qs->window), &w, &h);
        
        /* Posiciona à esquerda da janela principal */
        gtk_window_move(GTK_WINDOW(qs->calendar_window), x - 260, y);
        gtk_widget_show_all(qs->calendar_window);
        gtk_window_present(GTK_WINDOW(qs->calendar_window));
    }
}

static gboolean on_window_focus_out(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)data;
    vexto_quick_settings_window_hide(qs);
    return FALSE;
}

static GtkWidget* create_tile(VextoQuickSettings *qs, const gchar *icon_name, const gchar *text, 
                              GtkWidget **icon_out, GtkWidget **label_out, GCallback callback) {
    GtkWidget *event_box = gtk_event_box_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(event_box), box);
    
    gtk_style_context_add_class(gtk_widget_get_style_context(event_box), "quick-settings-tile");
    
    *icon_out = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_LARGE_TOOLBAR);
    *label_out = gtk_label_new(text);
    gtk_label_set_justify(GTK_LABEL(*label_out), GTK_JUSTIFY_CENTER);
    
    gtk_box_pack_start(GTK_BOX(box), *icon_out, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), *label_out, FALSE, FALSE, 0);

    gtk_widget_set_size_request(event_box, -1, 100);

    g_signal_connect(event_box, "button-press-event", callback, qs);
    
    return event_box;
}

void vexto_quick_settings_ui_update_all(VextoQuickSettings *qs) {
    if (!qs || !qs->window) return;

    /* Network Update */
    if (qs->network_label && qs->network_icon && qs->network_tile) {
        gtk_label_set_text(GTK_LABEL(qs->network_label), qs->network.ssid ? qs->network.ssid : "Desconectado");
        
        const char *net_icon = "network-wireless-symbolic";
        if (qs->network.ssid && g_strcmp0(qs->network.ssid, "Ethernet") == 0) {
            net_icon = "network-wired-symbolic";
        }
        gtk_image_set_from_icon_name(GTK_IMAGE(qs->network_icon), net_icon, GTK_ICON_SIZE_LARGE_TOOLBAR);

        GtkStyleContext *ctx = gtk_widget_get_style_context(qs->network_tile);
        if (qs->network.active) {
            gtk_style_context_add_class(ctx, "quick-settings-tile-active");
        } else {
            gtk_style_context_remove_class(ctx, "quick-settings-tile-active");
        }
    }

    /* Bluetooth Update */
    if (qs->bluetooth_label && qs->bluetooth_icon && qs->bluetooth_tile) {
        gtk_label_set_text(GTK_LABEL(qs->bluetooth_label), qs->bluetooth.powered ? "Ativo" : "Inativo");
        
        GtkStyleContext *ctx = gtk_widget_get_style_context(qs->bluetooth_tile);
        if (qs->bluetooth.powered) {
            gtk_style_context_add_class(ctx, "quick-settings-tile-active");
        } else {
            gtk_style_context_remove_class(ctx, "quick-settings-tile-active");
        }
    }

    /* Audio Update */
    if (qs->volume_slider && qs->volume_percent_label) {
        g_signal_handlers_block_by_func(qs->volume_slider, on_volume_changed, qs);
        gtk_range_set_value(GTK_RANGE(qs->volume_slider), qs->audio.volume * 100.0);
        g_signal_handlers_unblock_by_func(qs->volume_slider, on_volume_changed, qs);
        
        char vol_text[16];
        snprintf(vol_text, sizeof(vol_text), "%d%%", (int)(qs->audio.volume * 100));
        gtk_label_set_text(GTK_LABEL(qs->volume_percent_label), vol_text);
    }

    /* Battery Update */
    if (qs->battery_label && qs->battery_icon && qs->power.present) {
        char batt_text[16];
        snprintf(batt_text, sizeof(batt_text), "%d%%", (int)qs->power.percentage);
        gtk_label_set_text(GTK_LABEL(qs->battery_label), batt_text);
        
        const char *icon = qs->power.charging ? "battery-full-charging-symbolic" : "battery-full-symbolic";
        gtk_image_set_from_icon_name(GTK_IMAGE(qs->battery_icon), icon, GTK_ICON_SIZE_BUTTON);
        
        /* Panel sync */
        if (qs->panel_battery_icon) {
            gtk_image_set_from_icon_name(GTK_IMAGE(qs->panel_battery_icon), icon, GTK_ICON_SIZE_MENU);
        }
    }

    /* Audio Panel Icon Sync */
    if (qs->panel_audio_icon) {
        const char *aud_icon = "audio-volume-muted-symbolic";
        if (!qs->audio.muted && qs->audio.volume > 0) {
            if (qs->audio.volume < 0.3) aud_icon = "audio-volume-low-symbolic";
            else if (qs->audio.volume < 0.7) aud_icon = "audio-volume-medium-symbolic";
            else aud_icon = "audio-volume-high-symbolic";
        }
        gtk_image_set_from_icon_name(GTK_IMAGE(qs->panel_audio_icon), aud_icon, GTK_ICON_SIZE_MENU);
    }

    /* Network Panel Icon Sync */
    if (qs->panel_network_icon && qs->network_tile) {
        const char *net_icon = "network-offline-symbolic";
        if (qs->network.ssid) {
            if (g_strcmp0(qs->network.ssid, "Ethernet") == 0) net_icon = "network-wired-symbolic";
            else if (qs->network.active) net_icon = "network-wireless-symbolic";
        }
        gtk_image_set_from_icon_name(GTK_IMAGE(qs->panel_network_icon), net_icon, GTK_ICON_SIZE_MENU);
    }

    /* Time and Date Update */
    if (qs->time_label && qs->date_label) {
        GDateTime *now = g_date_time_new_now_local();
        gchar *time_str = g_date_time_format(now, "%H:%M");
        gchar *date_str = g_date_time_format(now, "%a, %e de %B");
        
        gtk_label_set_text(GTK_LABEL(qs->time_label), time_str);
        gtk_label_set_text(GTK_LABEL(qs->date_label), date_str);
        
        g_free(time_str);
        g_free(date_str);
        g_date_time_unref(now);
    }
}

void vexto_quick_settings_window_init(VextoQuickSettings *qs) {
    qs->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_resizable(GTK_WINDOW(qs->window), FALSE);
    gtk_window_set_decorated(GTK_WINDOW(qs->window), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(qs->window), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(qs->window), GDK_WINDOW_TYPE_HINT_POPUP_MENU);
    gtk_widget_set_name(qs->window, "vexto-quick-settings-window");

    GdkScreen *screen = gtk_widget_get_screen(qs->window);
    GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
    if (visual) gtk_widget_set_visual(qs->window, visual);

    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_container_set_border_width(GTK_CONTAINER(main_box), 16);
    gtk_container_add(GTK_CONTAINER(qs->window), main_box);

    /* Header: Time and Date */
    GtkWidget *header_eb = gtk_event_box_new();
    gtk_event_box_set_visible_window(GTK_EVENT_BOX(header_eb), TRUE);
    gtk_widget_add_events(header_eb, GDK_BUTTON_PRESS_MASK);
    
    GtkWidget *header_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    qs->time_label = gtk_label_new(NULL);
    qs->date_label = gtk_label_new(NULL);
    gtk_widget_set_name(qs->time_label, "quick-settings-time");
    gtk_widget_set_name(qs->date_label, "quick-settings-date");
    
    gtk_box_pack_start(GTK_BOX(header_box), qs->time_label, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(header_box), qs->date_label, FALSE, FALSE, 0);
    
    gtk_container_add(GTK_CONTAINER(header_eb), header_box);
    gtk_box_pack_start(GTK_BOX(main_box), header_eb, FALSE, FALSE, 0);
    
    g_signal_connect(header_eb, "button-press-event", G_CALLBACK(on_header_clicked), qs);

    /* Row 1: Tiles */
    GtkWidget *tiles_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(tiles_box), TRUE);
    gtk_box_pack_start(GTK_BOX(main_box), tiles_box, FALSE, FALSE, 0);

    qs->network_tile = create_tile(qs, "network-wireless-symbolic", "...", 
                                  &qs->network_icon, &qs->network_label, G_CALLBACK(on_network_clicked));
    gtk_box_pack_start(GTK_BOX(tiles_box), qs->network_tile, TRUE, TRUE, 0);

    qs->bluetooth_tile = create_tile(qs, "bluetooth-active-symbolic", "...", 
                                    &qs->bluetooth_icon, &qs->bluetooth_label, G_CALLBACK(on_bluetooth_clicked));
    gtk_box_pack_start(GTK_BOX(tiles_box), qs->bluetooth_tile, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(main_box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);

    /* Volume */
    GtkWidget *vol_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_pack_start(GTK_BOX(main_box), vol_box, FALSE, FALSE, 0);
    GtkWidget *vol_icon = gtk_image_new_from_icon_name("audio-speakers-symbolic", GTK_ICON_SIZE_BUTTON);
    qs->volume_slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
    gtk_scale_set_draw_value(GTK_SCALE(qs->volume_slider), FALSE);
    qs->volume_percent_label = gtk_label_new("0%");
    gtk_widget_set_hexpand(qs->volume_slider, TRUE);
    gtk_box_pack_start(GTK_BOX(vol_box), vol_icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vol_box), qs->volume_slider, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vol_box), qs->volume_percent_label, FALSE, FALSE, 0);

    g_signal_connect(qs->volume_slider, "value-changed", G_CALLBACK(on_volume_changed), qs);

    /* Footer */
    GtkWidget *footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer), "quick-settings-footer");
    gtk_box_pack_end(GTK_BOX(main_box), footer, FALSE, FALSE, 0);

    qs->battery_icon = gtk_image_new_from_icon_name("battery-missing-symbolic", GTK_ICON_SIZE_BUTTON);
    qs->battery_label = gtk_label_new("N/A");
    GtkWidget *batt_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(batt_box), qs->battery_icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(batt_box), qs->battery_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(footer), batt_box, FALSE, FALSE, 0);

    GtkWidget *settings_btn = gtk_button_new_from_icon_name("emblem-system-symbolic", GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_name(settings_btn, "quick-settings-settings-button");
    gtk_box_pack_end(GTK_BOX(footer), settings_btn, FALSE, FALSE, 0);
    g_signal_connect(settings_btn, "clicked", G_CALLBACK(on_settings_clicked), NULL);

    g_signal_connect(qs->window, "focus-out-event", G_CALLBACK(on_window_focus_out), qs);
    
    gtk_widget_show_all(main_box);
}

void vexto_quick_settings_window_show(VextoQuickSettings *qs) {
    if (!qs->window) return;
    gint x, y;
    GdkWindow *gdk_win = gtk_widget_get_window(qs->panel_button);
    if (gdk_win) {
        gdk_window_get_origin(gdk_win, &x, &y);
        y -= (POPUP_HEIGHT + 8);
    }
    gtk_window_move(GTK_WINDOW(qs->window), x, y);
    gtk_window_set_default_size(GTK_WINDOW(qs->window), POPUP_WIDTH, POPUP_HEIGHT);
    
    vexto_quick_settings_ui_update_all(qs);
    gtk_widget_show_all(qs->window);
    gtk_window_present(GTK_WINDOW(qs->window));
    gtk_widget_grab_focus(qs->window);
}

void vexto_quick_settings_window_hide(VextoQuickSettings *qs) {
    if (qs->window) gtk_widget_hide(qs->window);
    if (qs->calendar_window) gtk_widget_hide(qs->calendar_window);
}
