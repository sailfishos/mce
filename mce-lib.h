/**
 * @file mce-lib.h
 * Headers for various helper functions
 * for the Mode Control Entity
 * <p>
 * Copyright (c) 2004 - 2011 Nokia Corporation and/or its subsidiary(-ies).
 * Copyright (c) 2014 - 2019 Jolla Ltd.
 * Copyright (c) 2025 - 2026 Jolla Mobile Ltd
 * <p>
 * @author David Weinehall <david.weinehall@nokia.com>
 * @author Tapio Rantala <ext-tapio.rantala@nokia.com>
 * @author Santtu Lakkala <ext-santtu.1.lakkala@nokia.com>
 * @author Simo Piiroinen <simo.piiroinen@jollamobile.com>
 *
 * mce is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License
 * version 2.1 as published by the Free Software Foundation.
 *
 * mce is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with mce.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef _MCE_LIB_H_
#define _MCE_LIB_H_

#include <stdbool.h>

#include <glib.h>

/** Find the number of bits of a type */
#define mce_bitsize_of(__x)			((guint)(sizeof (__x) * 8))

/** translation structure */
typedef struct {
	const gint number;		/**< Number representation */
	const gchar *const string;	/**< String representation */
} mce_translation_t;

void mce_set_bit(guint bit, gulong **bitfield);
void mce_clear_bit(guint bit, gulong **bitfield);
gboolean mce_test_bit(guint bit, const gulong *bitfield);

gboolean mce_string_to_bitfield(const gchar *string, gulong **bitfield, gsize bitfieldsize);
gchar *mce_bitfield_to_string(const gulong *bitfield, gsize bitfieldsize);

const gchar *mce_bin_to_string(guint bin);

const gchar *mce_translate_int_to_string_with_default(const mce_translation_t translation[], gint number, const gchar *default_string);
const gchar *mce_translate_int_to_string(const mce_translation_t translation[], gint number);

gint mce_translate_string_to_int_with_default(const mce_translation_t translation[], const gchar *const string, gint default_number);
gint mce_translate_string_to_int(const mce_translation_t translation[], const gchar *const string);

gchar *mce_strstr_delim(const gchar *const haystack, const char *needle, const char *const delimiter);
gboolean mce_strmemcmp(guint8 *mem, const gchar *str, gulong len);

int64_t mce_lib_get_boot_tick(void);
int64_t mce_lib_get_mono_tick(void);
int64_t mce_lib_get_real_tick(void);

guint mce_wakelocked_timeout_add_full(gint priority, guint interval, GSourceFunc function, gpointer data, GDestroyNotify notify);
guint mce_wakelocked_timeout_add(guint interval, GSourceFunc function, gpointer data);
guint mce_wakelocked_idle_add(GSourceFunc function, gpointer data);

char *mce_strip_string(char *str);
char *mce_slice_token(char *pos, char **ppos, const char *sep);
char *mce_append_string(char *pos, char *end, const char *str);

gchar **mce_strv_new       (const gchar *str);
void    mce_strv_free      (gchar **arr);
gchar  *mce_strv_to_string (gchar **arr);
gsize   mce_strv_length    (gchar **arr);
bool    mce_strv_contains  (gchar **arr, const gchar *item);
gchar **mce_strv_clear     (gchar **arr);
gchar **mce_strv_remove    (gchar **arr, const gchar *item);
gchar **mce_strv_append    (gchar **arr, const gchar *item);
gchar **mce_strv_add       (gchar **arr, const gchar *item);

#endif /* _MCE_LIB_H_ */
