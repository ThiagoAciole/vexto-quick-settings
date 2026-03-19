#ifndef __VEXTO_QUICK_SETTINGS_AUDIO_H__
#define __VEXTO_QUICK_SETTINGS_AUDIO_H__

#include "../labs-quick-settings.h"

void labs_quick_settings_audio_init(LabsQuickSettings *qs);
void labs_quick_settings_audio_cleanup(LabsQuickSettings *qs);
void labs_quick_settings_audio_set_volume(LabsQuickSettings *qs, double volume);

#endif
