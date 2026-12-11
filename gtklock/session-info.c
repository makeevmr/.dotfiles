#include <gtk/gtk.h>
#include <string.h>

#include "gtklock-module.h"

#define MODULE_DATA(window) ((window)->module_data[self_id])
#define LANGUAGE_LABEL(window) ((GtkWidget *)MODULE_DATA(window))

const gchar module_name[] = "session-info";
const guint module_major_version = 2;
const guint module_minor_version = 1;
GOptionEntry module_entries[] = {{NULL}};

static int self_id;

static gchar *current_layout;
static GSubprocess *layout_watch;
static GSubprocess *layout_query;
static GDataInputStream *layout_events;
static GCancellable *layout_cancel;
static guint reconnect_source;
static guint query_timeout_source;
static guint event_revision;
static guint query_revision;
static gboolean stopping;

static gchar *parse_layout(const gchar *output) {
	const gchar marker[] = "\"xkb_active_layout_name\"";
	const gchar *start = strstr(output, marker);
	if (start == NULL) {
		return NULL;
	}
	start += strlen(marker);
	while (g_ascii_isspace(*start)) start++;
	if (*start++ != ':') return NULL;
	while (g_ascii_isspace(*start)) start++;
	if (*start++ != '\"') return NULL;
	const gchar *end = strchr(start, '\"');
	if (end == NULL) return NULL;

	gchar *layout = g_strndup(start, end - start);
	if (g_str_has_prefix(layout, "English")) {
		g_free(layout);
		return g_strdup("EN");
	}
	if (g_str_has_prefix(layout, "Russian")) {
		g_free(layout);
		return g_strdup("RU");
	}
	return layout;
}

static void update_window_label(struct Window *window, const gchar *layout) {
	if (LANGUAGE_LABEL(window) == NULL) return;
	gchar *label = g_strdup_printf("LANG: %s", layout);
	gtk_label_set_text(GTK_LABEL(LANGUAGE_LABEL(window)), label);
	g_free(label);
}

/* Takes ownership of layout; unchanged layouts do not redraw every output. */
static void set_layout(struct GtkLock *gtklock, gchar *layout) {
	if (layout == NULL) return;
	if (g_strcmp0(current_layout, layout) == 0) {
		g_free(layout);
		return;
	}
	g_free(current_layout);
	current_layout = layout;
	for (guint i = 0; i < gtklock->windows->len; i++) {
		struct Window *window = g_array_index(gtklock->windows, struct Window *, i);
		update_window_label(window, current_layout);
	}
}

static gboolean start_layout_watch(gpointer data);

static void layout_event_ready(GObject *source, GAsyncResult *result, gpointer data) {
	GError *error = NULL;
	gchar *line = g_data_input_stream_read_line_finish(G_DATA_INPUT_STREAM(source),
		result, NULL, &error);
	g_clear_error(&error);
	if (stopping) {
		g_free(line);
		return;
	}
	if (line == NULL) {
		event_revision++;
		g_clear_object(&layout_events);
		g_subprocess_force_exit(layout_watch);
		g_clear_object(&layout_watch);
		set_layout(data, g_strdup("Unknown"));
		reconnect_source = g_timeout_add_seconds(5, start_layout_watch, data);
		return;
	}
	gchar *layout = parse_layout(line);
	g_free(line);
	if (layout != NULL) {
		event_revision++;
		set_layout(data, layout);
	}
	g_data_input_stream_read_line_async(layout_events, G_PRIORITY_DEFAULT,
		layout_cancel, layout_event_ready, data);
}

static gboolean query_timed_out(gpointer data) {
	(void)data;
	query_timeout_source = 0;
	if (layout_query != NULL) g_subprocess_force_exit(layout_query);
	return G_SOURCE_REMOVE;
}

static void initial_layout_ready(GObject *source, GAsyncResult *result, gpointer data) {
	GError *error = NULL;
	gchar *output = NULL;
	gboolean success = g_subprocess_communicate_utf8_finish(G_SUBPROCESS(source),
		result, &output, NULL, &error);
	if (query_timeout_source != 0) {
		g_source_remove(query_timeout_source);
		query_timeout_source = 0;
	}
	/* A newer input event must win over a slow initial snapshot. */
	if (!stopping && success && g_subprocess_get_successful(G_SUBPROCESS(source)) &&
		query_revision == event_revision) {
		set_layout(data, parse_layout(output));
	}
	g_clear_error(&error);
	g_free(output);
	g_clear_object(&layout_query);
}

static gboolean start_layout_watch(gpointer data) {
	reconnect_source = 0;
	if (stopping) return G_SOURCE_REMOVE;
	GError *error = NULL;
	layout_watch = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE |
		G_SUBPROCESS_FLAGS_STDERR_SILENCE, &error,
		"swaymsg", "-r", "-m", "-t", "subscribe", "[\"input\"]", NULL);
	if (layout_watch == NULL) {
		g_clear_error(&error);
		reconnect_source = g_timeout_add_seconds(5, start_layout_watch, data);
		return G_SOURCE_REMOVE;
	}
	layout_events = g_data_input_stream_new(g_subprocess_get_stdout_pipe(layout_watch));
	g_data_input_stream_read_line_async(layout_events, G_PRIORITY_DEFAULT,
		layout_cancel, layout_event_ready, data);

	if (layout_query == NULL) {
		layout_query = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE |
			G_SUBPROCESS_FLAGS_STDERR_SILENCE, &error,
			"swaymsg", "-t", "get_inputs", "-r", NULL);
		if (layout_query != NULL) {
			query_revision = event_revision;
			query_timeout_source = g_timeout_add_seconds(3, query_timed_out, NULL);
			g_subprocess_communicate_utf8_async(layout_query, NULL, layout_cancel,
				initial_layout_ready, data);
		}
		g_clear_error(&error);
	}
	return G_SOURCE_REMOVE;
}

static void stop_layout_watch(GApplication *app, gpointer data) {
	(void)app;
	(void)data;
	stopping = TRUE;
	g_cancellable_cancel(layout_cancel);
	if (reconnect_source != 0) g_source_remove(reconnect_source);
	if (query_timeout_source != 0) g_source_remove(query_timeout_source);
	reconnect_source = query_timeout_source = 0;
	if (layout_watch != NULL) g_subprocess_force_exit(layout_watch);
	if (layout_query != NULL) g_subprocess_force_exit(layout_query);
	g_clear_object(&layout_events);
	g_clear_object(&layout_watch);
	g_clear_object(&layout_query);
	g_clear_object(&layout_cancel);
	g_clear_pointer(&current_layout, g_free);
}

static void show_password_form_on_all_outputs(struct GtkLock *gtklock) {
	for (guint i = 0; i < gtklock->windows->len; i++) {
		struct Window *window = g_array_index(gtklock->windows, struct Window *, i);
		gtk_revealer_set_reveal_child(GTK_REVEALER(window->body_revealer), TRUE);
	}
}

void on_activation(struct GtkLock *gtklock, int id) {
	self_id = id;
	stopping = FALSE;
	event_revision = 0;
	layout_cancel = g_cancellable_new();
	g_signal_connect(gtklock->app, "shutdown", G_CALLBACK(stop_layout_watch), NULL);
	start_layout_watch(gtklock);
}

void on_focus_change(struct GtkLock *gtklock, struct Window *window, struct Window *old_window) {
	(void)window;
	(void)old_window;
	show_password_form_on_all_outputs(gtklock);
}

void on_window_create(struct GtkLock *gtklock, struct Window *window) {
	(void)gtklock;
	gtk_widget_set_halign(window->body_grid, GTK_ALIGN_CENTER);
	gtk_widget_set_halign(window->input_field, GTK_ALIGN_CENTER);
	gtk_widget_set_hexpand(window->input_field, FALSE);

	GtkWidget *language_label = gtk_label_new("LANG: ...");
	gtk_widget_set_name(language_label, "language");
	gtk_widget_set_halign(language_label, GTK_ALIGN_CENTER);
	gtk_container_add(GTK_CONTAINER(window->window_box), language_label);
	gtk_box_reorder_child(GTK_BOX(window->window_box), language_label, 2);
	MODULE_DATA(window) = language_label;

	gtk_widget_set_no_show_all(window->input_label, TRUE);
	gtk_widget_hide(window->input_label);
	gtk_widget_set_no_show_all(window->unlock_button, TRUE);
	gtk_widget_hide(window->unlock_button);

	update_window_label(window, current_layout != NULL ? current_layout : "...");
}
