#include <gtk/gtk.h>

static void on_button_clicked(GtkButton *button, gpointer data)
{
    (void)button;
    gtk_label_set_text(GTK_LABEL(data), "Button clicked!");
}

static void on_activate(GtkApplication *app, gpointer data)
{
    (void)data;

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Lab3 - GTK Button");
    gtk_window_set_default_size(GTK_WINDOW(window), 320, 160);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *label = gtk_label_new("Press the button.");
    GtkWidget *button = gtk_button_new_with_label("Click me");

    gtk_box_append(GTK_BOX(box), label);
    gtk_box_append(GTK_BOX(box), button);
    gtk_window_set_child(GTK_WINDOW(window), box);

    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), label);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new(
        "edu.lab3.buttondemo", G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    return status;
}
