#include <gtk/gtk.h>
#include <string.h>

typedef struct {
    GtkWidget *window;
    GtkWidget *text_view;
    GtkWidget *status;
    GtkTextBuffer *buffer;
    gchar *filename;
} Editor;

static void show_error(Editor *app, const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_ERROR,
        GTK_BUTTONS_OK,
        "%s", message);

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void update_status(Editor *app)
{
    gchar *name = app->filename
        ? g_path_get_basename(app->filename)
        : g_strdup("Untitled");

    gboolean modified =
        gtk_text_buffer_get_modified(app->buffer);

    gchar *title = g_strdup_printf(
        "%s%s - Lab3 Text Editor",
        modified ? "*" : "", name);

    gtk_window_set_title(
        GTK_WINDOW(app->window), title);

    gchar *status = g_strdup_printf(
        "File: %s  |  Lines: %d  |  Characters: %d"
        "  |  %s",
        name,
        gtk_text_buffer_get_line_count(app->buffer),
        gtk_text_buffer_get_char_count(app->buffer),
        modified ? "Modified" : "Saved");

    gtk_label_set_text(GTK_LABEL(app->status), status);

    g_free(name);
    g_free(title);
    g_free(status);
}

static void on_changed(GtkTextBuffer *buffer, gpointer data)
{
    (void)buffer;
    update_status(data);
}

static gchar *choose_file(Editor *app, gboolean save)
{
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        save ? "Save File" : "Open File",
        GTK_WINDOW(app->window),
        save ? GTK_FILE_CHOOSER_ACTION_SAVE
             : GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancel", GTK_RESPONSE_CANCEL,
        save ? "_Save" : "_Open",
        GTK_RESPONSE_ACCEPT,
        NULL);

    GtkFileFilter *filter = gtk_file_filter_new();

    gtk_file_filter_set_name(filter, "Text Files (*.txt)");
    gtk_file_filter_add_pattern(filter, "*.txt");

    gtk_file_chooser_add_filter(
        GTK_FILE_CHOOSER(dialog), filter);

    GtkFileFilter *all = gtk_file_filter_new();

    gtk_file_filter_set_name(all, "All Files");
    gtk_file_filter_add_pattern(all, "*");

    gtk_file_chooser_add_filter(
        GTK_FILE_CHOOSER(dialog), all);

    if (save) {
        gtk_file_chooser_set_do_overwrite_confirmation(
            GTK_FILE_CHOOSER(dialog), TRUE);

        if (app->filename)
            gtk_file_chooser_set_filename(
                GTK_FILE_CHOOSER(dialog), app->filename);
        else
            gtk_file_chooser_set_current_name(
                GTK_FILE_CHOOSER(dialog), "untitled.txt");
    }

    gchar *filename = NULL;

    if (gtk_dialog_run(GTK_DIALOG(dialog)) ==
        GTK_RESPONSE_ACCEPT) {

        filename = gtk_file_chooser_get_filename(
            GTK_FILE_CHOOSER(dialog));
    }

    gtk_widget_destroy(dialog);

    return filename;
}

static gboolean save_file(Editor *app, gboolean save_as)
{
    gchar *filename;

    if (save_as || app->filename == NULL)
        filename = choose_file(app, TRUE);
    else
        filename = g_strdup(app->filename);

    if (!filename)
        return FALSE;

    GtkTextIter start, end;

    gtk_text_buffer_get_bounds(
        app->buffer, &start, &end);

    gchar *text = gtk_text_buffer_get_text(
        app->buffer, &start, &end, FALSE);

    GError *error = NULL;

    gboolean success = g_file_set_contents(
        filename, text, -1, &error);

    if (!success) {
        show_error(app, error->message);
        g_error_free(error);
        g_free(text);
        g_free(filename);
        return FALSE;
    }

    g_free(app->filename);
    app->filename = filename;

    gtk_text_buffer_set_modified(app->buffer, FALSE);

    update_status(app);

    g_print("[SAVE] %s\n", app->filename);
    g_print("[OK] File saved successfully\n");

    g_free(text);

    return TRUE;
}

static gboolean confirm_discard(Editor *app)
{
    if (!gtk_text_buffer_get_modified(app->buffer))
        return TRUE;

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_WARNING,
        GTK_BUTTONS_NONE,
        "The document has unsaved changes.");

    gtk_message_dialog_format_secondary_text(
        GTK_MESSAGE_DIALOG(dialog),
        "Do you want to save before continuing?");

    gtk_dialog_add_buttons(
        GTK_DIALOG(dialog),
        "Cancel", GTK_RESPONSE_CANCEL,
        "Discard", GTK_RESPONSE_REJECT,
        "Save", GTK_RESPONSE_ACCEPT,
        NULL);

    gint response = gtk_dialog_run(GTK_DIALOG(dialog));

    gtk_widget_destroy(dialog);

    if (response == GTK_RESPONSE_ACCEPT)
        return save_file(app, FALSE);

    return response == GTK_RESPONSE_REJECT;
}

static void on_new(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    if (!confirm_discard(app))
        return;

    g_clear_pointer(&app->filename, g_free);

    gtk_text_buffer_set_text(app->buffer, "", -1);
    gtk_text_buffer_set_modified(app->buffer, FALSE);

    update_status(app);

    g_print("[NEW] New document created\n");
}

static void on_open(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    if (!confirm_discard(app))
        return;

    gchar *filename = choose_file(app, FALSE);

    if (!filename)
        return;

    gchar *text = NULL;
    gsize length = 0;
    GError *error = NULL;

    if (!g_file_get_contents(
        filename, &text, &length, &error)) {

        show_error(app, error->message);
        g_error_free(error);
        g_free(filename);
        return;
    }

    if (length > G_MAXINT ||
        !g_utf8_validate(text, length, NULL)) {

        show_error(app, "Only valid UTF-8 text files are supported.");

        g_free(text);
        g_free(filename);
        return;
    }

    g_free(app->filename);
    app->filename = filename;

    gtk_text_buffer_set_text(
        app->buffer, text, (gint)length);

    gtk_text_buffer_set_modified(app->buffer, FALSE);

    update_status(app);

    g_print("[OPEN] %s\n", app->filename);
    g_print("[OK] File loaded: %zu bytes\n", length);

    g_free(text);
}

static void on_save(GtkWidget *widget, gpointer data)
{
    (void)widget;
    save_file(data, FALSE);
}

static void on_save_as(GtkWidget *widget, gpointer data)
{
    (void)widget;
    save_file(data, TRUE);
}

static void on_cut(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    gtk_text_buffer_cut_clipboard(
        app->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),
        TRUE);
}

static void on_copy(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    gtk_text_buffer_copy_clipboard(
        app->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
}

static void on_paste(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    gtk_text_buffer_paste_clipboard(
        app->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),
        NULL, TRUE);
}

static void on_select_all(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    GtkTextIter start, end;

    gtk_text_buffer_get_bounds(
        app->buffer, &start, &end);

    gtk_text_buffer_select_range(
        app->buffer, &start, &end);
}

static gboolean on_delete(GtkWidget *widget,
                          GdkEvent *event, gpointer data)
{
    (void)widget;
    (void)event;

    return !confirm_discard(data);
}

static void on_editor_exit(GtkWidget *widget, gpointer data)
{
    (void)widget;

    Editor *app = data;

    gtk_window_close(GTK_WINDOW(app->window));
}

static void add_menu_item(GtkWidget *menu,
                          GtkAccelGroup *accel,
                          const char *label,
                          guint key,
                          GdkModifierType modifiers,
                          GCallback callback,
                          Editor *app)
{
    GtkWidget *item =
        gtk_menu_item_new_with_label(label);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);

    g_signal_connect(item, "activate", callback, app);

    if (key)
        gtk_widget_add_accelerator(
            item, "activate", accel,
            key, modifiers, GTK_ACCEL_VISIBLE);
}

static void add_button(GtkWidget *box,
                       const char *label,
                       GCallback callback,
                       Editor *app)
{
    GtkWidget *button = gtk_button_new_with_label(label);

    gtk_box_pack_start(
        GTK_BOX(box), button, FALSE, FALSE, 0);

    g_signal_connect(button, "clicked", callback, app);
}

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    Editor app = {0};

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_default_size(
        GTK_WINDOW(app.window), 900, 650);

    gtk_window_set_position(
        GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);

    GtkWidget *main_box =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    gtk_container_add(
        GTK_CONTAINER(app.window), main_box);

    GtkAccelGroup *accel = gtk_accel_group_new();

    gtk_window_add_accel_group(
        GTK_WINDOW(app.window), accel);

    GtkWidget *menu_bar = gtk_menu_bar_new();

    GtkWidget *file_item =
        gtk_menu_item_new_with_label("File");

    GtkWidget *edit_item =
        gtk_menu_item_new_with_label("Edit");

    GtkWidget *file_menu = gtk_menu_new();
    GtkWidget *edit_menu = gtk_menu_new();

    gtk_menu_item_set_submenu(
        GTK_MENU_ITEM(file_item), file_menu);

    gtk_menu_item_set_submenu(
        GTK_MENU_ITEM(edit_item), edit_menu);

    gtk_menu_shell_append(
        GTK_MENU_SHELL(menu_bar), file_item);

    gtk_menu_shell_append(
        GTK_MENU_SHELL(menu_bar), edit_item);

    add_menu_item(file_menu, accel, "New",
        GDK_KEY_n, GDK_CONTROL_MASK,
        G_CALLBACK(on_new), &app);

    add_menu_item(file_menu, accel, "Open",
        GDK_KEY_o, GDK_CONTROL_MASK,
        G_CALLBACK(on_open), &app);

    add_menu_item(file_menu, accel, "Save",
        GDK_KEY_s, GDK_CONTROL_MASK,
        G_CALLBACK(on_save), &app);

    add_menu_item(file_menu, accel, "Save As",
        GDK_KEY_s, GDK_CONTROL_MASK | GDK_SHIFT_MASK,
        G_CALLBACK(on_save_as), &app);

    add_menu_item(file_menu, accel, "Exit",
        GDK_KEY_q, GDK_CONTROL_MASK,
        G_CALLBACK(on_editor_exit), &app);

    add_menu_item(edit_menu, accel, "Cut",
        GDK_KEY_x, GDK_CONTROL_MASK,
        G_CALLBACK(on_cut), &app);

    add_menu_item(edit_menu, accel, "Copy",
        GDK_KEY_c, GDK_CONTROL_MASK,
        G_CALLBACK(on_copy), &app);

    add_menu_item(edit_menu, accel, "Paste",
        GDK_KEY_v, GDK_CONTROL_MASK,
        G_CALLBACK(on_paste), &app);

    add_menu_item(edit_menu, accel, "Select All",
        GDK_KEY_a, GDK_CONTROL_MASK,
        G_CALLBACK(on_select_all), &app);

    gtk_box_pack_start(
        GTK_BOX(main_box), menu_bar, FALSE, FALSE, 0);

    GtkWidget *toolbar =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    gtk_container_set_border_width(
        GTK_CONTAINER(toolbar), 10);

    add_button(toolbar, "New", G_CALLBACK(on_new), &app);
    add_button(toolbar, "Open", G_CALLBACK(on_open), &app);
    add_button(toolbar, "Save", G_CALLBACK(on_save), &app);
    add_button(toolbar, "Save As", G_CALLBACK(on_save_as), &app);

    gtk_box_pack_start(
        GTK_BOX(main_box), toolbar, FALSE, FALSE, 0);

    GtkWidget *scroll =
        gtk_scrolled_window_new(NULL, NULL);

    app.text_view = gtk_text_view_new();

    gtk_text_view_set_wrap_mode(
        GTK_TEXT_VIEW(app.text_view), GTK_WRAP_WORD_CHAR);

    gtk_text_view_set_monospace(
        GTK_TEXT_VIEW(app.text_view), TRUE);

    gtk_text_view_set_left_margin(
        GTK_TEXT_VIEW(app.text_view), 15);

    gtk_text_view_set_right_margin(
        GTK_TEXT_VIEW(app.text_view), 15);

    gtk_text_view_set_top_margin(
        GTK_TEXT_VIEW(app.text_view), 15);

    app.buffer = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(app.text_view));

    gtk_container_add(
        GTK_CONTAINER(scroll), app.text_view);

    gtk_box_pack_start(
        GTK_BOX(main_box), scroll, TRUE, TRUE, 0);

    app.status = gtk_label_new("");

    gtk_widget_set_margin_start(app.status, 10);
    gtk_widget_set_margin_end(app.status, 10);
    gtk_widget_set_margin_top(app.status, 8);
    gtk_widget_set_margin_bottom(app.status, 8);

    gtk_label_set_xalign(GTK_LABEL(app.status), 0);

    gtk_box_pack_end(
        GTK_BOX(main_box), app.status, FALSE, FALSE, 0);

    g_signal_connect(
        app.buffer, "changed",
        G_CALLBACK(on_changed), &app);

    g_signal_connect(
        app.buffer, "modified-changed",
        G_CALLBACK(on_changed), &app);

    g_signal_connect(
        app.window, "delete-event",
        G_CALLBACK(on_delete), &app);

    g_signal_connect(
        app.window, "destroy",
        G_CALLBACK(gtk_main_quit), NULL);

    update_status(&app);

    gtk_widget_show_all(app.window);

    g_print("===== Lab3 GTK Text Editor =====\n");
    g_print("[OK] GTK initialized\n");
    g_print("[OK] Text editor started\n\n");

    gtk_main();

    g_free(app.filename);
    g_object_unref(accel);

    g_print("[OK] Text editor closed\n");

    return 0;
}
