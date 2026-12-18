#pragma once

#include "parts/parts.h"

namespace ledge {

	[[lathe::system ( tick )]]
	void rules_run ( lathe::query < lathe::position_2d&, lathe::rigid_body_2d&, lathe::sprite_2d&, hero& > heroes, lathe::rays sight, const lathe::input& given, const lathe::tick& now, tally& state );

	[[lathe::system ( tick, after ( rules_run ) )]]
	void rules_take ( lathe::query < const lathe::position_2d&, const hero& > heroes, lathe::query < const lathe::position_2d&, const coin& > coins, tally& state, lathe::commands make );

	[[lathe::system ( after_tick )]]
	void rules_count ( lathe::query < const coin& > coins, tally& state );

	[[lathe::system ( after_tick )]]
	void rules_follow ( lathe::query < lathe::position_2d&, const follow& > cameras, lathe::query < const lathe::position_2d&, const lathe::sprite_2d&, const hero& > heroes, const lathe::tick& now );

	bool rules_ground ( const lathe::rays& sight, double x, double y, const hero& who, lathe::entity self );

}