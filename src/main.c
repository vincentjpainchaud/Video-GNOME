#include <gtk/gtk.h>
#include <adwaita.h>
#include "window.h"

static void on_activate(GtkApplication *app, gpointer user_data);

int main(int argc, char **argv) {
    // Create application
    AdwApplication *app = adw_application_new("org.gnome.VideoGNOME", G_APPLICATION_DEFAULT_FLAGS);
    
    // Set application info
    g_set_application_name(_("Video GNOME"));
    g_set_prgname("org.gnome.VideoGNOME");
    
    // Connect signals
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    
    // Run application
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    
    // Cleanup
    g_object_unref(app);
    
    return status;
}

static void on_activate(GtkApplication *app, gpointer user_data) {
    // Create main window
    VideoGNOMEWindow *window = video_gnome_window_new(ADW_APPLICATION(app));
    
    // Present window
    gtk_window_present(GTK_WINDOW(window));
}
