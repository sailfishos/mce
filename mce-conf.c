/**
 * @file mce-conf.c
 * Configuration option handling for MCE
 * <p>
 * Copyright (c) 2006 - 2009 Nokia Corporation and/or its subsidiary(-ies).
 * Copyright (c) 2013 - 2019 Jolla Ltd.
 * Copyright (c) 2026 Jolla Mobile Ltd
 * <p>
 * @author David Weinehall <david.weinehall@nokia.com>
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

#include "mce-conf.h"

#include "mce.h"
#include "mce-log.h"
#include "mce-lib.h"
#include "modules/led.h"

#include <glob.h>

/** Pointer to the keyfile structure where config values are read from */
static GKeyFile *mce_conf_cached_keyfile = NULL;

/** Internal helper for insuring valid keyfile pointer is available
 *
 * @returns non-null keyfile pointer, or aborts
 */
static GKeyFile *mce_conf_get_keyfile(void)
{
	if( !mce_conf_cached_keyfile ) {
		/* Earlier it was possible to have mce running with NULL
		 * keyfile. Now the only reasons that might happen are:
		 *   1) mce_conf_init() was not called yet
		 *   2) mce_conf_init() has failed
		 *   3) mce_conf_exit() has already been called
		 * i.e. critical logic errors somewhere */
		mce_log(LL_CRIT, "mce config subsystem used without "
			"properly initializing it");
		mce_abort();
	}
	return mce_conf_cached_keyfile;
}

/** Check if configuration group is available
 *
 * @param group The configuration group
 *
 * @return TRUE if group is available, FALSE otherwise
 */
gboolean mce_conf_has_group(const gchar *group)
{
	GKeyFile *keyfile = mce_conf_get_keyfile();
	return g_key_file_has_group(keyfile, group);
}

/** Check if configuration key is available
 *
 * @param group The configuration group
 * @param key The configuration key
 *
 * @return TRUE if key is available, FALSE otherwise
 */
gboolean mce_conf_has_key(const gchar *group, const gchar *key)
{
	GKeyFile *keyfile = mce_conf_get_keyfile();
	GError *error = NULL;
	gboolean res = g_key_file_has_key(keyfile, group, key, &error);
	g_clear_error(&error);
	return res;
}

/**
 * Get a boolean configuration value
 *
 * @param group The configuration group to get the value from
 * @param key The configuration key to get the value of
 * @param defaultval The default value to use if the key isn't set
 * @return The configuration value on success, the default value on failure
 */
gboolean mce_conf_get_bool(const gchar *group, const gchar *key,
			   const gboolean defaultval)
{
	gboolean tmp = FALSE;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_boolean(keyfile, group, key, &error);

	if (error != NULL) {
		mce_log(LL_DEBUG,
			"Could not get config key %s/%s; %s; "
			"defaulting to `%d'",
			group, key, error->message, defaultval);
		tmp = defaultval;
	}

	g_clear_error(&error);

	return tmp;
}

/**
 * Get an integer configuration value
 *
 * @param group The configuration group to get the value from
 * @param key The configuration key to get the value of
 * @param defaultval The default value to use if the key isn't set
 * @return The configuration value on success, the default value on failure
 */
gint mce_conf_get_int(const gchar *group, const gchar *key,
		      const gint defaultval)
{
	gint tmp = -1;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_integer(keyfile, group, key, &error);

	if (error != NULL) {
		mce_log(LL_DEBUG,
			"Could not get config key %s/%s; %s; "
			"defaulting to `%d'",
			group, key, error->message, defaultval);
		tmp = defaultval;
	}

	g_clear_error(&error);

	return tmp;
}

/**
 * Get an integer list configuration value
 *
 * @param group The configuration group to get the value from
 * @param key The configuration key to get the value of
 * @param length The length of the list, or NULL if not needed
 * @return The configuration value on success, NULL on failure
 */
gint *mce_conf_get_int_list(const gchar *group, const gchar *key,
			    gsize *length)
{
	gint *tmp = NULL;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_integer_list(keyfile, group, key,
					  length, &error);

	if (error != NULL) {
		mce_log(LL_DEBUG,
			"Could not get config key %s/%s; %s",
			group, key, error->message);
		if( length )
			*length = 0;
	}

	g_clear_error(&error);

	return tmp;
}

/**
 * Get a string configuration value
 *
 * @param group The configuration group to get the value from
 * @param key The configuration key to get the value of
 * @param defaultval The default value to use if the key isn't set
 * @return The configuration value on success, the default value on failure
 */
gchar *mce_conf_get_string(const gchar *group, const gchar *key,
			   const gchar *defaultval)
{
	gchar *tmp = NULL;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_string(keyfile, group, key, &error);

	if (error != NULL) {
		mce_log(LL_DEBUG,
			"Could not get config key %s/%s; %s; %s%s%s",
			group, key, error->message,
			defaultval ? "defaulting to `" : "no default set",
			defaultval ? defaultval : "",
			defaultval ? "'" : "");

		if (defaultval != NULL)
			tmp = g_strdup(defaultval);
	}

	g_clear_error(&error);

	return tmp;
}

/**
 * Get a string list configuration value
 *
 * @param group The configuration group to get the value from
 * @param key The configuration key to get the value of
 * @param length The length of the list, or NULL if not needed
 * @return The configuration value on success, NULL on failure
 */
gchar **mce_conf_get_string_list(const gchar *group, const gchar *key,
				 gsize *length)
{
	gchar **tmp = NULL;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_string_list(keyfile, group, key,
					 length, &error);

	if (error != NULL) {
		mce_log(LL_DEBUG,
			"Could not get config key %s/%s; %s",
			group, key, error->message);
		if( length )
			*length = 0;
	}

	g_clear_error(&error);

	return tmp;
}

/**
 * Get a double configuration value
 *
 * @param group       The configuration group to get the value from
 * @param key         The configuration key to get the value of
 * @param defaultval  The default value to use if the key isn't set
 *
 * @return The configuration value on success, the default value on failure
 */
double mce_conf_get_double(const gchar *group, const gchar *key, double defaultval)
{
	GError   *error   = NULL;
	double    value   = g_key_file_get_double(mce_conf_get_keyfile(), group, key, &error);

	if( error ) {
		mce_log(LL_DEBUG, "Could not get config key %s/%s; %s; defaulting to `%g'",
			group, key, error->message, defaultval);
		value = defaultval;
	}

	g_clear_error(&error);

	return value;
}

/**
 * Get a float configuration value
 *
 * @param group       The configuration group to get the value from
 * @param key         The configuration key to get the value of
 * @param defaultval  The default value to use if the key isn't set
 *
 * @return The configuration value on success, the default value on failure
 */
float mce_conf_get_float(const gchar *group, const gchar *key, float defaultval)
{
	return (float)mce_conf_get_double(group, key, defaultval);
}

gchar **mce_conf_get_keys(const gchar *group, gsize *length)
{
	gchar **tmp = NULL;
	GError *error = NULL;

	GKeyFile *keyfile = mce_conf_get_keyfile();

	tmp = g_key_file_get_keys(keyfile, group, length, &error);

	if (error != NULL) {
		mce_log(LL_WARN,
			"Could not get config keys %s; %s",
			group, error->message);
		if( length )
			*length = 0;
	}

	g_clear_error(&error);

	return tmp;
}

/** Modify key value list based on value list from another keyfile
 *
 * @param old  Previous value
 * @param val  Value modifiers
 *
 * @return modified value to use
 */
static gchar *mce_conf_modify_value(const char *old, const char *val)
{
	gchar  *use    = NULL;
	gchar **values = mce_strv_new(old);
	gchar **params = mce_strv_new(val);

	params = mce_strv_remove(params, "");

	for( size_t i = 0; params[i]; ++i ) {
		const gchar *item = params[i];
		switch( *item ) {
		case '=':
			values = mce_strv_clear(values);
			values = mce_strv_append(values, item + 1);
			break;
		case '-':
			values = mce_strv_remove(values, item + 1);
			break;
		case '+':
			values = mce_strv_add(values, item + 1);
			break;
		default:
			values = mce_strv_append(values, item);
			break;
		}
	}

	values = mce_strv_remove(values, "");

	use = mce_strv_to_string(values);

	mce_strv_free(params);
	mce_strv_free(values);

	return use;
}

/** Override key value list based on values from another keyfile
 *
 * @param old  Previous value
 * @param val  Override value
 *
 * @return modified value to use
 */
static gchar *mce_conf_override_value(const char *old, const char *val)
{
	// This is just to conform with pattern
	(void)old;
	return g_strdup(val);
}

/** Augment key value with data from another file
 *
 * @param old  Previous value
 * @param val  Values to append
 *
 * @return modified value to use
 */
static gchar *mce_conf_append_value(const char *old, const char *val)
{
	gchar  *use    = NULL;
	gchar **values = mce_strv_new(old);
	gchar **params = mce_strv_new(val);

	params = mce_strv_remove(params, "");

	for( size_t i = 0; params[i]; ++i )
		values = mce_strv_append(values, params[i]);

	values = mce_strv_remove(values, "");

	use = mce_strv_to_string(values);

	mce_strv_free(params);
	mce_strv_free(values);

	return use;
}

/** Predicate for: setting is subject to legacy auto-append rules
 *
 * @param grp  Group name
 * @param key  Key name
 *
 * @return true if auto-append applies, false otherwise
 */
static bool mce_conf_key_is_auto_append(const char *grp, const char *key)
{
	/* groups/keys to append instead of overriding */
	static const struct {
		const gchar *grp;
		const gchar *key; // NULL == every key in the group
	} lut[] = {
		{
			.grp = "evdev",
		},
		{
			.grp = "modules/display",
		},
		{
			.grp = MCE_CONF_LED_GROUP,
			.key = MCE_CONF_LED_PATTERNS_REQUIRED,
		},
		{
			.grp = MCE_CONF_LED_GROUP,
			.key = MCE_CONF_LED_PATTERNS_DISABLED,
		},
		{
			.grp = NULL,
		}
	};

	for( size_t i = 0; lut[i].grp; ++i ) {
		if( strcmp(lut[i].grp, grp) )
			continue;
		if( lut[i].key && strcmp(lut[i].key, key) )
			continue;
		return true;
	}
	return false;
}

/** Merge value from one keyfile to another
 *
 * Existing values will be overridden, except for values
 * in group [evdev] that are appended to existing data.
 *
 * @param dest keyfile to modify
 * @param srce keyfile to merge from
 * @param grp  value group to merge
 * @param key  value key to merge
 */
static void mce_conf_merge_key(GKeyFile *dest, GKeyFile *srce,
			       const char *grp, const char *key)
{
	static const char modify[] = "@modify;";

	gchar *old = g_key_file_get_value(dest, grp, key, NULL);
	gchar *val = g_key_file_get_value(srce, grp, key, 0);
	gchar *use = NULL;

	if( val ) {
		if( g_str_has_prefix(val, modify) )
			use = mce_conf_modify_value(old, val + sizeof modify - 1);
		else if( mce_conf_key_is_auto_append(grp, key) )
			use = mce_conf_append_value(old, val);
		else
			use = mce_conf_override_value(old, val);

		if( g_strcmp0(old, use) ) {
			mce_log(LL_NOTICE, "[%s] %s := %s", grp, key, use);
			g_key_file_set_value(dest, grp, key, use);
		}
	}

	g_free(use);
	g_free(val);
	g_free(old);

}

/** Merge group of values from one keyfile to another
 *
 * @param dest keyfile to modify
 * @param srce keyfile to merge from
 * @param grp  value group to merge
 */
static void mce_conf_merge_group(GKeyFile *dest, GKeyFile *srce,
				 const char *grp)
{
	gchar **key = g_key_file_get_keys(srce, grp, 0, 0);
	if( key ) {
		for( size_t k = 0; key[k]; ++k )
			mce_conf_merge_key(dest, srce, grp, key[k]);
		g_strfreev(key);
	}
}

/** Merge all groups and values from one keyfile to another
 *
 * @param dest keyfile to modify
 * @param srce keyfile to merge from
 */
static void mce_conf_merge_file(GKeyFile *dest, GKeyFile *srce)
{
	gchar **grp = g_key_file_get_groups(srce, 0);

	if( grp ) {
		for( size_t g = 0; grp[g]; ++g )
			mce_conf_merge_group(dest, srce, grp[g]);
		g_strfreev(grp);
	}
}

/** Callback function for logging errors within glob()
 *
 * @param path path to file/dir where error occurred
 * @param err  errno that occurred
 *
 * @return 0 (= do not stop glob)
 */
static int mce_conf_glob_error_cb(const char *path, int err)
{
	mce_log(LL_WARN, "%s: glob: %s", path, g_strerror(err));
	return 0;
}

/* Property names used for array of values in [LEDPatternHybris] section */
static const char * const hybris_led_property_names[] = {
	MCE_CONF_LED_PATTERN_PRIORITY,
	MCE_CONF_LED_PATTERN_SCREEN_ON,
	MCE_CONF_LED_PATTERN_TIMEOUT,
	MCE_CONF_LED_PATTERN_ON_PERIOD,
	MCE_CONF_LED_PATTERN_OFF_PERIOD,
	MCE_CONF_LED_PATTERN_RGB24,
	NULL
};

/* Property names used for values in special sections */
static const struct {
	const char *key;   // Property name in new config
	const char *group; // Group name in old config
} hybris_led_property_mapping[] = {
	{ MCE_CONF_LED_PATTERN_BREATHING_OVERRIDE, MCE_CONF_LED_PATTERN_BREATHING_GROUP },
	{ MCE_CONF_LED_PATTERN_AW91XXX_BYTECODE,   MCE_CONF_LED_PATTERN_AW91XXX_GROUP   },
};

/** Check if name matches requirements for led pattern name
 *
 * @param name  String to check
 *
 * @return true if name is valid led pattern name, false otherwise
 */
static bool mce_conf_is_led_pattern_name(const char *name)
{
	return name && g_str_has_prefix(name, MCE_CONF_LED_PATTERN_GROUP_PREFIX);
}

/** Migrate value from one keyfile object to another
 *
 * @param dst_ini  Destination keyfile object
 * @param dst_grp  Destination group name
 * @param dst_key  Destination key name
 * @param src_ini  Source keyfile object
 * @param src_grp  Source group name
 * @param src_key  Source key name
 */
static void mce_conf_migrate_value(GKeyFile *dst_ini, const char *dst_grp, const char *dst_key,
				   GKeyFile *src_ini, const char *src_grp, const char *src_key)
{
	gchar *new_value = g_key_file_get_string(src_ini, src_grp, src_key, NULL);
	if( new_value ) {
		if( mce_log_p(LL_DEBUG) ) {
			gchar *old_value = g_key_file_get_string(dst_ini, dst_grp, dst_key, NULL);
			if( old_value && g_strcmp0(old_value, new_value) )
				mce_log(LL_DEBUG, "[%s] %s: %s -> %s", dst_grp, dst_key, old_value, new_value);
			g_free(old_value);
		}

		g_key_file_set_string(dst_ini, dst_grp, dst_key, new_value);
		g_free(new_value);
	}
}

/** Migrate LED pattern properties from array of values / pattern in [LEDPatternHybris]
 *
 * @param work  Keyfile object to migrate to
 * @param ini   Keyfile object to migrate from
 */
static void mce_conf_import_hybris_led_section(GKeyFile *work, GKeyFile *ini)
{
	const char *group = MCE_CONF_LED_PATTERN_HYBRIS_GROUP;

	gsize   pattern_cnt = 0;
	gchar **pattern_arr = g_key_file_get_keys(ini, group, &pattern_cnt, NULL);

	for( gsize p = 0; p < pattern_cnt; ++p ) {
		const gchar *pattern = pattern_arr[p];

		if( !mce_conf_is_led_pattern_name(pattern) ) {
		    mce_log(LL_WARN, "[%s] %s: invalid LED pattern name", group, pattern);
		    g_key_file_remove_key(ini, group, pattern, NULL);
		    continue;
		}

		gsize   value_cnt = 0;
		gchar **value_arr = g_key_file_get_string_list(ini, group, pattern, &value_cnt, NULL);

		for( gsize v = 0; v < value_cnt && hybris_led_property_names[v]; ++v )
			g_key_file_set_string(work, pattern, hybris_led_property_names[v], value_arr[v]);

		// Normalize original value to avoid diagnostic noise from false positive changes
		g_key_file_set_string_list(ini, group, pattern, (const gchar * const *)value_arr, value_cnt);

		g_strfreev(value_arr);
	}

	g_strfreev(pattern_arr);
}

/** Migrate LED pattern properties from array of value / pattern in special groups
 *
 * @param work  Keyfile object to migrate to
 * @param ini   Keyfile object to migrate from
 */
static void mce_conf_import_hybris_led_values(GKeyFile *work, GKeyFile *ini)
{
	for( gsize j = 0; j < G_N_ELEMENTS(hybris_led_property_mapping); ++j ) {
		const gchar *key   = hybris_led_property_mapping[j].key;
		const gchar *group = hybris_led_property_mapping[j].group;

		gsize   pattern_cnt = 0;
		gchar **pattern_arr = g_key_file_get_keys(ini, group, &pattern_cnt, NULL);

		for( gsize p = 0; p < pattern_cnt; ++p ) {
		    const gchar *pattern = pattern_arr[p];

		    if( !mce_conf_is_led_pattern_name(pattern) ) {
			mce_log(LL_WARN, "[%s] %s: invalid LED pattern name", group, pattern);
			g_key_file_remove_key(ini, group, pattern, NULL);
			continue;
		    }

		    mce_conf_migrate_value(work, pattern, key, ini, group, pattern);
		}

		g_strfreev(pattern_arr);
	}
}

/** Migrate older "hybris" format LED pattern configuration data
 *
 * @param work  Keyfile object to migrate to
 * @param ini   Keyfile object to migrate from
 */
static void mce_conf_import_hybris_led_properties(GKeyFile *work, GKeyFile *ini)
{
	mce_conf_import_hybris_led_section(work, ini);
	mce_conf_import_hybris_led_values(work, ini);
}

/** Import LED pattern properties in group / pattern format
 *
 * @param work  Keyfile object to import to
 * @param ini   Keyfile object to import from
 */
static void mce_conf_import_led_properties(GKeyFile *work, GKeyFile *ini)
{
	gsize   group_cnt = 0;
	gchar **group_arr = g_key_file_get_groups(ini, &group_cnt);

	for( size_t g = 0; group_arr && group_arr[g]; ++g ) {
		const gchar *group = group_arr[g];

		if( !mce_conf_is_led_pattern_name(group) )
			continue;

		gsize   key_cnt = 0;
		gchar **key_arr = g_key_file_get_keys(ini, group, &key_cnt, NULL);

		for( gsize k = 0; k < key_cnt; ++k )
			mce_conf_migrate_value(work, group, key_arr[k], ini, group, key_arr[k]);

		g_strfreev(key_arr);
	}
	g_strfreev(group_arr);
}

/** Update older "hybris" format LED pattern configuration data
 *
 * @param work  Keyfile object to update
 */
static void mce_conf_update_hybris_led_properties(GKeyFile *work)
{
	gsize   group_cnt = 0;
	gchar **groups  = g_key_file_get_groups(work, &group_cnt);

	for( size_t g = 0; g < group_cnt; ++g ) {
		const gchar *pattern = groups[g];

		if( !mce_conf_is_led_pattern_name(pattern) )
			continue;

		for( gsize j = 0; j < G_N_ELEMENTS(hybris_led_property_mapping); ++j ) {
			const gchar *key   = hybris_led_property_mapping[j].key;
			const gchar *group = hybris_led_property_mapping[j].group;

			mce_conf_migrate_value(work, group, pattern, work, pattern, key);
		}

		gchar *value_arr[G_N_ELEMENTS(hybris_led_property_names)] = {};

		gsize value_cnt = 0;
		for( gsize v = 0; hybris_led_property_names[v]; ++v ) {
			gchar *value = g_key_file_get_string(work, pattern, hybris_led_property_names[v], NULL);

			value_arr[value_cnt++] = value ?: g_strdup("");
		}
		value_arr[value_cnt] = NULL;

		g_key_file_set_string_list(work, MCE_CONF_LED_PATTERN_HYBRIS_GROUP, pattern,
					   (const gchar * const *)value_arr, value_cnt);

		for( gsize v = 0; v < value_cnt; ++v )
			g_free(value_arr[v]);
	}

	g_strfreev(groups);
}

/** Combine old and new style led pattern configuration data
 *
 * As an example
 *
 * Base configuration in old format:
 *
 *   [LEDPatternHybris]
 *   PatternPowerOn=10;3;0;500;500;ff0000
 *
 *   [LEDPatternBreathingOverride]
 *   PatternPowerOn=true
 *
 * And override in new format:
 *
 *   [PatternPowerOn]
 *   Priority=7
 *   BreathingOverride=false
 *
 * Gets combined into:
 *
 *   [PatternPowerOn]
 *   Priority=7
 *   ScreenOn=3
 *   Timeout=0
 *   OnPeriod=500
 *   OffPeriod=500
 *   RGB24=ff0000
 *   BreathingOverride=false
 *
 * And converted back to old format too:
 *
 *   [LEDPatternHybris]
 *   PatternPowerOn=7;3;0;500;500;ff0000
 *
 *   [LEDPatternBreathingOverride]
 *   PatternPowerOn=false
 *
 * So that we have more degrees of freedom when writing configuration
 * files without requiring changes to code that is using these values.
 *
 * @param ini  Keyfile object
 */
static void mce_conf_migrate_led_patterns(GKeyFile *ini)
{

	GKeyFile *work = g_key_file_new();

	// Initialize from old-style properties
	mce_conf_import_hybris_led_properties(work, ini);

	// Override using new-style properties
	mce_conf_import_led_properties(work, ini);

	// Make the result old-style compliant
	// (so that code using these does not need to be changed)
	mce_conf_update_hybris_led_properties(work);

	// And copy back to actual data set
	gsize   group_cnt = 0;
	gchar **group_arr = g_key_file_get_groups(work, &group_cnt);

	for( size_t g = 0; g < group_cnt; ++g ) {
		const gchar  *group = group_arr[g];

		gsize   key_cnt = 0;
		gchar **key_arr = g_key_file_get_keys(work, group, &key_cnt, NULL);

		for( gsize k = 0; k < key_cnt; ++k )
			mce_conf_migrate_value(ini, group, key_arr[k], work, group, key_arr[k]);

		g_strfreev(key_arr);
	}

	g_strfreev(group_arr);

	g_key_file_free(work);
}

/** Process config data from /etc/mce/mce.d/xxx.ini files
 */
static GKeyFile *mce_conf_read_ini_files(void)
{
	static const char pattern[] = MCE_CONF_DIR"/[0-9][0-9]*.ini";

	GKeyFile *ini = g_key_file_new();
	glob_t    gb  = {};

	if( glob(pattern, 0, mce_conf_glob_error_cb, &gb) != 0 ) {
		mce_log(LL_WARN, "no mce configuration ini-files found");
		goto EXIT;
	}

	for( size_t i = 0; i < gb.gl_pathc; ++i ) {
		const char *path = gb.gl_pathv[i];
		GError     *err  = 0;
		GKeyFile   *tmp  = g_key_file_new();

		if( !g_key_file_load_from_file(tmp, path, 0, &err) ) {
			mce_log(LL_WARN, "%s: can't load: %s", path,
				err->message ?: "unknown");
		}
		else {
			mce_log(LL_NOTICE, "processing %s ...", path);
			mce_conf_merge_file(ini, tmp);
		}
		g_clear_error(&err);
		g_key_file_free(tmp);
	}

	mce_conf_migrate_led_patterns(ini);

EXIT:
	globfree(&gb);

	return ini;
}

/* XXX:
 * We should probably use
 * /dev/input/keypad
 * /dev/input/gpio-keys
 * /dev/input/pwrbutton
 * /dev/input/ts
 * and add whitelist entries for misc devices instead
 */

/**
 * List of drivers that provide touchscreen events
 * XXX: If this is made case insensitive,
 *      we could search for "* touchscreen" instead
 */
static const gchar *const mce_conf_builtin_touch_devices[] = {
	/** Input layer name for the Atmel mXT touchscreen */
	"Atmel mXT Touchscreen",

	/** Input layer name for the Atmel QT602240 touchscreen */
	"Atmel QT602240 Touchscreen",

	/** TSC2005 touchscreen */
	"TSC2005 touchscreen",

	/** TSC2301 touchscreen */
	"TSC2301 touchscreen",

	/** ADS784x touchscreen */
	"ADS784x touchscreen",

	/** No more entries */
	NULL
};

/**
 * List of drivers that provide keyboard events
 */
static const gchar *const mce_conf_builtin_keybd_devices[] = {
	/** Input layer name for the TWL4030 keyboard/keypad */
	"TWL4030 Keypad",

	/** Legacy input layer name for the TWL4030 keyboard/keypad */
	"omap_twl4030keypad",

	/** Generic input layer name for keyboard/keypad */
	"Internal keyboard",

	/** Input layer name for the LM8323 keypad */
	"LM8323 keypad",

	/** Generic input layer name for keypad */
	"Internal keypad",

	/** Input layer name for the TSC2301 keypad */
	"TSC2301 keypad",

	/** Legacy generic input layer name for keypad */
	"omap-keypad",

	/** Input layer name for standard PC keyboards */
	"AT Translated Set 2 keyboard",

	/** Input layer name for the power button in various MeeGo devices */
	"msic_power_btn",

	/** Input layer name for the TWL4030 power button */
	"twl4030_pwrbutton",

	/** Input layer name for the Triton 2 power button */
	"triton2-pwrbutton",

	/** Input layer name for the Retu powerbutton */
	"retu-pwrbutton",

	/** Input layer name for the PC Power button */
	"Power Button",

	/** Input layer name for the PC Sleep button */
	"Sleep Button",

	/** Input layer name for the Thinkpad extra buttons */
	"Thinkpad Extra Buttons",

	/** Input layer name for ACPI virtual keyboard */
	"ACPI Virtual Keyboard Device",

	/** Input layer name for GPIO-keys */
	"gpio-keys",

	/** Input layer name for DFL-61/TWL4030 jack sense */
	"dfl61-twl4030 Jack",

	/** Legacy input layer name for TWL4030 jack sense */
	"rx71-twl4030 Jack",

	/** Input layer name for PC Lid switch */
	"Lid Switch",

	/** No more entries */
	NULL
};

/**
 * List of drivers that we should not monitor
 */
static const gchar *const mce_conf_builtin_blacklisted_devices[] = {
	/** Input layer name for the AMI305 magnetometer */
	"ami305 magnetometer",

	/** Input layer name for the ST LIS3LV02DL accelerometer */
	"ST LIS3LV02DL Accelerometer",

	/** Input layer name for the ST LIS302DL accelerometer */
	"ST LIS302DL Accelerometer",

	/** Input layer name for the TWL4030 vibrator */
	"twl4030:vibrator",

	/** Input layer name for AV accessory */
	"AV Accessory",

	/** Input layer name for the video bus */
	"Video Bus",

	/** Input layer name for the PC speaker */
	"PC Speaker",

	/** Input layer name for the Intel HDA headphone */
	"HDA Intel Headphone",

	/** Input layer name for the Intel HDA microphone */
	"HDA Intel Mic",

	/** Input layer name for the UVC 17ef:4807 webcam in thinkpad X301 */
	"UVC Camera (17ef:4807)",

	/** Input layer name for the UVC 17ef:480c webcam in thinkpad X201si */
	"UVC Camera (17ef:480c)",

	/** No more entries */
	NULL
};

/** List of touchscreen event devices obtained from ini files */
static gchar **mce_conf_cached_touch_devices = NULL;

/** List of keyboard event devices obtained from ini files */
static gchar **mce_conf_cached_keybd_devices = NULL;

/** List of blacklisted event devices obtained from ini files */
static gchar **mce_conf_cached_blacklisted_devices = NULL;

/**
 * Init function for the mce-conf component
 *
 * @return TRUE on success, FALSE on failure
 */
gboolean mce_conf_init(void)
{
	gboolean status = FALSE;

	if( !(mce_conf_cached_keyfile = mce_conf_read_ini_files()) )
		goto EXIT;

	mce_conf_cached_touch_devices = g_key_file_get_string_list(mce_conf_cached_keyfile,
								   "evdev",
								   "touch",
								   0, 0);

	mce_conf_cached_keybd_devices = g_key_file_get_string_list(mce_conf_cached_keyfile,
								   "evdev",
								   "keybd",
								   0, 0);

	mce_conf_cached_blacklisted_devices = g_key_file_get_string_list(mce_conf_cached_keyfile,
									 "evdev",
									 "black",
									 0, 0);
	status = TRUE;

EXIT:
	return status;
}

/**
 * Exit function for the mce-conf component
 */
void mce_conf_exit(void)
{
	g_strfreev(mce_conf_cached_touch_devices), mce_conf_cached_touch_devices = NULL;
	g_strfreev(mce_conf_cached_keybd_devices), mce_conf_cached_keybd_devices = NULL;
	g_strfreev(mce_conf_cached_blacklisted_devices), mce_conf_cached_blacklisted_devices = NULL;

	if( mce_conf_cached_keyfile )
		g_key_file_free(mce_conf_cached_keyfile), mce_conf_cached_keyfile = NULL;

	return;
}

const gchar * const *mce_conf_get_touchscreen_event_drivers(void)
{
	return (const gchar*const*)mce_conf_cached_touch_devices ?: mce_conf_builtin_touch_devices;
}

const gchar * const *mce_conf_get_keyboard_event_drivers(void)
{
	return (const gchar*const*)mce_conf_cached_keybd_devices ?: mce_conf_builtin_keybd_devices;
}

const gchar * const *mce_conf_get_blacklisted_event_drivers(void)
{
	return (const gchar*const*)mce_conf_cached_blacklisted_devices ?: mce_conf_builtin_blacklisted_devices;
}
