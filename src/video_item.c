#include "video_item.h"
#include <glib/gi18n.h>
#include <gio/gio.h>

struct _VideoGNOMEVideoItemClass {
    GObjectClass parent_class;
};

G_DEFINE_TYPE(VideoGNOMEVideoItem, video_gnome_video_item, G_TYPE_OBJECT)

static void video_gnome_video_item_finalize(GObject *object) {
    VideoGNOMEVideoItem *self = VIDEO_GNOME_VIDEO_ITEM(object);
    
    g_free(self->file_path);
    g_free(self->display_name);
    g_free(self->cover_path);
    
    if (self->monitor) {
        g_file_monitor_cancel(self->monitor);
        g_object_unref(self->monitor);
    }
    
    G_OBJECT_CLASS(video_gnome_video_item_parent_class)->finalize(object);
}

static void video_gnome_video_item_class_init(VideoGNOMEVideoItemClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = video_gnome_video_item_finalize;
}

static void video_gnome_video_item_init(VideoGNOMEVideoItem *self) {
    self->is_favorite = FALSE;
    self->duration = 0;
    self->last_played = 0;
}

VideoGNOMEVideoItem *video_gnome_video_item_new(const gchar *file_path) {
    VideoGNOMEVideoItem *self = g_object_new(VIDEO_GNOME_TYPE_VIDEO_ITEM, NULL);
    
    self->file_path = g_strdup(file_path);
    
    // Extract display name from filename
    GFile *file = g_file_new_for_path(file_path);
    GFileInfo *info = g_file_query_info(file, G_FILE_ATTRIBUTE_STANDARD_DISPLAY_NAME, G_FILE_QUERY_INFO_NONE, NULL, NULL);
    if (info) {
        self->display_name = g_strdup(g_file_info_get_display_name(info));
        g_object_unref(info);
    } else {
        self->display_name = g_path_get_basename(file_path);
    }
    g_object_unref(file);
    
    // Remove extension from display name
    gchar *dot = strrchr(self->display_name, '.');
    if (dot && g_strcmp0(dot, ".") != 0) {
        gchar *new_name = g_strndup(self->display_name, dot - self->display_name);
        g_free(self->display_name);
        self->display_name = new_name;
    }
    
    // Set default cover path
    self->cover_path = NULL;
    
    // Monitor file changes
    self->monitor = g_file_monitor_file(g_file_new_for_path(file_path), G_FILE_MONITOR_NONE, NULL, NULL);
    
    return self;
}

const gchar *video_gnome_video_item_get_file_path(VideoGNOMEVideoItem *self) {
    return self->file_path;
}

const gchar *video_gnome_video_item_get_display_name(VideoGNOMEVideoItem *self) {
    return self->display_name;
}

const gchar *video_gnome_video_item_get_cover_path(VideoGNOMEVideoItem *self) {
    return self->cover_path;
}

gint64 video_gnome_video_item_get_duration(VideoGNOMEVideoItem *self) {
    return self->duration;
}

void video_gnome_video_item_set_display_name(VideoGNOMEVideoItem *self, const gchar *display_name) {
    g_free(self->display_name);
    self->display_name = g_strdup(display_name);
}

void video_gnome_video_item_set_cover_path(VideoGNOMEVideoItem *self, const gchar *cover_path) {
    g_free(self->cover_path);
    self->cover_path = cover_path ? g_strdup(cover_path) : NULL;
}
