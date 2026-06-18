#include "path_util.h"
#include <string.h>

gchar *append_path_segment(const gchar *target, const gchar *segment)
{
    return g_strconcat(target, "/", segment, NULL);
}

gint count_path_depth(const gchar *path, const gchar *base)
{
    if (!path || !base)
        return 0;
    gsize base_len = strlen(base);
    const gchar *rest = path + base_len;
    gint depth = 0;
    for (; *rest; rest++)
    {
        if (*rest == '/')
            depth++;
    }
    return depth;
}

gboolean path_starts_with(const gchar *path, const gchar *prefix)
{
    if (!path || !prefix)
        return FALSE;
    return g_str_has_prefix(path, prefix);
}

gboolean path_ends_with(const gchar *path, const gchar *suffix)
{
    if (!path || !suffix)
        return FALSE;
    gsize path_len = strlen(path);
    gsize suffix_len = strlen(suffix);
    if (suffix_len > path_len)
        return FALSE;
    return strcmp(path + path_len - suffix_len, suffix) == 0;
}

gchar *path_parent(const gchar *path)
{
    if (!path)
        return NULL;
    gchar *copy = g_strdup(path);
    gchar *pos = strrchr(copy, '/');
    if (!pos)
    {
        g_free(copy);
        return g_strdup("");
    }
    if (pos == copy)
    {
        g_free(copy);
        return g_strdup("/");
    }
    *pos = '\0';
    return copy;
}

gchar *path_strip_trailing_slash(const gchar *path)
{
    if (!path)
        return NULL;
    gsize len = strlen(path);
    if (len > 1 && path[len - 1] == '/')
        return g_strndup(path, len - 1);
    return g_strdup(path);
}
