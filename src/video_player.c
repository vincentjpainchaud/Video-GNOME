#include "video_player.h"
#include <glib/gi18n.h>
#include <gst/video/videooverlay.h>
#include <gtk/gtk.h>

struct _VideoGNOMEVideoPlayerClass {
    GObjectClass parent_class;
};

G_DEFINE_TYPE(VideoGNOMEVideoPlayer, video_gnome_video_player, G_TYPE_OBJECT)

static gboolean on_bus_message(GstBus *bus, GstMessage *message, gpointer user_data);
static void on_video_widget_realize(GtkWidget *widget, gpointer user_data);

static void video_gnome_video_player_finalize(GObject *object) {
    VideoGNOMEVideoPlayer *self = VIDEO_GNOME_VIDEO_PLAYER(object);
    
    video_gnome_video_player_stop(self);
    
    if (self->pipeline) {
        gst_object_unref(self->pipeline);
        self->pipeline = NULL;
    }
    
    if (self->playbin) {
        gst_object_unref(self->playbin);
        self->playbin = NULL;
    }
    
    g_clear_object(&self->current_item);
    
    G_OBJECT_CLASS(video_gnome_video_player_parent_class)->finalize(object);
}

static void video_gnome_video_player_class_init(VideoGNOMEVideoPlayerClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = video_gnome_video_player_finalize;
}

static void video_gnome_video_player_init(VideoGNOMEVideoPlayer *self) {
    self->is_playing = FALSE;
    self->is_fullscreen = FALSE;
    self->volume = 1.0;
    self->position = 0;
    self->duration = 0;
    
    // Initialize GStreamer
    gst_init(NULL, NULL);
    
    // Create pipeline
    self->playbin = gst_element_factory_make("playbin", "playbin");
    self->pipeline = gst_pipeline_new("video-player-pipeline");
    
    if (!self->playbin || !self->pipeline) {
        g_warning("Failed to create GStreamer elements");
        return;
    }
    
    // Add playbin to pipeline
    gst_bin_add(GST_BIN(self->pipeline), self->playbin);
    
    // Create bus and connect message handler
    GstBus *bus = gst_pipeline_get_bus(GST_PIPELINE(self->pipeline));
    gst_bus_add_watch(bus, on_bus_message, self);
    gst_object_unref(bus);
    
    // Set volume
    g_object_set(self->playbin, "volume", self->volume, NULL);
}

VideoGNOMEVideoPlayer *video_gnome_video_player_new(void) {
    return g_object_new(VIDEO_GNOME_TYPE_VIDEO_PLAYER, NULL);
}

void video_gnome_video_player_set_video_widget(VideoGNOMEVideoPlayer *self, GtkWidget *video_widget) {
    if (self->video_widget == video_widget) return;
    
    if (self->video_widget) {
        g_signal_handlers_disconnect_by_func(self->video_widget, on_video_widget_realize, self);
    }
    
    self->video_widget = video_widget;
    
    if (self->video_widget) {
        g_signal_connect(self->video_widget, "realize", G_CALLBACK(on_video_widget_realize), self);
        
        // If already realized, set up the video sink
        if (gtk_widget_get_realized(self->video_widget)) {
            on_video_widget_realize(self->video_widget, self);
        }
    }
}

static void on_video_widget_realize(GtkWidget *widget, gpointer user_data) {
    VideoGNOMEVideoPlayer *self = VIDEO_GNOME_VIDEO_PLAYER(user_data);
    
    // Create video sink for GTK
    self->video_sink = gst_element_factory_make("gtk4paintablesink", "video-sink");
    if (!self->video_sink) {
        g_warning("Failed to create gtk4paintablesink, falling back to autovideosink");
        self->video_sink = gst_element_factory_make("autovideosink", "video-sink");
    }
    
    // Set the paintable for the video sink
    if (g_strcmp0(G_OBJECT_TYPE_NAME(self->video_sink), "GstGtk4PaintableSink") == 0) {
        g_object_set(self->video_sink, "paintable", self->video_widget, NULL);
    }
    
    // Set video sink for playbin
    g_object_set(self->playbin, "video-sink", self->video_sink, NULL);
}

static gboolean on_bus_message(GstBus *bus, GstMessage *message, gpointer user_data) {
    VideoGNOMEVideoPlayer *self = VIDEO_GNOME_VIDEO_PLAYER(user_data);
    
    switch (GST_MESSAGE_TYPE(message)) {
        case GST_MESSAGE_ERROR: {
            GError *err = NULL;
            gchar *debug_info = NULL;
            
            gst_message_parse_error(message, &err, &debug_info);
            g_warning("GStreamer error: %s", err->message);
            g_error_free(err);
            g_free(debug_info);
            
            video_gnome_video_player_stop(self);
            break;
        }
        case GST_MESSAGE_EOS:
            video_gnome_video_player_stop(self);
            break;
        case GST_MESSAGE_DURATION_CHANGED: {
            GstFormat format = GST_FORMAT_TIME;
            if (gst_element_query_duration(self->playbin, &format, &self->duration)) {
                g_debug("Duration changed: %" G_GINT64_FORMAT " ns", self->duration);
            }
            break;
        }
        case GST_MESSAGE_STATE_CHANGED: {
            GstState old_state, new_state, pending_state;
            gst_message_parse_state_changed(message, &old_state, &new_state, &pending_state);
            
            if (GST_MESSAGE_SRC(message) == GST_OBJECT(self->playbin)) {
                self->is_playing = (new_state == GST_STATE_PLAYING);
            }
            break;
        }
        default:
            break;
    }
    
    return TRUE;
}

void video_gnome_video_player_play(VideoGNOMEVideoPlayer *self, VideoGNOMEVideoItem *item) {
    if (!self->playbin || !self->pipeline) return;
    
    // Stop current playback
    video_gnome_video_player_stop(self);
    
    // Set new item
    if (self->current_item) {
        g_object_unref(self->current_item);
    }
    self->current_item = item ? g_object_ref(item) : NULL;
    
    if (!self->current_item) return;
    
    // Set URI
    gchar *uri = g_filename_to_uri(video_gnome_video_item_get_file_path(self->current_item), NULL, NULL);
    g_object_set(self->playbin, "uri", uri, NULL);
    g_free(uri);
    
    // Start playback
    GstStateChangeReturn ret = gst_element_set_state(self->pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        g_warning("Failed to start playback");
    } else {
        self->is_playing = TRUE;
    }
}

void video_gnome_video_player_pause(VideoGNOMEVideoPlayer *self) {
    if (!self->pipeline) return;
    
    GstStateChangeReturn ret = gst_element_set_state(self->pipeline, GST_STATE_PAUSED);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        g_warning("Failed to pause playback");
    } else {
        self->is_playing = FALSE;
    }
}

void video_gnome_video_player_stop(VideoGNOMEVideoPlayer *self) {
    if (!self->pipeline) return;
    
    GstStateChangeReturn ret = gst_element_set_state(self->pipeline, GST_STATE_NULL);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        g_warning("Failed to stop playback");
    } else {
        self->is_playing = FALSE;
        self->position = 0;
    }
}

void video_gnome_video_player_toggle_play_pause(VideoGNOMEVideoPlayer *self) {
    if (self->is_playing) {
        video_gnome_video_player_pause(self);
    } else {
        if (self->current_item) {
            video_gnome_video_player_play(self, self->current_item);
        }
    }
}

void video_gnome_video_player_seek(VideoGNOMEVideoPlayer *self, gint64 position) {
    if (!self->playbin || !self->is_playing) return;
    
    gst_element_seek_simple(self->playbin, GST_FORMAT_TIME, 
                           GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
                           position);
    self->position = position;
}

void video_gnome_video_player_set_volume(VideoGNOMEVideoPlayer *self, gdouble volume) {
    if (!self->playbin) return;
    
    self->volume = CLAMP(volume, 0.0, 1.0);
    g_object_set(self->playbin, "volume", self->volume, NULL);
}

void video_gnome_video_player_set_fullscreen(VideoGNOMEVideoPlayer *self, gboolean fullscreen) {
    self->is_fullscreen = fullscreen;
    
    if (self->video_widget) {
        if (fullscreen) {
            gtk_window_present(GTK_WINDOW(gtk_widget_get_root(self->video_widget)));
            gtk_window_fullscreen(GTK_WINDOW(gtk_widget_get_root(self->video_widget)));
        } else {
            gtk_window_unfullscreen(GTK_WINDOW(gtk_widget_get_root(self->video_widget)));
        }
    }
}
