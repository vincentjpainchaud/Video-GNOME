#pragma once

#include <glib-object.h>
#include <gtk/gtk.h>
#include <adwaita.h>
#include "library.h"
#include "video_player.h"
#include "metadata_editor.h"

G_BEGIN_DECLS

#define VIDEO_GNOME_TYPE_WINDOW (video_gnome_window_get_type())

G_DECLARE_FINAL_TYPE(VideoGNOMEWindow, video_gnome_window, VIDEO_GNOME, WINDOW, AdwApplicationWindow)

struct _VideoGNOMEWindow {
    AdwApplicationWindow parent_instance;
    
    // UI Components
    GtkWidget *main_box;
    GtkWidget *library_view;
    GtkWidget *video_box;
    GtkWidget *video_player_widget;
    GtkWidget *controls_box;
    GtkWidget *play_button;
    GtkWidget *progress_scale;
    GtkWidget *volume_button;
    GtkWidget *volume_scale;
    GtkWidget *fullscreen_button;
    GtkWidget *edit_button;
    
    // Core components
    VideoGNOMELibrary *library;
    VideoGNOMEVideoPlayer *player;
    VideoGNOMEMetadataEditor *metadata_editor;
    
    // State
    GtkWidget *current_video_row;
    gboolean is_playing;
};

VideoGNOMEWindow *video_gnome_window_new(AdwApplication *app);

G_END_DECLS
