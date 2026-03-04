#include <pulse/pulseaudio.h>
#include "../vexto-quick-settings.h"

typedef struct {
    pa_threaded_mainloop *mainloop;
    pa_context *context;
    uint32_t sink_index;
} PulseData;

static gboolean update_ui_idle(gpointer user_data) {
    VextoQuickSettings *qs = (VextoQuickSettings *)user_data;
    if (qs) vexto_quick_settings_ui_update_all(qs);
    return FALSE;
}

static void sink_info_cb(pa_context *c, const pa_sink_info *i, int eol, void *userdata) {
    VextoQuickSettings *qs = (VextoQuickSettings *)userdata;
    if (eol > 0 || !i || !qs) return;

    qs->audio.volume = (double)pa_cvolume_avg(&i->volume) / PA_VOLUME_NORM;
    qs->audio.muted = (gboolean)i->mute;
    
    g_idle_add(update_ui_idle, qs);
}

static void subscribe_cb(pa_context *c, pa_subscription_event_type_t t, uint32_t idx, void *userdata) {
    if ((t & PA_SUBSCRIPTION_EVENT_FACILITY_MASK) == PA_SUBSCRIPTION_EVENT_SINK) {
        pa_context_get_sink_info_by_index(c, idx, sink_info_cb, userdata);
    }
}

static void context_state_cb(pa_context *c, void *userdata) {
    VextoQuickSettings *qs = (VextoQuickSettings *)userdata;
    switch (pa_context_get_state(c)) {
        case PA_CONTEXT_READY:
            pa_context_set_subscribe_callback(c, subscribe_cb, qs);
            pa_context_subscribe(c, PA_SUBSCRIPTION_MASK_SINK, NULL, NULL);
            pa_context_get_sink_info_list(c, sink_info_cb, qs);
            break;
        case PA_CONTEXT_FAILED:
        case PA_CONTEXT_TERMINATED:
            g_warning("PulseAudio Context Lost");
            break;
        default: break;
    }
}

void vexto_quick_settings_audio_init(VextoQuickSettings *qs) {
    if (!qs) return;
    PulseData *pt = g_new0(PulseData, 1);
    qs->audio_data = pt;

    pt->mainloop = pa_threaded_mainloop_new();
    if (!pt->mainloop) return;

    pt->context = pa_context_new(pa_threaded_mainloop_get_api(pt->mainloop), "VextoQuickSettings");
    
    pa_context_set_state_callback(pt->context, context_state_cb, qs);
    pa_threaded_mainloop_start(pt->mainloop);
    
    pa_threaded_mainloop_lock(pt->mainloop);
    pa_context_connect(pt->context, NULL, PA_CONTEXT_NOFLAGS, NULL);
    pa_threaded_mainloop_unlock(pt->mainloop);
}

void vexto_quick_settings_audio_cleanup(VextoQuickSettings *qs) {
    if (!qs || !qs->audio_data) return;
    PulseData *pt = (PulseData *)qs->audio_data;
    
    pa_threaded_mainloop_stop(pt->mainloop);
    pa_context_disconnect(pt->context);
    pa_context_unref(pt->context);
    pa_threaded_mainloop_free(pt->mainloop);
    g_free(pt);
    qs->audio_data = NULL;
}

void vexto_quick_settings_audio_set_volume(VextoQuickSettings *qs, double volume) {
    if (!qs || !qs->audio_data) return;
    PulseData *pt = (PulseData *)qs->audio_data;

    pa_threaded_mainloop_lock(pt->mainloop);
    
    pa_volume_t v = (pa_volume_t)(volume * PA_VOLUME_NORM);
    pa_cvolume cv;
    pa_cvolume_set(&cv, 2, v); 
    
    /* Tentamos setar no sink 0 (fallback comum) - idealmente seria o @DEFAULT_SINK@ */
    pa_context_set_sink_volume_by_index(pt->context, 0, &cv, NULL, NULL);
    
    pa_threaded_mainloop_unlock(pt->mainloop);
}
