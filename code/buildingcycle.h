/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The healthy loop sets the period even when the damaged art has a different frame count.
constexpr int Building_Cycle_Frame(unsigned elapsed, int delay, int length, int first, int end, int fallback)
{
	if (delay <= 0 || length <= 0 || first < 0 || end <= first) {
		return fallback;
	}
	unsigned phase = elapsed / delay % length;
	return first + int(static_cast<unsigned long long>(phase) * (end - first) / length);
}


// Buildings never idle. The zero countdown saves its start frame and still contributes zero to the CRC.
template<typename Building, typename List>
void Join_Building_Cycle(Building & building, List const & buildings, bool loading)
{
	if (!loading) {
		building.IdleTimer = 0;
	}
	for (int i = 0; i < buildings.Count(); ++i) {
		Building const * other = buildings[i];
		if (other == &building) {
			if (loading) break;
			continue;
		}
		if (other->IsActive && !other->IsInLimbo && other->House == building.House && other->Class == building.Class) {
			building.IdleTimer = other->IdleTimer;
			break;
		}
	}
}
