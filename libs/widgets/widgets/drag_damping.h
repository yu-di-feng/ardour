/*
 * Copyright (C) 2026 Robin Gareus <robin@gareus.org>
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

#pragma once

#include <stdint.h>

#include <algorithm>
#include <cmath>

namespace ArdourWidgets {

/* Damping for pointer/touch drag driven controllers.
 *
 * - Progressive acceleration: sensitivity starts at StartScale of the
 *   nominal rate and ramps up to 100% over RampMs, allowing precise
 *   adjustment at the beginning of a drag.
 * - Rate limit: the change per event is capped so that fast pointer
 *   movements cannot exceed MaxRangePerSec of the full parameter range
 *   per second.
 *
 * The "change" passed to apply() is expected in interface units,
 * i.e. 1.0 corresponds to the full parameter range.
 */
class DragDamping {
public:
	DragDamping ()
		: _last_time (0)
		, _elapsed_ms (0)
		, _active (false)
	{}

	void start (uint32_t time)
	{
		_last_time = time;
		_elapsed_ms = 0;
		_active = true;
	}

	void stop () { _active = false; }
	bool active () const { return _active; }
	uint32_t elapsed_ms () const { return _elapsed_ms; }

	/* ramp-in multiplier [StartScale..1] for a given elapsed drag time */
	double ramp (double elapsed_ms) const
	{
		return std::min (1.0, StartScale + (1.0 - StartScale) * elapsed_ms / RampMs);
	}

	/* modify change in place: apply ramp-in and cap the change-rate */
	void apply (uint32_t time, double& change)
	{
		if (!_active) {
			return;
		}

		int32_t dt = (int32_t)(time - _last_time);
		dt = std::max ((int32_t)1, std::min ((int32_t)MaxDtMs, dt));
		_last_time = time;
		_elapsed_ms += dt;

		change *= Gain;
		change *= ramp (_elapsed_ms);

		double const cap = dt * (MaxRangePerSec / 1000.0);
		if (std::fabs (change) > cap) {
			change = (change < 0) ? -cap : cap;
		}
	}

private:
	enum {
		RampMs  = 2500, /* ramp-in duration, ms */
		MaxDtMs = 100,  /* clamp for inter-event time, ms */
	};
	static double constexpr StartScale     = 0.02; /* initial sensitivity */
	static double constexpr Gain           = 0.16; /* global sensitivity reduction */
	static double constexpr MaxRangePerSec = 0.04; /* full range per second */

	uint32_t _last_time;
	uint32_t _elapsed_ms;
	bool     _active;
};

} /* namespace */
