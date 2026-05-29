#pragma once

#include <glib-object.h>
#include <gtk/gtk.h>
#include "video_item.h"

G_BEGIN_DECLS

#define VIDEO_GNOME_TYPE_METADATA_EDITOR (video_gnome_metadata_editor_get_type())

G_DECLARE_FINAL_TYPE(VideoGNOMEMetadataEditor, video_gnome_metadata_editor, VIDEO_GNOME, METADATA_EDITOR, GObject)

struct _VideoGNOMEMetadataEditor {
    GObject parent_instance;
    
    GtkWindow *window;
    GtkWidget *name_entry;
    GtkWidget *cover_image;
    GtkWidget *cover_button;
    
    VideoGNOMEVideoItem *item;
    
    gchar *temp_cover_path;
};

VideoGNOMEMetadataEditor *video_gnome_metadata_editor_new(GtkWindow *parent_window);

void video_gnome_metadata_editor_edit_item(VideoGNOMEMetadataEditor *self, VideoGNOMEVideoItem *item);

G_END_DECLS
