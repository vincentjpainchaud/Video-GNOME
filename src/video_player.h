#pragma once

#include <glib-object.h>
#include <gtk/gtk.h>
#include <gst/gst.h>
#include "video_item.h"

G_BEGIN_DECLS

#define VIDEO_GNOME_TYPE_VIDEO_PLAYER (video_gnome_video_player_get_type())

G_DECLARE_FINAL_TYPE(VideoGNOMEVideoPlayer, video_gnome_video_player, VIDEO_GNOME, VIDEO_PLAYER, GObject)

struct _VideoGNOMEVideoPlayer {
    GObject parent_instance;
    
    GstElement *pipeline;
    GstElement *playbin;
    GstElement *video_sink;
    GstElement *audio_sink;
    
    GtkWidget *video_widget;
    GtkWidget *video_surface;
    
    VideoGNOMEVideoItem *current_item;
    
    gboolean is_playing;
    gboolean is_fullscreen;
    gdouble volume;
    gint64 position;
    gint64 duration;
};

VideoGNOMEVideoPlayer *video_gnome_video_player_new(void);

void video_gnome_video_player_set_video_widget(VideoGNOMEVideoPlayer *self, GtkWidget *video_widget);

void video_gnome_video_player_play(VideoGNOMEVideoPlayer *self, VideoGNOMEVideoItem *item);
void video_gnome_video_player_pause(VideoGNOMEVideoPlayer *self);
void video_gnome_video_player_stop(VideoGNOMEVideoPlayer *self);
void video_gnome_video_player_toggle_play_pause(VideoGNOMEVideoPlayer *self);

void video_gnome_video_player_seek(VideoGNOMEVideoPlayer *self, gint64 position);
void video_gnome_video_player_set_volume(VideoGNOMEVideoPlayer *self, gdouble volume);

void video_gnome_video_player_set_fullscreen(VideoGNOMEVideoPlayer *self, gboolean fullscreen);

G_END_DECLS
