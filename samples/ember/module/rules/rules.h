#pragma once

#include "parts/parts.h"

namespace ember {

	[[lathe::system ( before_tick )]]
	void rules_begin ( lathe::query < body& > bodies, arena_state& state, const lathe::input& given, lathe::commands make );

	[[lathe::system ( tick )]]
	void rules_steer ( lathe::query < body&, const player& > players, const lathe::input& given, arena_state& state, lathe::commands make, lathe::emit < happened > tell );

	[[lathe::system ( tick, after ( rules_steer ) )]]
	void rules_take ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, arena_state& state, lathe::commands make, lathe::emit < happened > tell );

	[[lathe::system ( tick, after ( rules_take ) )]]
	void rules_meet ( lathe::query < body&, const player& > players, lathe::query < const body&, const drifter& > drifters, arena_state& state, lathe::commands make, lathe::emit < happened > tell );

	[[lathe::system ( tick, after ( rules_meet ) )]]
	void rules_settle ( lathe::query < const body&, const player& > players, arena_state& state, lathe::commands make, lathe::emit < happened > tell );

	[[lathe::system ( tick, after ( rules_settle ) )]]
	void rules_drift ( lathe::query < body&, drifter& > drifters );

	[[lathe::system ( tick )]]
	void rules_age ( lathe::query < spark& > sparks );

	[[lathe::system ( after_tick )]]
	void rules_refill ( lathe::query < const body&, const player& > players, lathe::query < const body&, const spark& > sparks, lathe::query < const drifter& > drifters, arena_state& state, lathe::commands make );

	[[lathe::system ( after_tick, after ( rules_refill ) )]]
	void rules_fade ( lathe::query < body&, mote& > motes, arena_state& state, lathe::commands make );

	void rules_restart ( arena_state& state, lathe::commands& make );

	void rules_fill ( arena_state& state, lathe::commands& make, float player_x, float player_y, float* spark_places, int32_t sparks, int32_t drifters, bool waking );

	void rules_place_spark ( arena_state& state, lathe::commands& make, float player_x, float player_y, float* spark_places, int32_t sparks );

	void rules_place_drifter ( arena_state& state, lathe::commands& make, float player_x, float player_y, bool waking );

	void rules_burst ( arena_state& state, lathe::commands& make, float x, float y, int32_t count, float speed, int32_t tone );

	void rules_tell ( lathe::emit < happened >& tell, uint32_t what, int32_t combo, float x );

	float rules_drain ( const arena_state& state );

	int32_t rules_sparks_wanted ( const arena_state& state );

	int32_t rules_drifters_wanted ( const arena_state& state );

	float rules_drifter_speed ( const arena_state& state );

	void rules_bounce ( float& at, float& speed, float low, float high, float keep );

}