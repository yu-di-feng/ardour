/*
 * Copyright (C) 2026 Paul Davis <paul@linuxaudiosystems.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#ifndef _GTKMM2EXT_SCROLL_DIRECTION_H_
#define _GTKMM2EXT_SCROLL_DIRECTION_H_

#include <ydk/gdkevents.h>

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#endif

namespace Gtkmm2ext {

/* macOS "natural scrolling" inverts the physical wheel direction; detect
 * the system setting (default: on) so that a physical wheel-up can be
 * mapped to "parameter increase". */
inline bool
scroll_direction_inverted ()
{
#ifdef __APPLE__
	static int cached = -1;
	if (cached == -1) {
		CFPropertyListRef v = CFPreferencesCopyAppValue (CFSTR ("com.apple.swipescrolldirs"), kCFPreferencesAnyApplication);
		if (!v) {
			cached = 1;
		} else {
			if (CFGetTypeID (v) == CFBooleanGetTypeID ()) {
				cached = CFBooleanGetValue ((CFBooleanRef)v) ? 1 : 0;
			} else {
				int n = 0;
				CFNumberGetValue ((CFNumberRef)v, kCFNumberIntType, &n);
				cached = n ? 1 : 0;
			}
			CFRelease (v);
		}
	}
	return cached == 1;
#else
	return false;
#endif
}

/* True if the given GdkScrollDirection corresponds to a PHYSICAL upward
 * wheel motion.  With natural scrolling the system delivers DOWN for a
 * physical wheel-up (and LEFT for wheel-up combined with shift); with it
 * disabled UP/RIGHT are the physical-up directions. */
inline bool
scroll_direction_is_physical_up (GdkScrollDirection dir)
{
#ifdef __APPLE__
	if (scroll_direction_inverted ()) {
		return dir == GDK_SCROLL_DOWN || dir == GDK_SCROLL_LEFT;
	}
#endif
	return dir == GDK_SCROLL_UP || dir == GDK_SCROLL_RIGHT;
}

} /* end namespace Gtkmm2ext */

#endif /* _GTKMM2EXT_SCROLL_DIRECTION_H_ */
