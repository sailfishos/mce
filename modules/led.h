/**
 * @file led.h
 * Headers for the LED module
 * <p>
 * Copyright (c) 2006 - 2010 Nokia Corporation and/or its subsidiary(-ies).
 * Copyright (c) 2013 - 2019 Jolla Ltd.
 * Copyright (c) 2026 Jolla Mobile Ltd
 * <p>
 * @author David Weinehall <david.weinehall@nokia.com>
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
#ifndef LED_H_
# define LED_H_

/* ========================================================================= *
 * Configuration
 * ========================================================================= */

/** Name of LED configuration group */
# define MCE_CONF_LED_GROUP                      "LED"

/** Name of configuration key for the list of required LED patterns */
# define MCE_CONF_LED_PATTERNS_REQUIRED          "LEDPatternsRequired"

/** Name of configuration key for the list of disabled LED patterns */
# define MCE_CONF_LED_PATTERNS_DISABLED          "LEDPatternsDisabled"

/** Name of configuration key for the list of LED Pattern combination-rules */
# define MCE_CONF_LED_COMBINATION_RULES          "CombinationRules"

/** Name of LED RGB pattern configuration group for libhybris */
# define MCE_CONF_LED_PATTERN_HYBRIS_GROUP       "LEDPatternHybris"

/** Name of LED RGB pattern breathing configuration group */
# define MCE_CONF_LED_PATTERN_BREATHING_GROUP    "LEDPatternBreathingOverride"

/** Name of AW91XXX pattern bytecode configuration group */
# define MCE_CONF_LED_PATTERN_AW91XXX_GROUP      "LEDPatternAW91XXX"

/** Name prefix for led pattern groups */
# define MCE_CONF_LED_PATTERN_GROUP_PREFIX       "Pattern"

/** Priority (0 - highest, 255 - lowest) */
#define MCE_CONF_LED_PATTERN_PRIORITY            "Priority"

/** ScreenOn policy
 *
 *  0 only show pattern when the display is off
 *  1 show pattern even when the display is on
 *  2 only show pattern when the display is off, including acting dead
 *  3 show pattern even when the display is on, including acting dead
 *  4 only show pattern if the display is off, or if in acting dead
 *  5 always show pattern, even if LED disabled
 *  6 Like 0, but automatically disable after display on
 *  7 show pattern even when the display is dim
 */
#define MCE_CONF_LED_PATTERN_SCREEN_ON           "ScreenOn"

/** Timeout in seconds before pattern is disabled, 0 for infinite */
#define MCE_CONF_LED_PATTERN_TIMEOUT             "Timeout"

/** OnPeriod in milliseconds */
#define MCE_CONF_LED_PATTERN_ON_PERIOD           "OnPeriod"

/** OffPeriod in milliseconds */
#define MCE_CONF_LED_PATTERN_OFF_PERIOD          "OffPeriod"

/** RGB24 color as hexadecimal number */
#define MCE_CONF_LED_PATTERN_RGB24               "RGB24"

/** Whether pattern is allowed to block suspend [boolean] */
#define MCE_CONF_LED_PATTERN_BREATHING_OVERRIDE  "BreathingOverride"

/** AW91XXX specific LED pattern bytecode [string] */
#define MCE_CONF_LED_PATTERN_AW91XXX_BYTECODE    "ByteCodeAW91XXX"

/* ========================================================================= *
 * Settings
 * ========================================================================= */

/** Prefix for led setting keys */
# define MCE_SETTING_LED_PATH                    "/system/osso/dsm/leds"

/** Whether sw based led breathing is enabled */
# define MCE_SETTING_LED_SW_BREATH_ENABLED       MCE_SETTING_LED_PATH"/sw_breath_enabled"
# define MCE_DEFAULT_LED_SW_BREATH_ENABLED       true

/** Mimimum battery level to allow led breathing without charger */
# define MCE_SETTING_LED_SW_BREATH_BATTERY_LIMIT MCE_SETTING_LED_PATH"/sw_breath_battery_limit"
# define MCE_DEFAULT_LED_SW_BREATH_BATTERY_LIMIT 101

/** LED brightness filtering mode */
# define MCE_SETTING_LED_ALS_AUTOBRIGHTNESS      MCE_SETTING_LED_PATH "/als_autobrightness"
# define MCE_DEFAULT_LED_ALS_AUTOBRIGHTNESS      true

/** Default value for LED pattern enabled settings
 *
 * Note: Keynames are dynamically constructed from MCE_SETTING_LED_PATH
 *       prefix and led pattern name.
 */
# define MCE_DEFAULT_LED_PATTERN_ENABLED         true

/* ========================================================================= *
 * HW Constants
 * ========================================================================= */

/** Maximum libhybris led brightness */
# define MAXIMUM_HYBRIS_LED_BRIGHTNESS           100     /* % */

#endif /* LED_H_ */
