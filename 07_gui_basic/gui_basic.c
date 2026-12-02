#include <gtk/gtk.h>

typedef struct {
    GtkWidget *entry;
    GtkWidget *result_label;
    GtkWidget *count_label;
    GtkWidget *status_label;
    int click_count;
} AppData;

void on_submit(GtkWidget *widget, gpointer user_data)
{
    (void)widget;

    AppData *app = user_data;

    const char *name =
        gtk_entry_get_text(GTK_ENTRY(app->entry));

    if (name[0] == '\0') {
        gtk_label_set_text(
            GTK_LABEL(app->status_label),
            "Status: Please enter your name."
        );
        return;
    }

    char message[512];
    char count[64];

    app->click_count++;

    g_snprintf(message, sizeof(message),
               "Hello, %s!", name);

    g_snprintf(count, sizeof(count),
               "Click Count: %d", app->click_count);

    gtk_label_set_text(
        GTK_LABEL(app->result_label), message);

    gtk_label_set_text(
        GTK_LABEL(app->count_label), count);

    gtk_label_set_text(
        GTK_LABEL(app->status_label),
        "Status: Event processed successfully."
    );

    g_print("[EVENT] Submit button clicked\n");
    g_print("[INPUT] %s\n", name);
    g_print("[COUNT] %d\n\n", app->click_count);
}

void on_reset(GtkWidget *widget, gpointer user_data)
{
    (void)widget;

    AppData *app = user_data;

    app->click_count = 0;

    gtk_entry_set_text(GTK_ENTRY(app->entry), "");

    gtk_label_set_text(
        GTK_LABEL(app->result_label),
        "Waiting for input..."
    );

    gtk_label_set_text(
        GTK_LABEL(app->count_label),
        "Click Count: 0"
    );

    gtk_label_set_text(
        GTK_LABEL(app->status_label),
        "Status: Reset completed."
    );

    g_print("[EVENT] Reset button clicked\n\n");
}

int main(int argc, char *argv[])
{
    gtk_init(&argc, &argv);

    AppData app = {0};

    GtkWidget *window =
        gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_title(
        GTK_WINDOW(window),
        "Lab3 - GTK Basic Programming"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window), 580, 430);

    gtk_window_set_position(
        GTK_WINDOW(window), GTK_WIN_POS_CENTER);

    gtk_container_set_border_width(
        GTK_CONTAINER(window), 30);

    GtkWidget *main_box =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);

    gtk_container_add(
        GTK_CONTAINER(window), main_box);

    GtkWidget *title =
        gtk_label_new(NULL);

    gtk_label_set_markup(
        GTK_LABEL(title),
        "<span size='xx-large' weight='bold'>"
        "GTK Basic Programming"
        "</span>"
    );

    gtk_box_pack_start(
        GTK_BOX(main_box), title,
        FALSE, FALSE, 0);

    GtkWidget *subtitle =
        gtk_label_new("Operating Systems - Lab3");

    gtk_box_pack_start(
        GTK_BOX(main_box), subtitle,
        FALSE, FALSE, 0);

    GtkWidget *separator =
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);

    gtk_box_pack_start(
        GTK_BOX(main_box), separator,
        FALSE, FALSE, 0);

    GtkWidget *input_label =
        gtk_label_new("Enter your name:");

    gtk_box_pack_start(
        GTK_BOX(main_box), input_label,
        FALSE, FALSE, 0);

    app.entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(app.entry), "Type your name here");

    gtk_entry_set_max_length(
        GTK_ENTRY(app.entry), 50);

    gtk_box_pack_start(
        GTK_BOX(main_box), app.entry,
        FALSE, FALSE, 0);

    GtkWidget *button_box =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    GtkWidget *submit =
        gtk_button_new_with_label("Submit");

    GtkWidget *reset =
        gtk_button_new_with_label("Reset");

    GtkWidget *exit_button =
        gtk_button_new_with_label("Exit");

    gtk_box_pack_start(
        GTK_BOX(button_box), submit, TRUE, TRUE, 0);

    gtk_box_pack_start(
        GTK_BOX(button_box), reset, TRUE, TRUE, 0);

    gtk_box_pack_start(
        GTK_BOX(button_box), exit_button,
        TRUE, TRUE, 0);

    gtk_box_pack_start(
        GTK_BOX(main_box), button_box,
        FALSE, FALSE, 0);

    app.result_label =
        gtk_label_new("Waiting for input...");

    gtk_box_pack_start(
        GTK_BOX(main_box), app.result_label,
        FALSE, FALSE, 0);

    app.count_label =
        gtk_label_new("Click Count: 0");

    gtk_box_pack_start(
        GTK_BOX(main_box), app.count_label,
        FALSE, FALSE, 0);

    app.status_label =
        gtk_label_new("Status: Ready");

    gtk_box_pack_end(
        GTK_BOX(main_box), app.status_label,
        FALSE, FALSE, 0);

    g_signal_connect(
        submit, "clicked",
        G_CALLBACK(on_submit), &app);

    g_signal_connect(
        reset, "clicked",
        G_CALLBACK(on_reset), &app);

    g_signal_connect(
        app.entry, "activate",
        G_CALLBACK(on_submit), &app);

    g_signal_connect_swapped(
        exit_button, "clicked",
        G_CALLBACK(gtk_widget_destroy), window);

    g_signal_connect(
        window, "destroy",
        G_CALLBACK(gtk_main_quit), NULL);

    gtk_widget_show_all(window);

    g_print("===== GTK Basic Test =====\n");
    g_print("[OK] GTK initialized\n");
    g_print("[OK] Window created\n");
    g_print("[OK] Widgets created\n");
    g_print("[OK] Event handlers registered\n");
    g_print("[OK] GUI event loop started\n\n");

    gtk_main();

    g_print("[OK] GUI event loop terminated\n");
    g_print("[OK] Program closed\n");

    return 0;
}
