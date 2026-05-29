#pragma once

#include <glib-object.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define VIDEO_GNOME_TYPE_VIDEO_ITEM (video_gnome_video_item_get_type())

G_DECLARE_FINAL_TYPE(VideoGNOMEVideoItem, video_gnome_video_item, VIDEO_GNOME, VIDEO_ITEM, GObject)

struct _VideoGNOMEVideoItem {
    GObject parent_instance;
    
    gchar *file_path;
    gchar *display_name;
    gchar *cover_path;
    gint64 duration;
    gint64 last_played;
    gboolean is_favorite;
    
    GFileMonitor *monitor;
};

VideoGNOMEVideoItem *video_gnome_video_item_new(const gchar *file_path);

const gchar *video_gnome_video_item_get_file_path(VideoGNOMEVideoItem *self);
const gchar *video_gnome_video_item_get_display_name(VideoGNOMEVideoItem *self);
const gchar *video_gnome_video_item_get_cover_path(VideoGNOMEVideoItem *self);
gint64 video_gnome_video_item_get_duration(VideoGNOMEVideoItem *self);

void video_gnome_video_item_set_display_name(VideoGNOMEVideoItem *self, const gchar *display_name);
void video_gnome_video_item_set_cover_path(VideoGNOMEVideoItem *self, const gchar *cover_path);

G_END_DECLS
