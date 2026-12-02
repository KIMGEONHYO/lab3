#include <gtk/gtk.h>

typedef struct {
    GtkWindow *window;
    GtkTextBuffer *buffer;
    GtkLabel *status;
} Editor;

static void on_file_response(GtkNativeDialog *dialog, int response,
                             gpointer data)
{
    Editor *editor = data;
    GtkFileChooser *chooser = GTK_FILE_CHOOSER(dialog);

    if (response == GTK_RESPONSE_ACCEPT) {
        GFile *file = gtk_file_chooser_get_file(chooser);
        GError *error = NULL;

        if (gtk_file_chooser_get_action(chooser) == GTK_FILE_CHOOSER_ACTION_OPEN) {
            char *contents = NULL;
            gsize length = 0;

            if (g_file_load_contents(file, NULL, &contents, &length, NULL, &error)) {
                if (length <= G_MAXINT &&
                    g_utf8_validate(contents, (gssize)length, NULL)) {
                    gtk_text_buffer_set_text(editor->buffer, contents, (int)length);
                    gtk_label_set_text(editor->status, "파일을 열었습니다.");
                } else {
                    gtk_label_set_text(editor->status,
                                       "읽을 수 있는 UTF-8 텍스트 파일을 선택하세요.");
                }
                g_free(contents);
            }
        } else {
            GtkTextIter start, end;
            gtk_text_buffer_get_bounds(editor->buffer, &start, &end);
            char *text = gtk_text_buffer_get_text(editor->buffer, &start, &end, FALSE);

            if (g_file_replace_contents(file, text, strlen(text), NULL, FALSE,
                                        G_FILE_CREATE_NONE, NULL, NULL, &error)) {
                gtk_label_set_text(editor->status, "파일을 저장했습니다.");
            }
            g_free(text);
        }

        if (error != NULL) {
            gtk_label_set_text(editor->status, error->message);
            g_error_free(error);
        }
        g_object_unref(file);
    }

    g_object_unref(dialog);
}

static void on_file_button_clicked(GtkButton *button, gpointer data)
{
    Editor *editor = data;
    gboolean saving = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "save"));

    GtkFileChooserNative *dialog = gtk_file_chooser_native_new(
        saving ? "다른 이름으로 저장" : "파일 열기",
        editor->window,
        saving ? GTK_FILE_CHOOSER_ACTION_SAVE : GTK_FILE_CHOOSER_ACTION_OPEN,
        saving ? "저장" : "열기",
        "취소"
    );

    if (saving) {
        gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "edited.txt");
    }

    gtk_native_dialog_set_modal(GTK_NATIVE_DIALOG(dialog), TRUE);
    g_signal_connect(dialog, "response", G_CALLBACK(on_file_response), editor);
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(dialog));
}

static void on_activate(GtkApplication *app, gpointer data)
{
    (void)data;

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Lab3 - GTK File Editor");
    gtk_window_set_default_size(GTK_WINDOW(window), 540, 360);

    GtkWidget *layout = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(layout, 12);
    gtk_widget_set_margin_end(layout, 12);
    gtk_widget_set_margin_top(layout, 12);
    gtk_widget_set_margin_bottom(layout, 12);
    gtk_window_set_child(GTK_WINDOW(window), layout);

    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *open_button = gtk_button_new_with_label("열기");
    GtkWidget *save_button = gtk_button_new_with_label("다른 이름으로 저장");
    gtk_box_append(GTK_BOX(buttons), open_button);
    gtk_box_append(GTK_BOX(buttons), save_button);
    gtk_box_append(GTK_BOX(layout), buttons);

    GtkWidget *view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), view);
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_box_append(GTK_BOX(layout), scroll);

    GtkWidget *status = gtk_label_new("텍스트 파일을 열거나 내용을 입력하세요.");
    gtk_label_set_xalign(GTK_LABEL(status), 0.0);
    gtk_label_set_wrap(GTK_LABEL(status), TRUE);
    gtk_box_append(GTK_BOX(layout), status);

    Editor *editor = g_new0(Editor, 1);
    editor->window = GTK_WINDOW(window);
    editor->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    editor->status = GTK_LABEL(status);
    g_object_set_data_full(G_OBJECT(window), "editor", editor, g_free);

    g_object_set_data(G_OBJECT(save_button), "save", GINT_TO_POINTER(TRUE));
    g_signal_connect(open_button, "clicked", G_CALLBACK(on_file_button_clicked), editor);
    g_signal_connect(save_button, "clicked", G_CALLBACK(on_file_button_clicked), editor);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new(
        "edu.lab3.fileeditor", G_APPLICATION_DEFAULT_FLAGS
    );
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);

    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
