#include "library.h"
#include <glib/gi18n.h>
#include <gio/gio.h>
#include <string.h>

struct _VideoGNOMELibraryClass {
    GObjectClass parent_class;
};

G_DEFINE_TYPE(VideoGNOMELibrary, video_gnome_library, G_TYPE_OBJECT)

static void on_videos_dir_changed(GFileMonitor *monitor, GFile *file, GFile *other_file, GFileMonitorEvent event_type, gpointer user_data);

static void video_gnome_library_finalize(GObject *object) {
    VideoGNOMELibrary *self = VIDEO_GNOME_LIBRARY(object);
    
    g_clear_object(&self->items);
    
    if (self->videos_dir_monitor) {
        g_file_monitor_cancel(self->videos_dir_monitor);
        g_object_unref(self->videos_dir_monitor);
    }
    
    g_free(self->videos_dir_path);
    
    G_OBJECT_CLASS(video_gnome_library_parent_class)->finalize(object);
}

static void video_gnome_library_class_init(VideoGNOMELibraryClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = video_gnome_library_finalize;
}

static void video_gnome_library_init(VideoGNOMELibrary *self) {
    self->items = g_list_store_new(VIDEO_GNOME_TYPE_VIDEO_ITEM);
    
    // Set videos directory path
    const gchar *home = g_get_home_dir();
    self->videos_dir_path = g_build_filename(home, "Videos", NULL);
    
    // Monitor videos directory
    GFile *videos_dir = g_file_new_for_path(self->videos_dir_path);
    self->videos_dir_monitor = g_file_monitor_directory(videos_dir, G_FILE_MONITOR_WATCH_MOVES, NULL, NULL);
    g_signal_connect(self->videos_dir_monitor, "changed", G_CALLBACK(on_videos_dir_changed), self);
    g_object_unref(videos_dir);
}

VideoGNOMELibrary *video_gnome_library_new(void) {
    return g_object_new(VIDEO_GNOME_TYPE_LIBRARY, NULL);
}

static gboolean is_video_file(const gchar *filename) {
    const gchar *video_extensions[] = {
        ".mp4", ".mkv", ".avi", ".mov", ".wmv", ".flv", ".webm", ".m4v",
        ".mpg", ".mpeg", ".3gp", ".3g2", ".ogv", ".ts", ".m2ts", ".vob"
    };
    
    for (guint i = 0; i < G_N_ELEMENTS(video_extensions); i++) {
        if (g_str_has_suffix(filename, video_extensions[i])) {
            return TRUE;
        }
    }
    return FALSE;
}

static void scan_directory_recursive(VideoGNOMELibrary *self, GFile *directory) {
    GFileEnumerator *enumerator = g_file_enumerate_children(directory, 
        G_FILE_ATTRIBUTE_STANDARD_NAME "," G_FILE_ATTRIBUTE_STANDARD_TYPE,
        G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS, NULL, NULL);
    
    if (!enumerator) return;
    
    GFileInfo *info;
    while ((info = g_file_enumerator_next_file(enumerator, NULL, NULL)) != NULL) {
        const gchar *name = g_file_info_get_name(info);
        GFileType type = g_file_info_get_file_type(info);
        
        if (type == G_FILE_TYPE_DIRECTORY) {
            GFile *subdir = g_file_get_child(directory, name);
            scan_directory_recursive(self, subdir);
            g_object_unref(subdir);
        } else if (type == G_FILE_TYPE_REGULAR && is_video_file(name)) {
            GFile *file = g_file_get_child(directory, name);
            gchar *path = g_file_get_path(file);
            
            // Check if item already exists
            VideoGNOMEVideoItem *existing = video_gnome_library_get_item_by_path(self, path);
            if (!existing) {
                VideoGNOMEVideoItem *item = video_gnome_video_item_new(path);
                video_gnome_library_add_item(self, item);
                g_object_unref(item);
            }
            
            g_free(path);
            g_object_unref(file);
        }
        
        g_object_unref(info);
    }
    
    g_object_unref(enumerator);
}

void video_gnome_library_scan(VideoGNOMELibrary *self) {
    GFile *videos_dir = g_file_new_for_path(self->videos_dir_path);
    scan_directory_recursive(self, videos_dir);
    g_object_unref(videos_dir);
}

GListStore *video_gnome_library_get_items(VideoGNOMELibrary *self) {
    return self->items;
}

void video_gnome_library_add_item(VideoGNOMELibrary *self, VideoGNOMEVideoItem *item) {
    g_list_store_append(self->items, item);
}

void video_gnome_library_remove_item(VideoGNOMELibrary *self, VideoGNOMEVideoItem *item) {
    guint position;
    if (g_list_store_find(self->items, item, &position)) {
        g_list_store_remove(self->items, position);
    }
}

VideoGNOMEVideoItem *video_gnome_library_get_item_by_path(VideoGNOMELibrary *self, const gchar *path) {
    GListModel *model = G_LIST_MODEL(self->items);
    guint n_items = g_list_model_get_n_items(model);
    
    for (guint i = 0; i < n_items; i++) {
        gpointer item_ptr = g_list_model_get_item(model, i);
        VideoGNOMEVideoItem *item = VIDEO_GNOME_VIDEO_ITEM(item_ptr);
        
        if (g_strcmp0(video_gnome_video_item_get_file_path(item), path) == 0) {
            return item;
        }
        
        g_object_unref(item_ptr);
    }
    
    return NULL;
}

static void on_videos_dir_changed(GFileMonitor *monitor, GFile *file, GFile *other_file, GFileMonitorEvent event_type, gpointer user_data) {
    VideoGNOMELibrary *self = VIDEO_GNOME_LIBRARY(user_data);
    
    switch (event_type) {
        case G_FILE_MONITOR_EVENT_CREATED:
        case G_FILE_MONITOR_EVENT_MOVED_IN: {
            gchar *path = g_file_get_path(file);
            if (is_video_file(path)) {
                VideoGNOMEVideoItem *existing = video_gnome_library_get_item_by_path(self, path);
                if (!existing) {
                    VideoGNOMEVideoItem *item = video_gnome_video_item_new(path);
                    video_gnome_library_add_item(self, item);
                    g_object_unref(item);
                }
            }
            g_free(path);
            break;
        }
        case G_FILE_MONITOR_EVENT_DELETED:
        case G_FILE_MONITOR_EVENT_MOVED_OUT: {
            gchar *path = g_file_get_path(file);
            VideoGNOMEVideoItem *item = video_gnome_library_get_item_by_path(self, path);
            if (item) {
                video_gnome_library_remove_item(self, item);
            }
            g_free(path);
            break;
        }
        default:
            break;
    }
    
    // Rescan to be safe
    video_gnome_library_scan(self);
}
