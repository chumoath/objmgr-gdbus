#ifndef OBJMGR_PATH_UTIL_H
#define OBJMGR_PATH_UTIL_H

#include <glib.h>

gchar *append_path_segment(const gchar *target, const gchar *segment);

gint count_path_depth(const gchar *path, const gchar *base);

gboolean path_starts_with(const gchar *path, const gchar *prefix);

gboolean path_ends_with(const gchar *path, const gchar *suffix);

gchar *path_parent(const gchar *path);

gchar *path_strip_trailing_slash(const gchar *path);

#endif
