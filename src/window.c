#include "window.h"
#include <glib/gi18n.h>
#include <adwaita.h>

struct _VideoGNOMEWindowClass {
    AdwApplicationWindowClass parent_class;
};

G_DEFINE_TYPE(VideoGNOMEWindow, video_gnome_window, ADW_TYPE_APPLICATION_WINDOW)

static void on_library_item_activated(GtkListBox *box, GtkListBoxRow *row, gpointer user_data);
static void on_play_button_clicked(GtkButton *button, gpointer user_data);
static void on_edit_button_clicked(GtkButton *button, gpointer user_data);
static void on_volume_changed(GtkRange *range, gpointer user_data);
static void on_progress_changed(GtkRange *range, gpointer user_data);
static void on_fullscreen_button_clicked(GtkButton *button, gpointer user_data);
static void on_video_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer user_data);
static void on_player_state_changed(VideoGNOMEVideoPlayer *player, gboolean is_playing, gpointer user_data);

static void video_gnome_window_finalize(GObject *object) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(object);
    
    g_clear_object(&self->library);
    g_clear_object(&self->player);
    g_clear_object(&self->metadata_editor);
    
    G_OBJECT_CLASS(video_gnome_window_parent_class)->finalize(object);
}

static void video_gnome_window_class_init(VideoGNOMEWindowClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = video_gnome_window_finalize;
}

static void create_video_row(VideoGNOMEWindow *self, VideoGNOMEVideoItem *item, GtkListBox *list_box) {
    GtkWidget *row = gtk_list_box_row_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_all(box, 6);
    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
    
    // Cover image
    GtkWidget *cover = gtk_image_new();
    const gchar *cover_path = video_gnome_video_item_get_cover_path(item);
    if (cover_path && g_file_test(cover_path, G_FILE_TEST_EXISTS)) {
        gtk_image_set_from_file(GTK_IMAGE(cover), cover_path);
    } else {
        gtk_image_set_icon_name(GTK_IMAGE(cover), "video-x-generic-symbolic");
    }
    gtk_image_set_pixel_size(GTK_IMAGE(cover), 64);
    gtk_box_append(GTK_BOX(box), cover);
    
    // Info box
    GtkWidget *info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    
    // Title
    GtkWidget *title = gtk_label_new(video_gnome_video_item_get_display_name(item));
    gtk_label_set_xalign(GTK_LABEL(title), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(title), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(title, "title-4");
    gtk_box_append(GTK_BOX(info_box), title);
    
    // File path
    GtkWidget *path = gtk_label_new(video_gnome_video_item_get_file_path(item));
    gtk_label_set_xalign(GTK_LABEL(path), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(path), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(path, "dim-label");
    gtk_box_append(GTK_BOX(info_box), path);
    
    gtk_box_append(GTK_BOX(box), info_box);
    gtk_widget_set_hexpand(info_box, TRUE);
    
    // Store item as data
    g_object_set_data(G_OBJECT(row), "video-item", item);
    
    gtk_list_box_append(list_box, row);
}

static void update_library_view(VideoGNOMEWindow *self) {
    // Clear existing items
    GtkWidget *child = gtk_widget_get_first_child(self->library_view);
    while (child) {
        GtkWidget *next = gtk_widget_get_next_sibling(child);
        gtk_list_box_remove(GTK_LIST_BOX(self->library_view), GTK_LIST_BOX_ROW(child));
        child = next;
    }
    
    // Add all items
    GListModel *model = G_LIST_MODEL(self->library->items);
    guint n_items = g_list_model_get_n_items(model);
    
    for (guint i = 0; i < n_items; i++) {
        gpointer item_ptr = g_list_model_get_item(model, i);
        VideoGNOMEVideoItem *item = VIDEO_GNOME_VIDEO_ITEM(item_ptr);
        create_video_row(self, item, GTK_LIST_BOX(self->library_view));
        g_object_unref(item_ptr);
    }
}

static void video_gnome_window_init(VideoGNOMEWindow *self) {
    gtk_window_set_title(GTK_WINDOW(self), _("Video GNOME"));
    gtk_window_set_default_size(GTK_WINDOW(self), 800, 600);
    
    // Create main box
    self->main_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(self), self->main_box);
    
    // Create split view
    GtkWidget *split = adw_split_view_new();
    gtk_box_append(GTK_BOX(self->main_box), split);
    gtk_widget_set_hexpand(split, TRUE);
    
    // Left panel - Library
    GtkWidget *library_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    adw_split_view_set_sidebar(ADW_SPLIT_VIEW(split), library_panel);
    
    // Library header
    GtkWidget *library_header = gtk_label_new(_("My Videos"));
    gtk_widget_add_css_class(library_header, "title-2");
    GtkWidget *header_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_margin_all(header_box, 12);
    gtk_box_append(GTK_BOX(header_box), library_header);
    gtk_box_append(GTK_BOX(library_panel), header_box);
    
    // Library view
    GtkWidget *scrolled = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scrolled, TRUE);
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_box_append(GTK_BOX(library_panel), scrolled);
    
    self->library_view = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(self->library_view), GTK_SELECTION_SINGLE);
    gtk_list_box_set_activate_on_single_click(GTK_LIST_BOX(self->library_view), TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), self->library_view);
    
    // Right panel - Video player
    GtkWidget *video_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    adw_split_view_set_content(ADW_SPLIT_VIEW(split), video_panel);
    
    // Video box
    self->video_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(self->video_box, TRUE);
    gtk_widget_set_vexpand(self->video_box, TRUE);
    gtk_box_append(GTK_BOX(video_panel), self->video_box);
    
    // Video player widget
    self->video_player_widget = gtk_picture_new();
    gtk_picture_set_keep_aspect_ratio(GTK_PICTURE(self->video_player_widget), TRUE);
    gtk_widget_set_hexpand(self->video_player_widget, TRUE);
    gtk_widget_set_vexpand(self->video_player_widget, TRUE);
    gtk_box_append(GTK_BOX(self->video_box), self->video_player_widget);
    
    // Controls
    self->controls_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_add_css_class(self->controls_box, "controls");
    gtk_widget_set_margin_all(self->controls_box, 12);
    gtk_box_append(GTK_BOX(video_panel), self->controls_box);
    
    // Play button
    self->play_button = gtk_button_new_from_icon_name("media-playback-start-symbolic");
    gtk_widget_add_css_class(self->play_button, "circular");
    g_signal_connect(self->play_button, "clicked", G_CALLBACK(on_play_button_clicked), self);
    gtk_box_append(GTK_BOX(self->controls_box), self->play_button);
    
    // Progress scale
    self->progress_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
    gtk_widget_set_hexpand(self->progress_scale, TRUE);
    g_signal_connect(self->progress_scale, "value-changed", G_CALLBACK(on_progress_changed), self);
    gtk_box_append(GTK_BOX(self->controls_box), self->progress_scale);
    
    // Volume button
    self->volume_button = gtk_button_new_from_icon_name("audio-volume-high-symbolic");
    gtk_widget_add_css_class(self->volume_button, "circular");
    gtk_box_append(GTK_BOX(self->controls_box), self->volume_button);
    
    // Volume scale
    self->volume_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
    gtk_range_set_value(GTK_RANGE(self->volume_scale), 100);
    g_signal_connect(self->volume_scale, "value-changed", G_CALLBACK(on_volume_changed), self);
    gtk_box_append(GTK_BOX(self->controls_box), self->volume_scale);
    
    // Fullscreen button
    self->fullscreen_button = gtk_button_new_from_icon_name("view-fullscreen-symbolic");
    gtk_widget_add_css_class(self->fullscreen_button, "circular");
    g_signal_connect(self->fullscreen_button, "clicked", G_CALLBACK(on_fullscreen_button_clicked), self);
    gtk_box_append(GTK_BOX(self->controls_box), self->fullscreen_button);
    
    // Edit button
    self->edit_button = gtk_button_new_from_icon_name("document-edit-symbolic");
    gtk_widget_add_css_class(self->edit_button, "circular");
    g_signal_connect(self->edit_button, "clicked", G_CALLBACK(on_edit_button_clicked), self);
    gtk_box_append(GTK_BOX(self->controls_box), self->edit_button);
    
    // Initialize components
    self->library = video_gnome_library_new();
    self->player = video_gnome_video_player_new();
    self->metadata_editor = video_gnome_metadata_editor_new(GTK_WINDOW(self));
    
    // Set video widget for player
    video_gnome_video_player_set_video_widget(self->player, self->video_player_widget);
    
    // Connect signals
    g_signal_connect(self->library_view, "row-activated", G_CALLBACK(on_library_item_activated), self);
    g_signal_connect(self->library_view, "row-selected", G_CALLBACK(on_video_row_selected), self);
    
    // Scan library
    video_gnome_library_scan(self->library);
    update_library_view(self);
    
    // Set initial state
    self->is_playing = FALSE;
    self->current_video_row = NULL;
}

VideoGNOMEWindow *video_gnome_window_new(AdwApplication *app) {
    return g_object_new(VIDEO_GNOME_TYPE_WINDOW, "application", app, NULL);
}

static void on_library_item_activated(GtkListBox *box, GtkListBoxRow *row, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    
    VideoGNOMEVideoItem *item = VIDEO_GNOME_VIDEO_ITEM(g_object_get_data(G_OBJECT(row), "video-item"));
    if (item) {
        video_gnome_video_player_play(self->player, item);
        self->is_playing = TRUE;
        gtk_button_set_icon_name(GTK_BUTTON(self->play_button), "media-playback-pause-symbolic");
        
        // Update current row
        if (self->current_video_row) {
            gtk_list_box_row_set_selected(GTK_LIST_BOX_ROW(self->current_video_row), FALSE);
        }
        self->current_video_row = GTK_WIDGET(row);
        gtk_list_box_row_set_selected(GTK_LIST_BOX_ROW(self->current_video_row), TRUE);
    }
}

static void on_play_button_clicked(GtkButton *button, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    
    if (self->is_playing) {
        video_gnome_video_player_pause(self->player);
        self->is_playing = FALSE;
        gtk_button_set_icon_name(GTK_BUTTON(self->play_button), "media-playback-start-symbolic");
    } else {
        if (self->current_video_row) {
            VideoGNOMEVideoItem *item = VIDEO_GNOME_VIDEO_ITEM(g_object_get_data(G_OBJECT(self->current_video_row), "video-item"));
            if (item) {
                video_gnome_video_player_play(self->player, item);
                self->is_playing = TRUE;
                gtk_button_set_icon_name(GTK_BUTTON(self->play_button), "media-playback-pause-symbolic");
            }
        }
    }
}

static void on_edit_button_clicked(GtkButton *button, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    
    if (self->current_video_row) {
        VideoGNOMEVideoItem *item = VIDEO_GNOME_VIDEO_ITEM(g_object_get_data(G_OBJECT(self->current_video_row), "video-item"));
        if (item) {
            video_gnome_metadata_editor_edit_item(self->metadata_editor, item);
            
            // Refresh library view after editing
            update_library_view(self);
        }
    }
}

static void on_volume_changed(GtkRange *range, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    gdouble volume = gtk_range_get_value(range) / 100.0;
    video_gnome_video_player_set_volume(self->player, volume);
}

static void on_progress_changed(GtkRange *range, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    gdouble position = gtk_range_get_value(range);
    // Convert percentage to nanoseconds based on duration
    // This is a simplified version - in a real app, you'd use the actual duration
    gint64 duration_ns = 1000000000; // 1 second default
    gint64 seek_position = (gint64)(position / 100.0 * duration_ns);
    video_gnome_video_player_seek(self->player, seek_position);
}

static void on_fullscreen_button_clicked(GtkButton *button, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    
    GtkWindow *window = GTK_WINDOW(gtk_widget_get_root(self->video_box));
    if (gtk_window_is_fullscreen(window)) {
        gtk_window_unfullscreen(window);
        gtk_button_set_icon_name(GTK_BUTTON(self->fullscreen_button), "view-fullscreen-symbolic");
    } else {
        gtk_window_fullscreen(window);
        gtk_button_set_icon_name(GTK_BUTTON(self->fullscreen_button), "view-restore-symbolic");
    }
}

static void on_video_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer user_data) {
    VideoGNOMEWindow *self = VIDEO_GNOME_WINDOW(user_data);
    
    if (row) {
        self->current_video_row = GTK_WIDGET(row);
        
        // Stop current playback
        video_gnome_video_player_stop(self->player);
        self->is_playing = FALSE;
        gtk_button_set_icon_name(GTK_BUTTON(self->play_button), "media-playback-start-symbolic");
    }
}
