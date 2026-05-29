#pragma once

#include <glib-object.h>
#include <gtk/gtk.h>
#include "video_item.h"

G_BEGIN_DECLS

#define VIDEO_GNOME_TYPE_LIBRARY (video_gnome_library_get_type())

G_DECLARE_FINAL_TYPE(VideoGNOMELibrary, video_gnome_library, VIDEO_GNOME, LIBRARY, GObject)

struct _VideoGNOMELibrary {
    GObject parent_instance;
    
    GListStore *items;
    GFileMonitor *videos_dir_monitor;
    gchar *videos_dir_path;
};

VideoGNOMELibrary *video_gnome_library_new(void);

void video_gnome_library_scan(VideoGNOMELibrary *self);
GListStore *video_gnome_library_get_items(VideoGNOMELibrary *self);

void video_gnome_library_add_item(VideoGNOMELibrary *self, VideoGNOMEVideoItem *item);
void video_gnome_library_remove_item(VideoGNOMELibrary *self, VideoGNOMEVideoItem *item);

VideoGNOMEVideoItem *video_gnome_library_get_item_by_path(VideoGNOMELibrary *self, const gchar *path);

G_END_DECLS
