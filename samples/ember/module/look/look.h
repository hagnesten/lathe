#pragma once

#include "parts/parts.h"

#define LOOK_WORDS 64

namespace ember {

	struct look_place {

		float scale = 1.0f;
		float left = 0.0f;
		float top = 0.0f;
		float text = 16.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	[[lathe::system ( draw )]]
	void look_paint ( lathe::query < const body&, const spark& > sparks, lathe::query < const body&, const drifter& > drifters, lathe::query < const body&, const mote& > motes, lathe::query < const body&, const player& > players, const arena_state& state, const pilot_state& pilot, const lathe::view& seen, lathe::draw out );

	look_place look_fit ( const lathe::view& seen );

	float look_round ( float value );

	float look_text_size ( const look_place& place, float wanted );

	void look_floor ( lathe::draw& out );

	void look_hud ( const arena_state& state, const pilot_state& pilot, const look_place& place, lathe::draw& out );

	void look_over ( const arena_state& state, const look_place& place, lathe::draw& out );

	void look_join ( char* into, const char* head, int32_t value );

}