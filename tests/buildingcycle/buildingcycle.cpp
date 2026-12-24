/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "buildingcycle.h"
#include "ftimer.h"
#include "timer.h"

#include "doctest/doctest.h"

#include <vector>

int Frame = 0;

namespace {
struct Building {
	int House;
	int Class;
	bool IsActive = true;
	bool IsInLimbo = false;
	CDTimerClass<FrameTimerClass> IdleTimer;

	int Origin() const
	{
		BasicTimerClass<FrameTimerClass> const & clock = IdleTimer;
		return Frame - clock.Value();
	}
};

struct List : std::vector<Building *> {
	int Count() const { return int(size()); }
};
}


TEST_CASE("Only the same owner and type inherit the first placement")
{
	Building plant{1, 1}, post{1, 2}, ally{2, 1}, second{1, 1}, third{1, 1};
	List buildings;
	for (auto * item : {&plant, &post, &ally, &second}) {
		Frame += 7;
		buildings.push_back(item);
		Join_Building_Cycle(*item, buildings, false);
	}
	CHECK(second.Origin() == plant.Origin());
	CHECK(second.Origin() != ally.Origin());
	CHECK(second.Origin() != post.Origin());
	plant.IsInLimbo = true;
	Frame += 17;
	buildings.push_back(&third);
	Join_Building_Cycle(third, buildings, false);
	CHECK(third.Origin() == second.Origin());
	CHECK(third.IdleTimer.Value() == 0);
	third.House = 2;
	Join_Building_Cycle(third, buildings, false);
	CHECK(third.Origin() == ally.Origin());
	second.IsActive = false;
	third.House = 1;
	Join_Building_Cycle(third, buildings, false);
	CHECK(third.Origin() == Frame);
}


TEST_CASE("Loading keeps the first surviving clock and reconciles older saves")
{
	Frame = 11;
	Building a{1, 1};
	Frame = 57;
	Building b{1, 1};
	List buildings;
	buildings.push_back(&a);
	buildings.push_back(&b);
	Frame = 100;
	Join_Building_Cycle(a, buildings, true);
	Join_Building_Cycle(b, buildings, true);
	CHECK(a.Origin() == 11);
	CHECK(b.Origin() == 11);
}


TEST_CASE("Damage and late turbine placement use elapsed time since plant placement")
{
	for (unsigned tick = 0; tick < 2000; ++tick) {
		int healthy = Building_Cycle_Frame(tick, 4, 8, 0, 8, 99);
		CHECK(Building_Cycle_Frame(tick, 4, 8, 9, 17, 0) == healthy + 9);
		CHECK(Building_Cycle_Frame(tick, 4, 11, 12, 23, 0) == int(tick / 4 % 11) + 12);
		if (tick >= 73) {
			CHECK(Building_Cycle_Frame(tick, 4, 12, 0, 12, 0) == int(tick / 4 % 12));
		}
	}
	CHECK(Building_Cycle_Frame(28, 4, 8, 10, 14, 0) == 13);
	CHECK(Building_Cycle_Frame(28, 0, 8, 10, 14, 2) == 2);
	CHECK(Building_Cycle_Frame(28, 4, 8, 10, 10, 3) == 3);
}
