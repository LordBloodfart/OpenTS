/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <bitset>

// Local visual timing only. Extra flares never consume the simulation's random stream.
struct RefineryStacks {
	static constexpr int PuffInterval = 6;
	static constexpr int PuffLifetime = 48;

	unsigned Seed;
	int NextFlare;
	bool Docked = false;
	int DockStart = -1;
	int FlameAge = -1;
	int LastUpdate = -1;
	std::bitset<PuffLifetime> Puffs;
	int SmokeType = -1;

	int Pause()
	{
		Seed = 1664525u * Seed + 1013904223u;
		return 10 + int((Seed >> 8) % 291);
	}

	RefineryStacks(unsigned seed, int now) : Seed(seed), NextFlare(now + Pause()) {}

	void Update(int now, bool unloading, int period)
	{
		if (now >= NextFlare + period) {
			NextFlare = now + Pause();
		}
		// Once lit, the main flare owns the stack until its last frame has played.
		if (FlameAge >= 0 && ++FlameAge >= period) {
			FlameAge = -1;
		}
		if (unloading && FlameAge < 0 && period > 0) {
			FlameAge = 0;
		}
		// Each bit follows one puff through its lifetime, even across a new docking.
		Puffs <<= now - LastUpdate;
		LastUpdate = now;
		if (unloading) {
			if (!Docked) {
				DockStart = now;
			}
			Puffs[0] = (now - DockStart) % PuffInterval == 0;
		}
		Docked = unloading;
	}

	bool Emits(int tick) const
	{
		int age = LastUpdate - tick;
		return age >= 0 && age < PuffLifetime && Puffs[age];
	}
};
