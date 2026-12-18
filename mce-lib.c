/**
 * @file mce-lib.c
 * This file provides various helper functions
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

#include "mce-lib.h"

#include "mce.h"
#include "mce-wakelock.h"

#include <stdio.h>

/**
 * Set a bit
 *
 * @param bit The bit to set
 * @param bitfield A pointer to an array with the bitfield
 */
void mce_set_bit(guint bit, gulong **bitfield)
{
	if ((bitfield == NULL) || (*bitfield == NULL))
		goto EXIT;

	(*bitfield)[bit / mce_bitsize_of(**bitfield)] |= 1UL << (bit % mce_bitsize_of(**bitfield));

EXIT:
	return;
}

/**
 * Clear a bit
 *
 * @param bit The bit to clear
 * @param bitfield A pointer to an array with the bitfield
 */
void mce_clear_bit(guint bit, gulong **bitfield)
{
	if ((bitfield == NULL) || (*bitfield == NULL))
		goto EXIT;

	(*bitfield)[bit / mce_bitsize_of(**bitfield)] &= ~(1UL << (bit % mce_bitsize_of(**bitfield)));

EXIT:
	return;
}

/**
 * Test whether a bit is set
 *
 * @param bit The bit to test for
 * @param bitfield An array with the bitfield
 * @return TRUE if the bit is set,
 *         FALSE if the bit is unset
 */
gboolean mce_test_bit(guint bit, const gulong *bitfield)
{
	return ((1UL << (bit % mce_bitsize_of(*bitfield))) &
		(((gulong *)bitfield)[bit / mce_bitsize_of(*bitfield)])) != 0;
}

/**
 * Convert a string to a bitfield
 *
 * @param string The string with comma-separated numbers
 *               to turn into a bitfield
 * @param[in,out] bitfield A bitfield to return the string in
 * @param bitfieldsize The size of the bitfield
 * @return TRUE on success,
 *         FALSE if the string could not be parsed numerically
 *               or if a number was out of range for the bitfield
 */
gboolean mce_string_to_bitfield(const gchar *string,
			    gulong **bitfield, gsize bitfieldsize)
{
	gchar *tmp = (gchar *)string;
	gboolean status = FALSE;
	int offset = 0;
	guint num;

	if ((string == NULL) || (bitfield == NULL) || (*bitfield == NULL))
		goto EXIT;

	while ((sscanf(tmp, "%u%n", &num, &offset) != 0) && (offset != 0)) {
		/* Make sure we can represent this number */
		if (num > (bitfieldsize * mce_bitsize_of(**bitfield)))
			goto EXIT;

		mce_set_bit(num, bitfield);
		tmp += (offset + 1);
		offset = 0;
	}

	status = TRUE;

EXIT:
	return status;
}

/**
 * Convert a bitfield to a string
 *
 * @param bitfield The bitfield to convert to a comma-separated string
 *                 with the numbers of the set bits
 * @param bitfieldsize The size of the bitfield
 * @return A string with the newly allocated string on success,
 *         NULL on failure
 */
gchar *mce_bitfield_to_string(const gulong *bitfield, gsize bitfieldsize)
{
	/* Always pass 0; this way a NULL string represents failure,
	 * and a string with no bits set will represent an empty mask;
	 * we also simplify the g_strdup_printf() case quite a bit
	 */
	gchar *res = g_strdup("0");

	for (guint i = 0; i < bitfieldsize; i++) {
		if (!bitfield[i])
			continue;
		for (guint j = 0; j < mce_bitsize_of(*bitfield); j++) {
			if (bitfield[i] & (1UL << j)) {
				gchar *old = res;
				res = g_strdup_printf("%s,%u", old, j + i * mce_bitsize_of(*bitfield));
				g_free(old);
			}
		}
	}

	return res;
}

/**
 * Convert a value to a binary string (9-bit, since it's for Lysti)
 * FIXME: convert to handle arbitrary length instead and make reentrant
 * @note This function is non-reentrant; it returns a fixed sized,
 *       statically allocated, string that should not be freed
 *
 * @param bin The value to convert to a binary string
 * @return A static string with a representation the value
 */
const gchar *mce_bin_to_string(guint bin)
{
	static gchar bin_string[] = "000000000";
	gint i;

	for (i = 0; i < 9; i++) {
		bin_string[8 - i] = (bin & (1 << i)) ? '1' : '0';
	}

	return bin_string;
}

/**
 * Translate an integer to its string representation;
 * if no valid mapping exists, return the provided default string
 * (if one has been provided)
 *
 * @param translation A mce_translation_t mapping
 * @param number The number to map to a string
 * @param default_string The default string to return if no match is found
 * @return A string translation of the integer
 */
const gchar *mce_translate_int_to_string_with_default(const mce_translation_t translation[], gint number, const gchar *default_string)
{
	const gchar *string;
	gint i = 0;

	/* This might seem awkward, but it's made to allow sparse
	 * number spaces
	 */
	do {
		string = translation[i].string;
	} while (translation[i].number != MCE_INVALID_TRANSLATION &&
		 translation[i++].number != number);

	/* XXX: will this really behave correctly if there's only
	 * one (MCE_INVALID_TRANSLATION) element in the structure?
	 */
	if ((translation[i].number == MCE_INVALID_TRANSLATION) &&
	    (translation[i - 1].number != number) &&
	    (default_string != NULL))
		string = default_string;

	return string;
}

/**
 * Translate an integer to its string representation
 *
 * @param translation A mce_translation_t mapping
 * @param number The number to map to a string
 * @return A string translation of the integer
 */
const gchar *mce_translate_int_to_string(const mce_translation_t translation[],
					 gint number)
{
	return mce_translate_int_to_string_with_default(translation, number, NULL);
}

/**
 * Translate a string to its integer representation
 * if no valid mapping exists, return the provided default integer
 * (if one has been provided)
 *
 * @param translation A mce_translation_t mapping
 * @param string The string to map to an number
 * @param default_integer The number to return if no match is found
 * @return An integer translation value of the string
 */
gint mce_translate_string_to_int_with_default(const mce_translation_t translation[], const gchar *const string, gint default_integer)
{
	gint number = MCE_INVALID_TRANSLATION;
	gint i = 0;

	while (translation[i].number != MCE_INVALID_TRANSLATION) {
		/* If the string matches, set number and stop searching */
		if (!strcmp(translation[i].string, string)) {
			number = translation[i].number;
			break;
		}

		i++;
	}

	if (translation[i].number == MCE_INVALID_TRANSLATION)
		number = default_integer;

	return number;
}

/**
 * Translate a string to its integer representation
 *
 * @param translation A mce_translation_t mapping
 * @param string The string to map to an number
 * @return An integer translation value of the string
 */
gint mce_translate_string_to_int(const mce_translation_t translation[],
				 const gchar *const string)
{
	return mce_translate_string_to_int_with_default(translation, string, MCE_INVALID_TRANSLATION);
}

/**
 * Locate a delimited substring
 *
 * @param haystack The string to search in
 * @param needle The string to search for
 * @param delimiter The delimiter
 * @return A pointer to the position of the substring on match,
 *         NULL if no match found
 */
gchar *mce_strstr_delim(const gchar *const haystack, const char *needle,
		    const char *const delimiter)
{
	char *match = NULL;
	const char *tmp2;
	size_t dlen;

	if ((haystack == NULL) || (needle == NULL))
		return NULL;

	/* If there's no delimiter, we'll behave as strstr */
	dlen = (delimiter == NULL) ? 0 : strlen(delimiter);

	tmp2 = haystack;

	while (tmp2 != NULL) {
		const char *tmp;
		ptrdiff_t len;

		/* Find the first occurence of the delimiter */
		if (dlen != 0)
			tmp = strstr(tmp2, delimiter);
		else
			tmp = NULL;

		/* If there's a delimiter, match up to it,
		 * if not, match the entire remaining string
		 */
		if (tmp != NULL)
			len = tmp - tmp2;
		else
			len = strlen(tmp2);

		/* If we find a match, we're done */
		if ((match = g_strstr_len(tmp2, len, needle)) != NULL)
			goto EXIT;

		/* If there's no more delimiters, we're done */
		if (len == 0)
			goto EXIT;

		/* Skip past the current token + the delimiter */
		tmp2 += (len + dlen);
	};

EXIT:
	return match;
}

/**
 * Compare a string with memory, with length checks
 *
 * @param mem The memory to compare with
 * @param str The string to compare the memory to
 * @param len The length of the memory area
 * @return TRUE if the string matches the memory area,
 *         FALSE if the memory area does not match, or if the lengths differ
 */
gboolean mce_strmemcmp(guint8 *mem, const gchar *str, gulong len)
{
	gboolean result = FALSE;

	if (strlen(str) != len)
		goto EXIT;

	if (memcmp(mem, str, len) != 0)
		goto EXIT;

	result = TRUE;

EXIT:
	return result;
}

/** Get clock id specific time stamp in milliseconds
 *
 * @param id  Clock id such as CLOCK_REALTIME or CLOCK_MONOTONIC
 *
 * @return 64-bit timestamp
 */
static int64_t mce_lib_get_tick(clockid_t id)
{
	int64_t res = 0;

	struct timespec ts;

	if( clock_gettime(id, &ts) == 0 ) {
		res = ts.tv_sec;
		res *= 1000;
		res += ts.tv_nsec / 1000000;
	}

	return res;
}

/** Get CLOCK_BOOTTIME time stamp in milliseconds
 *
 * @return 64-bit timestamp
 */
int64_t mce_lib_get_boot_tick(void)
{
	return mce_lib_get_tick(CLOCK_BOOTTIME);
}

/** Get CLOCK_MONOTONIC time stamp in milliseconds
 *
 * @return 64-bit timestamp
 */
int64_t mce_lib_get_mono_tick(void)
{
	return mce_lib_get_tick(CLOCK_MONOTONIC);
}

/** Get CLOCK_REALTIME time stamp in milliseconds
 *
 * @return 64-bit timestamp
 */
int64_t mce_lib_get_real_tick(void)
{
	return mce_lib_get_tick(CLOCK_REALTIME);
}

/** Bookkeeping data for wakelocked glib timers */
typedef struct timeout_gate_t
{
	gchar       *tg_lock;
	GSourceFunc  tg_func;
	gpointer     tg_data;
	GDestroyNotify tg_free;
} timeout_gate_t;

/** Delete wakelocked glib timer gate
 */
static void
timeout_gate_delete_cb(gpointer aptr)
{
	timeout_gate_t *self = aptr;

	if( self->tg_free )
		self->tg_free(self->tg_data);

	mce_wakelock_release(self->tg_lock);

	g_free(self->tg_lock);
	g_slice_free1(sizeof *self, self);
}

/** Create wakelocked glib timer gate
 */
static timeout_gate_t *
timeout_gate_create(GSourceFunc func, gpointer aptr, GDestroyNotify notify)
{
	static unsigned uniq = 0;

	timeout_gate_t *self = g_slice_alloc0(sizeof *self);
	self->tg_lock = g_strdup_printf("mce_timeout_%u", ++uniq);
	self->tg_func = func;
	self->tg_data = aptr;
	self->tg_free = notify;
	mce_wakelock_obtain(self->tg_lock, -1);
	return self;
}

/** Handle wakelocked glib timeout
 */
static gboolean
timeout_gate_cb(gpointer aptr)
{
	timeout_gate_t *self = aptr;
	return self->tg_func(self->tg_data);
}

/** Wakelocking alternative for g_timeout_add_full()
 *
 * Obtains multiplexed wakelock that is released when the timeout
 * source is released either implicitly by returning FALSE from callback
 * function, or explicitly by calling g_source_remove().
 *
 * @param priority  the priority of the timeout source
 * @param interval  the time between calls to the function, in milliseconds
 * @param function  function to call
 * @param data      data to pass to function
 * @param notify    function to call when the timeout is removed, or NULL
 *
 * @return glib source identifier
 */
guint
mce_wakelocked_timeout_add_full(gint priority, guint interval,
				GSourceFunc function,
				gpointer data, GDestroyNotify notify)
{
	return g_timeout_add_full(priority, interval, timeout_gate_cb,
				  timeout_gate_create(function, data, notify),
				  timeout_gate_delete_cb);
}

/** Wakelocking alternative for g_timeout_add()
 *
 * See g_timeout_add_full() for details.
 *
 * @param interval  the time between calls to the function, in milliseconds
 * @param function  function to call
 * @param data      data to pass to function
 *
 * @return glib source identifier
 */
guint
mce_wakelocked_timeout_add(guint interval, GSourceFunc function, gpointer data)
{
	return mce_wakelocked_timeout_add_full(G_PRIORITY_DEFAULT, interval,
					       function, data, NULL);
}

/** Wakelocking alternative for g_idle_add()
 *
 * See g_timeout_add_full() for details.
 *
 * @param function  function to call
 * @param data      data to pass to function
 *
 * @return glib source identifier
 */
guint
mce_wakelocked_idle_add(GSourceFunc function, gpointer data)
{
	/* NB This not exactly like g_idle_add() */
	return mce_wakelocked_timeout_add_full(G_PRIORITY_DEFAULT, 0,
					       function, data, NULL);
}

/** ASCII white character predicate
 *
 * @param chr  Character to check
 *
 * @return true if character is whitespace, false otherwise
 */
static inline bool
mce_white_p(int chr)
{
    return (chr > 0) && (chr <= 32);
}

/** ASCII non-white character predicate
 *
 * @param chr  Character to check
 *
 * @return true if character is not whitespace, false otherwise
 */
static inline bool
mce_black_p(int chr)
{
    return (chr < 0) || (chr > 32);
}

/** Strip excess whitespace from string
 *
 * All leading and trailing whitespace is removed altogether. Other
 * sequeces of whitespace are compressed into a single space character.
 *
 * @param str String to strip, or NULL
 *
 * @return The given string (with possibly modified content)
 */
char *
mce_strip_string(char *str)
{
    if( str ) {
	char *src = str;
	char *dst = str;

	while( mce_white_p(*src) )
	    ++src;

	for( ;; ) {
	    while( mce_black_p(*src) )
		*dst++ = *src++;
	    while( mce_white_p(*src) )
		++src;
	    if( !*src )
		break;
	    *dst++ = ' ';
	}
	*dst = 0;
    }

    return str;
}

/** Extract a token from string
 *
 * Skips leading whitespace, then looks for / cuts at the first occurrence
 * of given separator characters / whitespace / end of string.
 *
 * Note that parse position is not advanced beyond end of string and any
 * number of empty tokens can be extracted from empty string. Thus, if
 * used in loop, end codition is: ending parse position is at end of string.
 *
 * @param pos   Starting parse position
 * @param ppos  Where to store ending parse position, or NULL
 * @param sep   String of separator chars, or
 *              NULL to slice at whitespace
 *
 * @return Extracted token
 */
char *
mce_slice_token(char *pos, char **ppos, const char *sep)
{
    char *beg = pos;

    if( beg ) {
	while( mce_white_p(*pos) )
	    ++pos;
	if( sep ) {
	    while( *pos && !strchr(sep, *pos) )
		++pos;
	}
	else {
	    while( *pos && !mce_white_p(*pos) )
		++pos;
	}
	if( *pos )
	    *pos++ = 0;
    }

    if( ppos )
	*ppos = pos;

    return mce_strip_string(beg);
}

char *
mce_append_string(char *pos, char *end, const char *str)
{
    if( pos && str ) {
	while( pos < end && *str )
	    *pos++ = *str++;
	*pos = 0;
    }
    return pos;
}

/** Construct string array from string
 *
 * @param str   String with ';' separated items, or NULL
 *
 * @return String array
 */
gchar **
mce_strv_new(const gchar *str)
{
    // null / empty str -> non-null, but empty array
    gchar **arr = g_strsplit(str ?: "", ";", -1);
    for( gsize i = 0; arr[i]; ++i )
	mce_strip_string(arr[i]);
    return arr;
}

/** Release string array
 *
 * @param arr   Null terminated array of strings, or NULL
 */
void
mce_strv_free(gchar **arr)
{
    g_strfreev(arr);
}

/** Combine string array into string
 *
 * @param arr   Null terminated array of strings, or NULL
 *
 * @return String with ';' separated items, or "" in case of null array
 */
gchar *
mce_strv_to_string(gchar **arr)
{
    return arr ? g_strjoinv(";", arr) : g_strdup("");
}

/** Get length of string array
 *
 * @param arr  Null terminated array of strings, or NULL
 *
 * @return Array length, or 0 in case of NULL array
 */
gsize
mce_strv_length(gchar **arr)
{
    gsize len = 0;

    if( arr ) {
	while( arr[len] )
	    ++len;
    }

    return len;
}

/** Check if string array contains given item
 *
 * @param arr   Null terminated array of strings, or NULL
 * @param item  String to find
 *
 * @return true if item is in the array, false otherwise
 */
bool
mce_strv_contains(gchar **arr, const gchar *item)
{
    if( arr && item ) {
	for( gsize i = 0; arr[i]; ++i )
	    if( !strcmp(arr[i], item) )
		return true;
    }
    return false;
}

/** Remove all items from string array
 *
 * @param arr   Null terminated array of strings, or NULL
 *
 * @return Updated string array
 */
gchar **
mce_strv_clear(gchar **arr)
{
    if( arr && arr[0] ) {
	for( gsize i = 0; arr[i]; ++i )
	    g_free(arr[i]);
	arr[0] = NULL;
	arr = g_realloc(arr, 1 * sizeof *arr);
    }

    return arr;
}

/** Remove all matching items from string array
 *
 * @param arr   Null terminated array of strings, or NULL
 * @param item  String to remove
 *
 * @return Updated string array
 */
gchar **
mce_strv_remove(gchar **arr, const gchar *item)
{
    if( arr && item ) {
	gsize idx = 0;
	gsize len = 0;

	while( arr[idx] ) {
	    gchar *val = arr[idx++];
	    if( !strcmp(val, item) )
		g_free(val);
	    else
		arr[len++] = val;
	}

	arr[len] = NULL;

	if( len != idx )
	    arr = g_realloc(arr, (len + 1) * sizeof *arr);
    }

    return arr;
}

/** Unconditionally add item to end of string array
 *
 * @param arr   Null terminated array of strings, or NULL
 * @param item  String to add into array
 *
 * @return Updated string array
 */
gchar **
mce_strv_append(gchar **arr, const gchar *item)
{
    if( item ) {
	gsize len = mce_strv_length(arr);

	arr = g_realloc(arr, (len + 2) * sizeof *arr);

	arr[len + 0] = g_strdup(item);
	arr[len + 1] = NULL;
    }

    return arr;
}

/** If item is not already in string array, add it to end of array
 *
 * @param arr   Null terminated array of strings, or NULL
 * @param item  String to add into array
 *
 * @return Updated string array
 */
gchar **
mce_strv_add(gchar **arr, const gchar *item)
{
    return mce_strv_contains(arr, item) ? arr : mce_strv_append(arr, item);
}
