#pragma once

#include "parts/parts.h"

namespace glean {

	[[lathe::system ( tick )]]
	void rules_move ( lathe::query < lathe::position&, const lathe::scale&, const player& > players, lathe::query < const lathe::position&, const lathe::scale&, const wall& > walls, const lathe::input& given, const lathe::tick& now, tally& state );

	[[lathe::system ( tick, after ( rules_move ) )]]
	void rules_take ( lathe::query < const lathe::position&, const lathe::scale&, const player& > players, lathe::query < const lathe::position&, const lathe::scale&, const coin& > coins, tally& state, lathe::commands make );

	[[lathe::system ( after_tick )]]
	void rules_count ( lathe::query < const coin& > coins, tally& state );

	bool rules_blocked ( lathe::query < const lathe::position&, const lathe::scale&, const wall& >& walls, double x, double y, float radius );

	double rules_clamp ( double value, double low, double high );

}