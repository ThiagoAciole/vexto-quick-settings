#ifndef __VEXTO_QUICK_SETTINGS_H__
#define __VEXTO_QUICK_SETTINGS_H__

#include <gtk/gtk.h>
#include <libxfce4panel/libxfce4panel.h>
#include <libxfce4ui/libxfce4ui.h>
#include <libxfce4util/libxfce4util.h>

/* Constants */
#define PLUGIN_NAME "Vexto Quick Settings"
#define PLUGIN_ID "vexto-quick-settings"
#define POPUP_WIDTH 320
#define POPUP_HEIGHT 300

/* Main Plugin Structure */

typedef struct {
  gchar *ssid;
  gboolean active;
  int strength;
} NetworkState;

typedef struct {
  double volume;
  gboolean muted;
} AudioState;

typedef struct {
  double percentage;
  gboolean charging;
  gboolean present;
} PowerState;

typedef struct {
  gboolean powered;
  gchar *device_name;
} BluetoothState;

typedef struct {
  XfcePanelPlugin *plugin;

  /* UI Components */
  GtkWidget *panel_button;
  GtkWidget *panel_box;
  GtkWidget *panel_label;
  GtkWidget *panel_audio_icon;
  GtkWidget *panel_network_icon;
  GtkWidget *panel_battery_icon;
  GtkWidget *window;
  
  /* Popup UI elements */
  GtkWidget *main_box;
  GtkWidget *time_label;
  GtkWidget *date_label;
  GtkWidget *calendar_window;
  GtkWidget *calendar;
  GtkWidget *network_tile;
  GtkWidget *network_icon;
  GtkWidget *network_label;
  GtkWidget *bluetooth_tile;
  GtkWidget *bluetooth_icon;
  GtkWidget *bluetooth_label;
  GtkWidget *volume_slider;
  GtkWidget *volume_percent_label;
  GtkWidget *battery_icon;
  GtkWidget *battery_label;

  /* System States */
  NetworkState network;
  AudioState audio;
  PowerState power;
  BluetoothState bluetooth;

  /* Handle de atualização */
  guint time_update_id;
  
  /* Internal context objects */
  void *audio_data;     /* Pulse context bits */
  void *network_data;   /* NM Client bits */
  void *power_data;     /* UPower bits */
  void *bluetooth_data; /* D-Bus bits */
} VextoQuickSettings;

/* --- Component Functions --- */

/* Janela & UI */
void vexto_quick_settings_window_init(VextoQuickSettings *qs);
void vexto_quick_settings_window_show(VextoQuickSettings *qs);
void vexto_quick_settings_window_hide(VextoQuickSettings *qs);
void vexto_quick_settings_ui_update_all(VextoQuickSettings *qs);

/* Estilo */
void vexto_quick_settings_style_init(void);
void vexto_quick_settings_style_apply(GtkWidget *widget);

/* Integração de Rede (NM) */
void vexto_quick_settings_network_init(VextoQuickSettings *qs);
void vexto_quick_settings_network_cleanup(VextoQuickSettings *qs);
void vexto_quick_settings_network_toggle(VextoQuickSettings *qs);

/* Integração de Áudio (Pulse) */
void vexto_quick_settings_audio_init(VextoQuickSettings *qs);
void vexto_quick_settings_audio_cleanup(VextoQuickSettings *qs);
void vexto_quick_settings_audio_set_volume(VextoQuickSettings *qs, double volume);

/* Integração de Bateria (UPower) */
void vexto_quick_settings_power_init(VextoQuickSettings *qs);
void vexto_quick_settings_power_cleanup(VextoQuickSettings *qs);

/* Integração de Bluetooth (GDBus/BlueZ) */
void vexto_quick_settings_bluetooth_init(VextoQuickSettings *qs);
void vexto_quick_settings_bluetooth_cleanup(VextoQuickSettings *qs);
void vexto_quick_settings_bluetooth_toggle(VextoQuickSettings *qs);

#endif /* __VEXTO_QUICK_SETTINGS_H__ */
