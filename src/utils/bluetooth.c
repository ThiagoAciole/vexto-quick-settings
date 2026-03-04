#include <gio/gio.h>
#include "../vexto-quick-settings.h"

static gboolean update_ui_idle(gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) vexto_quick_settings_ui_update_all(qs);
    return FALSE;
}

static void update_bluetooth_state(VextoQuickSettings *qs) {
    GDBusProxy *proxy = G_DBUS_PROXY(qs->bluetooth_data);
    if (!proxy) return;

    GVariant *v = g_dbus_proxy_get_cached_property(proxy, "Powered");
    if (v) {
        qs->bluetooth.powered = g_variant_get_boolean(v);
        g_variant_unref(v);
    }
    
    g_idle_add(update_ui_idle, qs);
}

static void on_bluetooth_signal(GDBusProxy *proxy, char *sender, char *signal, GVariant *params, gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) update_bluetooth_state(qs);
}

static void on_bluetooth_proxy_ready(GObject *source, GAsyncResult *res, gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    GError *error = NULL;
    GDBusProxy *proxy = g_dbus_proxy_new_for_bus_finish(res, &error);

    if (error) {
        g_warning("Bluetooth D-Bus Error: %s", error->message);
        g_error_free(error);
        return;
    }

    if (qs) {
        qs->bluetooth_data = proxy;
        g_signal_connect(proxy, "g-properties-changed", G_CALLBACK(on_bluetooth_signal), qs);
        update_bluetooth_state(qs);
    }
}

void vexto_quick_settings_bluetooth_init(VextoQuickSettings *qs) {
    g_dbus_proxy_new_for_bus(G_BUS_TYPE_SYSTEM,
                             G_DBUS_PROXY_FLAGS_NONE,
                             NULL,
                             "org.bluez",
                             "/org/bluez/hci0",
                             "org.bluez.Adapter1",
                             NULL,
                             on_bluetooth_proxy_ready,
                             qs);
}

void vexto_quick_settings_bluetooth_cleanup(VextoQuickSettings *qs) {
    if (qs->bluetooth_data) {
        g_object_unref(qs->bluetooth_data);
        qs->bluetooth_data = NULL;
    }
}

void vexto_quick_settings_bluetooth_toggle(VextoQuickSettings *qs) {
    GDBusProxy *proxy = G_DBUS_PROXY(qs->bluetooth_data);
    if (!proxy) return;

    gboolean next_state = !qs->bluetooth.powered;
    
    g_dbus_proxy_call(proxy,
                      "org.freedesktop.DBus.Properties.Set",
                      g_variant_new("(ssv)", 
                                    "org.bluez.Adapter1", 
                                    "Powered", 
                                    g_variant_new_boolean(next_state)),
                      G_DBUS_CALL_FLAGS_NONE,
                      -1,
                      NULL,
                      NULL,
                      NULL);
    
    /* Feedback imediato */
    qs->bluetooth.powered = next_state;
    g_idle_add(update_ui_idle, qs);
}
