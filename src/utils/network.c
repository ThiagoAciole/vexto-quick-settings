#include <NetworkManager.h>
#include <string.h>
#include "../vexto-quick-settings.h"

static gboolean update_ui_idle(gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) vexto_quick_settings_ui_update_all(qs);
    return FALSE;
}

static void update_network_state(VextoQuickSettings *qs) {
    NMClient *client = NM_CLIENT(qs->network_data);
    if (!client) return;

    qs->network.active = nm_client_wireless_get_enabled(client);
    NMState s = nm_client_get_state(client);
    gboolean connected = (s >= NM_STATE_CONNECTED_LOCAL);

    if (qs->network.ssid) {
        g_free(qs->network.ssid);
        qs->network.ssid = NULL;
    }

    if (connected) {
        const GPtrArray *active = nm_client_get_active_connections(client);
        gboolean found = FALSE;

        for (guint i = 0; active && i < active->len; i++) {
            NMActiveConnection *ac = active->pdata[i];
            const char *type = nm_active_connection_get_connection_type(ac);

            if (g_str_has_prefix(type, "802-11")) {
                const GPtrArray *devs = nm_active_connection_get_devices(ac);
                if (devs && devs->len > 0) {
                    NMDeviceWifi *dev = NM_DEVICE_WIFI(devs->pdata[0]);
                    NMAccessPoint *ap = nm_device_wifi_get_active_access_point(dev);
                    if (ap) {
                        qs->network.strength = nm_access_point_get_strength(ap);
                        GBytes *ssid_bytes = nm_access_point_get_ssid(ap);
                        if (ssid_bytes) {
                            size_t len;
                            const char *data = g_bytes_get_data(ssid_bytes, &len);
                            qs->network.ssid = g_strndup(data, len);
                        }
                    }
                }
                found = TRUE;
                break;
            } else if (g_str_has_prefix(type, "802-3")) {
                qs->network.ssid = g_strdup("Ethernet");
                qs->network.strength = 100;
                found = TRUE;
                break;
            }
        }
        if (!found) qs->network.ssid = g_strdup("Conectado");
    } else {
        qs->network.ssid = g_strdup(qs->network.active ? "Sem Conexão" : "Desconectado");
        qs->network.strength = 0;
    }

    g_idle_add(update_ui_idle, qs);
}

static void on_nm_notify(GObject *obj, GParamSpec *pspec, gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) update_network_state(qs);
}

static void on_nm_ready(GObject *obj, GAsyncResult *res, gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    GError *error = NULL;
    NMClient *client = nm_client_new_finish(res, &error);

    if (error) {
        g_warning("Falha ao conectar ao NetworkManager: %s", error->message);
        g_error_free(error);
        return;
    }

    if (qs) {
        qs->network_data = client;
        g_signal_connect(client, "notify::state", G_CALLBACK(on_nm_notify), qs);
        g_signal_connect(client, "notify::active-connections", G_CALLBACK(on_nm_notify), qs);
        g_signal_connect(client, "notify::wireless-enabled", G_CALLBACK(on_nm_notify), qs);
        update_network_state(qs);
    }
}

void vexto_quick_settings_network_init(VextoQuickSettings *qs) {
    nm_client_new_async(NULL, on_nm_ready, qs);
}

void vexto_quick_settings_network_cleanup(VextoQuickSettings *qs) {
    if (qs->network_data) {
        g_object_unref(NM_CLIENT(qs->network_data));
        qs->network_data = NULL;
    }
    if (qs->network.ssid) {
        g_free(qs->network.ssid);
        qs->network.ssid = NULL;
    }
}

void vexto_quick_settings_network_toggle(VextoQuickSettings *qs) {
    NMClient *client = NM_CLIENT(qs->network_data);
    if (!client) return;

    gboolean enabled = nm_client_wireless_get_enabled(client);
    g_object_set(client, NM_CLIENT_WIRELESS_ENABLED, !enabled, NULL);
}
