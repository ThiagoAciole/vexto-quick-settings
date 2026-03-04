#include <upower.h>
#include "../vexto-quick-settings.h"

static gboolean update_ui_idle(gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) vexto_quick_settings_ui_update_all(qs);
    return FALSE;
}

static void update_power_state(UpDevice *device, VextoQuickSettings *qs) {
    UpDeviceKind kind;
    UpDeviceState state;
    double percentage;

    if (!qs) return;

    g_object_get(device, 
                 "kind", &kind,
                 "state", &state,
                 "percentage", &percentage,
                 NULL);

    if (kind == UP_DEVICE_KIND_BATTERY || kind == UP_DEVICE_KIND_UPS) {
        qs->power.present = TRUE;
        qs->power.percentage = percentage;
        qs->power.charging = (state == UP_DEVICE_STATE_CHARGING || state == UP_DEVICE_STATE_PENDING_CHARGE);
    }
    g_idle_add(update_ui_idle, qs);
}

static void on_device_changed(UpDevice *device, GParamSpec *pspec, gpointer user_data) {
    update_power_state(device, (VextoQuickSettings *)user_data);
}

void vexto_quick_settings_power_init(VextoQuickSettings *qs) {
    UpClient *client = up_client_new();
    if (!client) {
        qs->power.present = FALSE;
        return;
    }

    UpDevice *device = up_client_get_display_device(client);
    if (device) {
        qs->power_data = device;
        g_signal_connect(device, "notify", G_CALLBACK(on_device_changed), qs);
        update_power_state(device, qs);
    } else {
        qs->power.present = FALSE;
    }
    g_object_unref(client);
}

void vexto_quick_settings_power_cleanup(VextoQuickSettings *qs) {
    if (qs->power_data) {
        g_object_unref(qs->power_data);
    }
}
