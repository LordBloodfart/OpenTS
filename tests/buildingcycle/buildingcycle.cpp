/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "buildingcycle.h"
#include "laserturret.h"
#include "refinerystacks.h"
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


TEST_CASE("Refinery stack timing follows unloading across multiple flare loops")
{
	RefineryStacks stacks(17, 0);
	CHECK_FALSE(stacks.Docked);
	CHECK_FALSE(stacks.Emits(0));
	int first = stacks.NextFlare;
	CHECK(first >= 10);
	CHECK(first <= 300);
	for (int tick = first; tick < first + 180; ++tick) {
		stacks.Update(tick, true, 60);
		CHECK(stacks.Docked);
		CHECK(stacks.DockStart == first);
		CHECK(stacks.Emits(tick) == ((tick - first) % 6 == 0));
		if (tick == first + 60) CHECK(stacks.NextFlare >= tick + 10);
	}
	stacks.Update(first + 180, false, 60);
	CHECK_FALSE(stacks.Docked);
	CHECK_FALSE(stacks.Emits(first + 180));
	CHECK(stacks.Emits(first + 174));
	stacks.Update(first + 240, true, 60);
	CHECK(stacks.DockStart == first + 240);
	CHECK(stacks.Emits(first + 240));
}


TEST_CASE("A main flare completes even if unloading ends or resumes mid-cycle")
{
	RefineryStacks stacks(3, 0);
	for (int tick = 0; tick < 180; ++tick) {
		bool unloading = tick < 65 || (tick >= 90 && tick < 122);
		stacks.Update(tick, unloading, 60);
		CHECK(stacks.FlameAge == tick % 60);
		CHECK(stacks.Docked == unloading);
		if (!unloading) CHECK_FALSE(stacks.Emits(tick));
	}
	stacks.Update(180, false, 60);
	CHECK(stacks.FlameAge == -1);
	stacks.Update(181, true, 60);
	CHECK(stacks.FlameAge == 0);
}


TEST_CASE("A new docking preserves smoke until each puff finishes")
{
	RefineryStacks stacks(4, 0);
	for (int tick = 0; tick <= 60; ++tick) {
		stacks.Update(tick, tick < 7 || tick == 10, 60);
		for (int birth : {0, 6, 10}) {
			CHECK(stacks.Emits(birth) == (tick >= birth && tick - birth < RefineryStacks::PuffLifetime));
		}
		CHECK_FALSE(stacks.Emits(12));
	}
	CHECK(stacks.Puffs.none());
}


TEST_CASE("A Nod laser closes after thirty idle seconds and holds frame zero")
{
	using namespace LaserTurret;
	int state = 0;
	for (int tick = 1; tick < 450; ++tick) {
		state = Advance(state, false, 42);
		CHECK_FALSE(Uses_Buildup(state));
	}
	CHECK(Advance(state, true, 42) == 0);
	for (int tick = 0; tick < 42; ++tick) {
		state = Advance(state, false, 42);
		CHECK(Uses_Buildup(state));
		CHECK(Frame_Index(state, 21, 2) == 20 - tick / 2);
		int reverse = Advance(state, true, 42);
		CHECK(Frame_Index(reverse, 21, 2) == Frame_Index(state, 21, 2));
	}
	CHECK(Advance(state, false, 42) == state);
	for (int tick = 0; tick < 42; ++tick) {
		state = Advance(state, true, 42);
		CHECK(Uses_Buildup(state));
		CHECK(Frame_Index(state, 21, 2) == tick / 2);
	}
	CHECK(Advance(state, false, 42) == 0);
	CHECK(Advance(0, false, 0) == 0);
}


TEST_CASE("A laser starts covered and waits for a target before rising")
{
	using namespace LaserTurret;
	CHECK_FALSE(Uses_Buildup(Closed(0)));
	int state = Closed(42);
	for (int tick = 0; tick < 600; ++tick) {
		CHECK(Uses_Buildup(state));
		CHECK(Frame_Index(state, 21, 2) == 0);
		state = Advance(state, false, 42);
	}
	for (int tick = 0; tick < 42; ++tick) {
		state = Advance(state, true, 42);
		CHECK(Frame_Index(state, 21, 2) == tick / 2);
	}
	CHECK_FALSE(Uses_Buildup(Advance(state, true, 42)));
}
