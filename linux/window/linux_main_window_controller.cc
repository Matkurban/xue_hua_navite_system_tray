#include "linux_main_window_controller.h"

GtkWindow *LinuxMainWindowController::GetMainGtkWindow(
    FlPluginRegistrar *registrar) {
  if (registrar != nullptr) {
    FlView *view = fl_plugin_registrar_get_view(registrar);
    if (view != nullptr) {
      GtkWidget *toplevel = gtk_widget_get_toplevel(GTK_WIDGET(view));
      if (GTK_IS_WINDOW(toplevel)) {
        return GTK_WINDOW(toplevel);
      }
    }
  }
  return nullptr;
}

void LinuxMainWindowController::ShowMainWindow(FlPluginRegistrar *registrar,
                                               bool focus) {
  GtkWindow *window = GetMainGtkWindow(registrar);
  if (window != nullptr) {
    gtk_widget_show(GTK_WIDGET(window));
    if (focus) {
      gtk_window_present(window);
    }
  }
}

void LinuxMainWindowController::HideMainWindow(FlPluginRegistrar *registrar) {
  GtkWindow *window = GetMainGtkWindow(registrar);
  if (window != nullptr) {
    gtk_widget_hide(GTK_WIDGET(window));
  }
}

gboolean LinuxMainWindowController::IsMainWindowVisible(
    FlPluginRegistrar *registrar) {
  GtkWindow *window = GetMainGtkWindow(registrar);
  return (window != nullptr) ? gtk_widget_get_visible(GTK_WIDGET(window))
                             : FALSE;
}
