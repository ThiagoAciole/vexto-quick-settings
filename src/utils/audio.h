#ifndef __VEXTO_QUICK_SETTINGS_AUDIO_H__
#define __VEXTO_QUICK_SETTINGS_AUDIO_H__

#include "../vexto-quick-settings.h"

void vexto_quick_settings_audio_init(VextoQuickSettings *qs);
void vexto_quick_settings_audio_cleanup(VextoQuickSettings *qs);
void vexto_quick_settings_audio_set_volume(VextoQuickSettings *qs, double volume);

#endif
