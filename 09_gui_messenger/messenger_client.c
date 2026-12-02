#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <pthread.h>
#include <sys/time.h>
#include "messenger_common.h"

typedef struct {
    GtkWidget *window;
    GtkWidget *entry;
    GtkWidget *status;
    GtkWidget *send_button;
    GtkWidget *file_button;
    GtkWidget *text_view;
    GtkTextBuffer *buffer;
    int sock;
    char name[32];
    char room[32];
} App;

static App app;

static void append_message(const char *message)
{
    GtkTextIter end;

    gtk_text_buffer_get_end_iter(app.buffer, &end);

    gchar *safe = g_utf8_make_valid(message, -1);

    gtk_text_buffer_insert(app.buffer, &end, safe, -1);
    gtk_text_buffer_insert(app.buffer, &end, "\n", -1);

    g_free(safe);

    gtk_text_buffer_get_end_iter(app.buffer, &end);

    gtk_text_view_scroll_to_iter(
        GTK_TEXT_VIEW(app.text_view),
        &end, 0.0, FALSE, 0, 0);
}

static gboolean update_chat(gpointer data)
{
    append_message(data);
    g_free(data);

    return G_SOURCE_REMOVE;
}

static void queue_message(const char *message)
{
    g_idle_add(update_chat, g_strdup(message));
}

static gboolean disconnected(gpointer data)
{
    (void)data;

    gtk_label_set_text(
        GTK_LABEL(app.status), "Disconnected");

    gtk_widget_set_sensitive(app.send_button, FALSE);
    gtk_widget_set_sensitive(app.file_button, FALSE);
    gtk_widget_set_sensitive(app.entry, FALSE);

    append_message("[SYSTEM] Connection closed.");

    return G_SOURCE_REMOVE;
}

static void *receive_thread(void *arg)
{
    (void)arg;

    char line[8192];

    while (recv_line(app.sock, line, sizeof(line)) >= 0) {

        if (strncmp(line, "TEXT ", 5) == 0) {

            queue_message(line + 5);

        } else if (strncmp(line, "FILE ", 5) == 0) {

            size_t size;
            char sender[32];
            char filename[256];

            if (sscanf(line + 5, "%zu %31s %255[^\n]",
                       &size, sender, filename) != 3 ||
                size > FILE_LIMIT)
                break;

            unsigned char *data = malloc(size ? size : 1);

            if (!data)
                break;

            if (recv_bytes(app.sock, data, size) < 0) {
                free(data);
                break;
            }

            gchar *dir = g_strdup_printf(
                "received/%s", app.name);

            g_mkdir_with_parents(dir, 0700);

            gchar *base = g_path_get_basename(filename);

            gchar *path = g_strdup_printf(
                "%s/%s-XXXXXX", dir, base);

            int fd = g_mkstemp(path);
            gboolean saved = FALSE;

            if (fd >= 0) {
                FILE *file = fdopen(fd, "wb");

                if (file) {
                    size_t written = fwrite(data, 1, size, file);
                    int closed = fclose(file);

                    saved = written == size && closed == 0;
                } else {
                    close(fd);
                }

                if (!saved)
                    g_unlink(path);
            }

            gchar *message;

            if (saved) {
                message = g_strdup_printf(
                    "[FILE RECEIVED] From: %s\n"
                    "File: %s (%zu bytes)\n"
                    "Saved: %s",
                    sender, filename, size, path);
            } else {
                message = g_strdup_printf(
                    "[ERROR] File save failed: %s", filename);
            }

            queue_message(message);
            g_print("%s\n", message);

            g_free(message);
            g_free(path);
            g_free(base);
            g_free(dir);
            free(data);
        }
    }

    g_idle_add(disconnected, NULL);

    return NULL;
}

static void on_send(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;

    const char *text =
        gtk_entry_get_text(GTK_ENTRY(app.entry));

    if (!*text)
        return;

    if (strlen(text) > 4000 ||
        strchr(text, '\r') || strchr(text, '\n')) {

        append_message("[ERROR] Invalid or oversized message.");
        return;
    }

    gchar *message = g_strdup_printf("MSG %s\n", text);

    if (send_all(app.sock, message) < 0) {
        append_message("[ERROR] Message send failed.");
        shutdown(app.sock, SHUT_RDWR);
    } else {
        gtk_entry_set_text(GTK_ENTRY(app.entry), "");
    }

    g_free(message);
}

static void on_send_file(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Select File to Send",
        GTK_WINDOW(app.window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancel", GTK_RESPONSE_CANCEL,
        "_Send", GTK_RESPONSE_ACCEPT,
        NULL);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) !=
        GTK_RESPONSE_ACCEPT) {

        gtk_widget_destroy(dialog);
        return;
    }

    gchar *path = gtk_file_chooser_get_filename(
        GTK_FILE_CHOOSER(dialog));

    gtk_widget_destroy(dialog);

    gchar *contents = NULL;
    gsize size = 0;
    GError *error = NULL;
    GStatBuf st;

    if (g_stat(path, &st) != 0 ||
        !S_ISREG(st.st_mode) ||
        st.st_size > FILE_LIMIT) {

        append_message("[ERROR] Select a file up to 10 MB.");
        g_free(path);
        return;
    }

    if (!g_file_get_contents(
            path, &contents, &size, &error)) {

        append_message(error->message);

        g_error_free(error);
        g_free(path);
        return;
    }

    gchar *filename = g_path_get_basename(path);

    if (size > FILE_LIMIT ||
        strlen(filename) > 255 ||
        strchr(filename, '\n') ||
        strchr(filename, '\r') ||
        strchr(filename, '\\')) {

        append_message("[ERROR] Invalid file name or size.");
        g_free(filename);
        g_free(contents);
        g_free(path);
        return;
    }

    gchar *header = g_strdup_printf(
        "FILE %zu %s\n", size, filename);

    if (send_all(app.sock, header) == 0 &&
        send_bytes(app.sock, contents, size) == 0) {

        gchar *message = g_strdup_printf(
            "[FILE UPLOADED] %s (%zu bytes)",
            filename, size);

        append_message(message);
        g_print("%s\n", message);

        g_free(message);

    } else {
        append_message("[ERROR] File transmission failed.");
        shutdown(app.sock, SHUT_RDWR);
    }

    g_free(header);
    g_free(filename);
    g_free(contents);
    g_free(path);
}

static int valid_name(const char *name)
{
    if (!*name || strlen(name) > 31)
        return 0;

    for (; *name; name++)
        if (!g_ascii_isalnum(*name) &&
            *name != '_' && *name != '-')
            return 0;

    return 1;
}

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    if (argc != 3 ||
        !valid_name(argv[1]) ||
        !valid_name(argv[2])) {

        printf("Usage: %s <username> <room>\n", argv[0]);
        return 1;
    }

    strcpy(app.name, argv[1]);
    strcpy(app.room, argv[2]);

    app.sock = socket(AF_INET, SOCK_STREAM, 0);

    if (app.sock < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(MESSENGER_PORT);

    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(app.sock, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {

        perror("connect");
        close(app.sock);
        return 1;
    }

    struct timeval timeout = {3, 0};

    setsockopt(app.sock, SOL_SOCKET, SO_SNDTIMEO,
               &timeout, sizeof(timeout));

    char join[128];

    snprintf(join, sizeof(join),
             "JOIN %s %s\n", app.name, app.room);

    if (send_all(app.sock, join) < 0) {
        close(app.sock);
        return 1;
    }

    char reply[1024];

    if (recv_line(app.sock, reply, sizeof(reply)) < 0 ||
        strcmp(reply, "TEXT [SYSTEM] Registration successful") != 0) {

        fprintf(stderr, "Registration failed.\n");
        close(app.sock);
        return 1;
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gchar *title = g_strdup_printf(
        "Lab3 Messenger - %s", app.name);

    gtk_window_set_title(GTK_WINDOW(app.window), title);

    g_free(title);

    gtk_window_set_default_size(
        GTK_WINDOW(app.window), 650, 520);

    gtk_container_set_border_width(
        GTK_CONTAINER(app.window), 15);

    GtkWidget *box =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    gtk_container_add(
        GTK_CONTAINER(app.window), box);

    GtkWidget *heading = gtk_label_new(NULL);

    gtk_label_set_markup(
        GTK_LABEL(heading),
        "<span size='x-large' weight='bold'>"
        "Lab3 GUI Messenger</span>");

    gtk_box_pack_start(
        GTK_BOX(box), heading, FALSE, FALSE, 0);

    gchar *info = g_strdup_printf(
        "User: %s   |   Chat Room: %s",
        app.name, app.room);

    GtkWidget *user_info = gtk_label_new(info);

    g_free(info);

    gtk_box_pack_start(
        GTK_BOX(box), user_info, FALSE, FALSE, 0);

    app.status =
        gtk_label_new("Connected | 127.0.0.1:9100");

    gtk_box_pack_start(
        GTK_BOX(box), app.status, FALSE, FALSE, 0);

    GtkWidget *scroll =
        gtk_scrolled_window_new(NULL, NULL);

    app.text_view = gtk_text_view_new();

    gtk_text_view_set_editable(
        GTK_TEXT_VIEW(app.text_view), FALSE);

    gtk_text_view_set_cursor_visible(
        GTK_TEXT_VIEW(app.text_view), FALSE);

    gtk_text_view_set_wrap_mode(
        GTK_TEXT_VIEW(app.text_view), GTK_WRAP_WORD_CHAR);

    gtk_text_view_set_left_margin(
        GTK_TEXT_VIEW(app.text_view), 10);

    gtk_text_view_set_right_margin(
        GTK_TEXT_VIEW(app.text_view), 10);

    app.buffer = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(app.text_view));

    gtk_container_add(
        GTK_CONTAINER(scroll), app.text_view);

    gtk_box_pack_start(
        GTK_BOX(box), scroll, TRUE, TRUE, 0);

    GtkWidget *input_box =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    app.entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(app.entry), "Type a message...");

    gtk_entry_set_max_length(
        GTK_ENTRY(app.entry), 1000);

    app.send_button =
        gtk_button_new_with_label("Send");

    app.file_button =
        gtk_button_new_with_label("Send File");

    gtk_box_pack_start(
        GTK_BOX(input_box), app.entry, TRUE, TRUE, 0);

    gtk_box_pack_start(
        GTK_BOX(input_box), app.send_button, FALSE, FALSE, 0);

    gtk_box_pack_start(
        GTK_BOX(input_box), app.file_button, FALSE, FALSE, 0);

    gtk_box_pack_start(
        GTK_BOX(box), input_box, FALSE, FALSE, 0);

    GtkWidget *footer = gtk_label_new(
        "Operating Systems - Lab3 | TCP + pthread + GTK");

    gtk_box_pack_start(
        GTK_BOX(box), footer, FALSE, FALSE, 0);

    g_signal_connect(app.send_button, "clicked",
                     G_CALLBACK(on_send), NULL);

    g_signal_connect(app.entry, "activate",
                     G_CALLBACK(on_send), NULL);

    g_signal_connect(app.file_button, "clicked",
                     G_CALLBACK(on_send_file), NULL);

    g_signal_connect(app.window, "destroy",
                     G_CALLBACK(gtk_main_quit), NULL);

    pthread_t receiver;

    if (pthread_create(&receiver, NULL,
                       receive_thread, NULL) != 0) {

        close(app.sock);
        return 1;
    }

    gtk_widget_show_all(app.window);

    append_message("[SYSTEM] Registration successful.");

    g_print("[CONNECTED] %s | Room: %s\n",
            app.name, app.room);

    gtk_main();

    send_all(app.sock, "/quit\n");

    shutdown(app.sock, SHUT_RDWR);

    pthread_join(receiver, NULL);

    close(app.sock);

    return 0;
}
