#include "metadata_editor.h"
#include <glib/gi18n.h>
#include <adwaita.h>

struct _VideoGNOMEMetadataEditorClass {
    GObjectClass parent_class;
};

G_DEFINE_TYPE(VideoGNOMEMetadataEditor, video_gnome_metadata_editor, G_TYPE_OBJECT)

static void on_save_clicked(GtkButton *button, gpointer user_data);
static void on_cover_button_clicked(GtkButton *button, gpointer user_data);
static void on_window_close_request(GtkWindow *window, gpointer user_data);

static void video_gnome_metadata_editor_finalize(GObject *object) {
    VideoGNOMEMetadataEditor *self = VIDEO_GNOME_METADATA_EDITOR(object);
    
    if (self->window) {
        gtk_window_destroy(self->window);
    }
    
    g_clear_object(&self->item);
    g_free(self->temp_cover_path);
    
    G_OBJECT_CLASS(video_gnome_metadata_editor_parent_class)->finalize(object);
}

static void video_gnome_metadata_editor_class_init(VideoGNOMEMetadataEditorClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->finalize = video_gnome_metadata_editor_finalize;
}

static void video_gnome_metadata_editor_init(VideoGNOMEMetadataEditor *self) {
    self->window = NULL;
    self->name_entry = NULL;
    self->cover_image = NULL;
    self->cover_button = NULL;
    self->item = NULL;
    self->temp_cover_path = NULL;
}

VideoGNOMEMetadataEditor *video_gnome_metadata_editor_new(GtkWindow *parent_window) {
    VideoGNOMEMetadataEditor *self = g_object_new(VIDEO_GNOME_TYPE_METADATA_EDITOR, NULL);
    
    // Create window
    self->window = GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(self->window, _("Edit Metadata"));
    gtk_window_set_modal(self->window, TRUE);
    gtk_window_set_transient_for(self->window, parent_window);
    gtk_window_set_default_size(self->window, 400, 300);
    
    // Create main box
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_all(main_box, 12);
    gtk_window_set_child(self->window, main_box);
    
    // Create header
    GtkWidget *header = gtk_label_new(_("Edit Video Metadata"));
    gtk_label_set_xalign(GTK_LABEL(header), 0.0);
    GtkWidget *header_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_append(GTK_BOX(header_box), header);
    gtk_widget_add_css_class(header_box, "title");
    gtk_box_append(GTK_BOX(main_box), header_box);
    
    // Name entry
    GtkWidget *name_label = gtk_label_new(_("Name:"));
    gtk_label_set_xalign(GTK_LABEL(name_label), 0.0);
    self->name_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(self->name_entry), _("Enter video name"));
    
    GtkWidget *name_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(name_row), name_label);
    gtk_box_append(GTK_BOX(name_row), self->name_entry);
    gtk_widget_set_hexpand(name_row, TRUE);
    gtk_box_append(GTK_BOX(main_box), name_row);
    
    // Cover image section
    GtkWidget *cover_label = gtk_label_new(_("Cover Image:"));
    gtk_label_set_xalign(GTK_LABEL(cover_label), 0.0);
    
    self->cover_image = gtk_image_new();
    gtk_image_set_icon_name(GTK_IMAGE(self->cover_image), "video-x-generic-symbolic");
    gtk_image_set_pixel_size(GTK_IMAGE(self->cover_image), 128);
    
    self->cover_button = gtk_button_new_with_label(_("Select Cover"));
    g_signal_connect(self->cover_button, "clicked", G_CALLBACK(on_cover_button_clicked), self);
    
    GtkWidget *cover_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(cover_box), cover_label);
    gtk_box_append(GTK_BOX(cover_box), self->cover_image);
    gtk_box_append(GTK_BOX(cover_box), self->cover_button);
    gtk_widget_set_hexpand(cover_box, TRUE);
    gtk_box_append(GTK_BOX(main_box), cover_box);
    
    // Buttons
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_add_css_class(button_box, "button-box");
    gtk_widget_set_halign(button_box, GTK_ALIGN_END);
    
    GtkWidget *cancel_button = gtk_button_new_with_label(_("Cancel"));
    g_signal_connect(cancel_button, "clicked", G_CALLBACK(gtk_window_destroy), self->window);
    
    GtkWidget *save_button = gtk_button_new_with_label(_("Save"));
    gtk_widget_add_css_class(save_button, "suggested-action");
    g_signal_connect(save_button, "clicked", G_CALLBACK(on_save_clicked), self);
    
    gtk_box_append(GTK_BOX(button_box), cancel_button);
    gtk_box_append(GTK_BOX(button_box), save_button);
    gtk_box_append(GTK_BOX(main_box), button_box);
    
    // Connect close request
    g_signal_connect(self->window, "close-request", G_CALLBACK(on_window_close_request), self);
    
    return self;
}

void video_gnome_metadata_editor_edit_item(VideoGNOMEMetadataEditor *self, VideoGNOMEVideoItem *item) {
    if (!item) return;
    
    // Set the item
    if (self->item) {
        g_object_unref(self->item);
    }
    self->item = g_object_ref(item);
    
    // Set name
    const gchar *name = video_gnome_video_item_get_display_name(item);
    gtk_entry_set_text(GTK_ENTRY(self->name_entry), name ? name : "");
    
    // Set cover image
    const gchar *cover_path = video_gnome_video_item_get_cover_path(item);
    if (cover_path && g_file_test(cover_path, G_FILE_TEST_EXISTS)) {
        gtk_image_set_from_file(GTK_IMAGE(self->cover_image), cover_path);
        self->temp_cover_path = g_strdup(cover_path);
    } else {
        gtk_image_set_icon_name(GTK_IMAGE(self->cover_image), "video-x-generic-symbolic");
        g_free(self->temp_cover_path);
        self->temp_cover_path = NULL;
    }
    
    // Show window
    gtk_window_present(self->window);
}

static void on_save_clicked(GtkButton *button, gpointer user_data) {
    VideoGNOMEMetadataEditor *self = VIDEO_GNOME_METADATA_EDITOR(user_data);
    
    if (!self->item) return;
    
    // Save name
    const gchar *name = gtk_entry_get_text(GTK_ENTRY(self->name_entry));
    if (name && *name) {
        video_gnome_video_item_set_display_name(self->item, name);
    }
    
    // Save cover path
    if (self->temp_cover_path) {
        video_gnome_video_item_set_cover_path(self->item, self->temp_cover_path);
    }
    
    // Close window
    gtk_window_destroy(self->window);
}

static void on_cover_button_clicked(GtkButton *button, gpointer user_data) {
    VideoGNOMEMetadataEditor *self = VIDEO_GNOME_METADATA_EDITOR(user_data);
    
    // Create file chooser dialog
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        _("Select Cover Image"),
        self->window,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        _("_Cancel"), GTK_RESPONSE_CANCEL,
        _("_Open"), GTK_RESPONSE_ACCEPT,
        NULL
    );
    
    // Set filters
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, _("Image Files"));
    gtk_file_filter_add_mime_type(filter, "image/*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
    
    // Run dialog
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_file(GTK_FILE_CHOOSER(dialog));
        if (filename) {
            gchar *path = g_file_get_path(filename);
            
            // Update cover image
            gtk_image_set_from_file(GTK_IMAGE(self->cover_image), path);
            
            // Store temp path
            g_free(self->temp_cover_path);
            self->temp_cover_path = path;
            
            g_object_unref(filename);
        }
    }
    
    gtk_window_destroy(GTK_WINDOW(dialog));
}

static void on_window_close_request(GtkWindow *window, gpointer user_data) {
    VideoGNOMEMetadataEditor *self = VIDEO_GNOME_METADATA_EDITOR(user_data);
    
    // Clean up temp cover path
    g_free(self->temp_cover_path);
    self->temp_cover_path = NULL;
    
    // Clear item reference
    g_clear_object(&self->item);
    
    return FALSE; // Allow window to close
}
