/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "stimer.h"

namespace LaserTurret {
	constexpr int IdleTicks = 30 * TICKS_PER_SECOND;

	// One saved integer holds idle ticks, then closing progress. Negative values
	// count the ticks left to open, so a reversal continues at the current frame.
	constexpr bool Uses_Buildup(int state)
	{
		return state < 0 || state >= IdleTicks;
	}

	constexpr int Closed(int duration)
	{
		return duration > 0 ? IdleTicks + duration - 1 : 0;
	}

	constexpr int Advance(int state, bool target, int duration)
	{
		if (duration <= 0) return 0;
		if (state < 0) return state + 1;
		if (state < IdleTicks) return target ? 0 : state + 1;
		int closed = state - IdleTicks;
		if (target) return -closed - 1;
		return closed + 1 < duration ? state + 1 : state;
	}

	constexpr int Frame_Index(int state, int count, int rate)
	{
		int progress = state < 0 ? -state - 1 : state - IdleTicks;
		return count - 1 - progress / rate;
	}
}
