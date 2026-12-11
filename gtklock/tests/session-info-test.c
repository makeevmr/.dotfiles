#include <glib/gstdio.h>
#include "../session-info.c"

static guint ticks;

static gboolean tick(gpointer data) {
    (void)data;
    ticks++;
    return G_SOURCE_CONTINUE;
}

static void iterate_for(gint64 milliseconds) {
    gint64 deadline = g_get_monotonic_time() + milliseconds * 1000;
    while (g_get_monotonic_time() < deadline) {
        while (g_main_context_iteration(NULL, FALSE));
        g_usleep(1000);
    }
}

static void test_layout_parser(void) {
    gchar *layout = parse_layout("{\"xkb_active_layout_name\":\"English (US)\"}");
    g_assert_cmpstr(layout, ==, "EN");
    g_free(layout);
    layout = parse_layout("  \"xkb_active_layout_name\" : \"Russian\"");
    g_assert_cmpstr(layout, ==, "RU");
    g_free(layout);
    g_assert_null(parse_layout("{\"success\":true}"));
    g_assert_null(parse_layout("\"xkb_active_layout_name\":null"));
    g_assert_null(parse_layout("\"xkb_active_layout_name\":\"unterminated"));
}

static void test_async_watch(void) {
    GError *error = NULL;
    gchar *directory = g_dir_make_tmp("gtklock-layout-test-XXXXXX", &error);
    g_assert_no_error(error);
    gchar *command = g_build_filename(directory, "swaymsg", NULL);
    const gchar mock[] =
        "#!/usr/bin/python3\n"
        "import sys, time\n"
        "if 'get_inputs' in sys.argv:\n"
        "    time.sleep(0.3)\n"
        "    print('[{\"xkb_active_layout_name\":\"English (US)\"}]', flush=True)\n"
        "else:\n"
        "    print('{\"input\":{\"xkb_active_layout_name\":\"Russian\"}}', flush=True)\n"
        "    time.sleep(30)\n";
    g_file_set_contents(command, mock, -1, &error);
    g_assert_no_error(error);
    g_assert_cmpint(g_chmod(command, 0700), ==, 0);
    gchar *path = g_strconcat(directory, ":", g_getenv("PATH"), NULL);
    g_setenv("PATH", path, TRUE);

    struct GtkLock lock = {0};
    lock.app = gtk_application_new("org.dotfiles.LayoutTest", G_APPLICATION_NON_UNIQUE);
    lock.windows = g_array_new(FALSE, FALSE, sizeof(struct Window *));
    guint timer = g_timeout_add(10, tick, NULL);
    on_activation(&lock, 0);
    iterate_for(150);
    /* A delayed snapshot must not block password input/main-loop callbacks. */
    g_assert_cmpuint(ticks, >=, 3);
    g_assert_nonnull(layout_query);
    g_assert_cmpstr(current_layout, ==, "RU");
    iterate_for(350);
    /* The newer event wins when the older snapshot finally arrives. */
    g_assert_null(layout_query);
    g_assert_cmpstr(current_layout, ==, "RU");
    g_assert_nonnull(layout_watch);

    GSubprocess *first_child = g_object_ref(layout_watch);
    g_subprocess_force_exit(first_child);
    iterate_for(100);
    g_assert_null(layout_watch);
    g_assert_cmpstr(current_layout, ==, "Unknown");
    g_assert_cmpuint(reconnect_source, !=, 0);
    /* Advance the retry timer without waiting five seconds in the test. */
    GSource *retry = g_main_context_find_source_by_id(NULL, reconnect_source);
    g_source_set_ready_time(retry, 0);
    iterate_for(150);
    g_assert_nonnull(layout_watch);
    g_assert_true(layout_watch != first_child);
    g_assert_cmpstr(current_layout, ==, "RU");
    g_object_unref(first_child);

    GSubprocess *child = g_object_ref(layout_watch);
    g_source_remove(timer);
    stop_layout_watch(NULL, NULL);
    iterate_for(100);
    g_assert_null(layout_watch);
    g_assert_null(layout_events);
    g_assert_null(current_layout);
    g_assert_cmpuint(reconnect_source, ==, 0);
    g_assert_true(g_subprocess_wait(child, NULL, &error));
    g_assert_no_error(error);
    g_object_unref(child);
    g_array_free(lock.windows, TRUE);
    g_object_unref(lock.app);
    g_remove(command);
    g_rmdir(directory);
    g_free(path);
    g_free(command);
    g_free(directory);
}

int main(int argc, char **argv) {
    g_test_init(&argc, &argv, NULL);
    g_test_add_func("/layout/parser", test_layout_parser);
    g_test_add_func("/layout/async-watch", test_async_watch);
    return g_test_run();
}
