#include "../vexto-quick-settings.h"
#include <time.h>

static void qs_construct(XfcePanelPlugin *plugin);
XFCE_PANEL_PLUGIN_REGISTER(qs_construct);

static gboolean update_time(gpointer data) {
  VextoQuickSettings *qs = (VextoQuickSettings *)data;
  if (!qs || !qs->panel_label) return FALSE;
  
  time_t rawtime;
  struct tm *timeinfo;
  char buffer[10];
  time(&rawtime);
  timeinfo = localtime(&rawtime);
  strftime(buffer, sizeof(buffer), "%H:%M", timeinfo);
  gtk_label_set_text(GTK_LABEL(qs->panel_label), buffer);
  return TRUE;
}

static gboolean qs_button_press(GtkWidget *widget, GdkEventButton *event, VextoQuickSettings *qs) {
  if (event->button == 1) {
    if (qs->window && gtk_widget_get_visible(qs->window)) {
      vexto_quick_settings_window_hide(qs);
    } else {
      vexto_quick_settings_window_show(qs);
    }
    return TRUE;
  }
  return FALSE;
}

static void qs_free(XfcePanelPlugin *plugin, VextoQuickSettings *qs) {
  if (qs->time_update_id > 0) g_source_remove(qs->time_update_id);
  
  vexto_quick_settings_network_cleanup(qs);
  vexto_quick_settings_audio_cleanup(qs);
  vexto_quick_settings_power_cleanup(qs);
  vexto_quick_settings_bluetooth_cleanup(qs);

  if (qs->window) gtk_widget_destroy(qs->window);
  g_slice_free(VextoQuickSettings, qs);
}

static void qs_construct(XfcePanelPlugin *plugin) {
  g_message("VextoQS: Iniciando construção...");
  VextoQuickSettings *qs = g_slice_new0(VextoQuickSettings);
  qs->plugin = plugin;

  g_message("VextoQS: Inicializando Estilos...");
  vexto_quick_settings_style_init();
  
  g_message("VextoQS: Inicializando Janela...");
  vexto_quick_settings_window_init(qs);

  g_message("VextoQS: Conectando System Services...");
  vexto_quick_settings_network_init(qs);
  vexto_quick_settings_audio_init(qs);
  vexto_quick_settings_power_init(qs);
  vexto_quick_settings_bluetooth_init(qs);

  g_message("VextoQS: Criando Botão do Painel...");
  qs->panel_button = xfce_panel_create_button();
  gtk_widget_set_name(qs->panel_button, "vexto-quick-settings-button");
  gtk_button_set_relief(GTK_BUTTON(qs->panel_button), GTK_RELIEF_NONE);

  qs->panel_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_container_add(GTK_CONTAINER(qs->panel_button), qs->panel_box);

  /* Audio Icon */
  qs->panel_audio_icon = gtk_image_new_from_icon_name("audio-volume-high-symbolic", GTK_ICON_SIZE_MENU);
  gtk_box_pack_start(GTK_BOX(qs->panel_box), qs->panel_audio_icon, FALSE, FALSE, 0);

  /* Network Icon */
  qs->panel_network_icon = gtk_image_new_from_icon_name("network-wireless-symbolic", GTK_ICON_SIZE_MENU);
  gtk_box_pack_start(GTK_BOX(qs->panel_box), qs->panel_network_icon, FALSE, FALSE, 0);

  /* Battery Icon */
  qs->panel_battery_icon = gtk_image_new_from_icon_name("battery-full-symbolic", GTK_ICON_SIZE_MENU);
  gtk_box_pack_start(GTK_BOX(qs->panel_box), qs->panel_battery_icon, FALSE, FALSE, 0);

  /* Time Label */
  qs->panel_label = gtk_label_new("--:--");
  gtk_widget_set_margin_start(qs->panel_label, 8);
  gtk_widget_set_margin_end(qs->panel_label, 6);
  gtk_box_pack_start(GTK_BOX(qs->panel_box), qs->panel_label, FALSE, FALSE, 0);

  gtk_container_add(GTK_CONTAINER(plugin), qs->panel_button);
  xfce_panel_plugin_add_action_widget(plugin, qs->panel_button);

  g_signal_connect(G_OBJECT(qs->panel_button), "button-press-event", G_CALLBACK(qs_button_press), qs);
  g_signal_connect(G_OBJECT(plugin), "free-data", G_CALLBACK(qs_free), qs);

  update_time(qs);
  qs->time_update_id = g_timeout_add_seconds(10, update_time, qs);

  gtk_widget_show_all(qs->panel_button);
}
