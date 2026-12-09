/* GTK 4.10+ comparison client. */
#include <gtk/gtk.h>
#include "scan.h"

static GtkWidget *window, *source, *output, *logview, *run, *progress;

static void picked(GObject *obj, GAsyncResult *result, gpointer text) {
    GFile *file = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(obj), result, NULL);
    if (!file) return;
    char *path = g_file_get_path(file);
    if (path) gtk_editable_set_text(GTK_EDITABLE(text), path);
    g_free(path);
    g_object_unref(file);
}

static void choose(GtkButton *button, gpointer text) {
    (void)button;
    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_select_folder(dialog, GTK_WINDOW(window), NULL, picked, text);
    g_object_unref(dialog);
}

static void scan(GTask *task, gpointer obj, gpointer data, GCancellable *cancel) {
    (void)obj;
    (void)cancel;
    scan_paths(data);
    g_task_return_boolean(task, TRUE);
}

static void complete(GObject *obj, GAsyncResult *result, gpointer data) {
    (void)obj;
    (void)data;
    Scan *job = g_task_get_task_data(G_TASK(result));
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(logview));
    GtkTextIter it;
    gtk_text_buffer_set_text(buf, "", -1);
    gtk_text_buffer_get_end_iter(buf, &it);
    for (int i = 0; i < job->count; i++) {
        char *line = g_filename_display_name(job->lines[i]);
        gtk_text_buffer_insert(buf, &it, line, -1);
        gtk_text_buffer_insert(buf, &it, "\n", 1);
        g_free(line);
    }
    gtk_text_buffer_insert(buf, &it, job->error ? "路径错误" : "预览完成，未写入文件", -1);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(logview), gtk_text_buffer_get_insert(buf),
                                 0, TRUE, 0, 1);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress), job->error ? 0 : 1);
    gtk_widget_set_sensitive(run, TRUE);
    report_scan(job);
}

static void start(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    if (!gtk_widget_get_sensitive(run)) return;
    Scan *job = g_new0(Scan, 1);
    g_strlcpy(job->source, gtk_editable_get_text(GTK_EDITABLE(source)), sizeof job->source);
    g_strlcpy(job->output, gtk_editable_get_text(GTK_EDITABLE(output)), sizeof job->output);
    gtk_widget_set_sensitive(run, FALSE);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress), .1);
    GTask *task = g_task_new(NULL, NULL, complete, NULL);
    g_task_set_task_data(task, job, g_free);
    g_task_run_in_thread(task, scan);
    g_object_unref(task);
}

static GtkWidget *path_row(GtkWidget *box, const char *label) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *field = gtk_entry_new(), *button = gtk_button_new_with_label("选择");
    gtk_widget_set_hexpand(field, TRUE);
    gtk_widget_set_focusable(button, FALSE);
    gtk_box_append(GTK_BOX(row), gtk_label_new(label));
    gtk_box_append(GTK_BOX(row), field);
    gtk_box_append(GTK_BOX(row), button);
    gtk_box_append(GTK_BOX(box), row);
    g_signal_connect(button, "clicked", G_CALLBACK(choose), field);
    g_signal_connect(field, "activate", G_CALLBACK(start), NULL);
    return field;
}

static void activate(GtkApplication *app, gpointer data) {
    (void)data;
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "TeaGFX / GTK");
    gtk_window_set_default_size(GTK_WINDOW(window), 680, 560);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_window_set_child(GTK_WINDOW(window), box);
    source = path_row(box, "源目录");
    output = path_row(box, "输出目录");
    run = gtk_button_new_with_label("预览");
    g_signal_connect(run, "clicked", G_CALLBACK(start), NULL);
    gtk_box_append(GTK_BOX(box), run);
    progress = gtk_progress_bar_new();
    gtk_box_append(GTK_BOX(box), progress);
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    logview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(logview), FALSE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), logview);
    gtk_box_append(GTK_BOX(box), scroll);
    gtk_widget_grab_focus(source);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("org.auilib.CompareGTK", G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
