#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::sound_falloff > [ ] = { "inverse", "linear", "square", "curve" };

	template < >
	inline constexpr field_row rows_fields < lathe::sound_3d > [ ] = {

		ROWS_FIELD ( lathe::sound_3d, clip, .asset = TYPES_ASSET_SOUND, .tip = "A WAV or Ogg Vorbis file" ),
		ROWS_FIELD ( lathe::sound_3d, volume, .tip = "How loud, before distance" ),
		ROWS_FIELD ( lathe::sound_3d, pitch, .least = 0.05, .most = 8.0, .tip = "Playback speed; 2 is an octave up" ),
		ROWS_FIELD ( lathe::sound_3d, near, .tip = "Within this many meters it plays at full volume" ),
		ROWS_FIELD ( lathe::sound_3d, far, .tip = "Beyond this many meters it is silent" ),
		ROWS_FIELD ( lathe::sound_3d, loop ),
		ROWS_FIELD ( lathe::sound_3d, playing ),
		ROWS_FIELD ( lathe::sound_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::sound_3d, bus, .tip = "The mixer bus it plays through; empty is the master" ),
		ROWS_FIELD ( lathe::sound_3d, falloff, .names = rows_names < lathe::sound_falloff > ( ), .tip = "How it fades from near to far; curve follows the graph below" ),
		ROWS_FIELD ( lathe::sound_3d, levels, .tip = "The level from the sound on the left to far on the right" ),
		ROWS_FIELD ( lathe::sound_3d, cone_inner, .least = 0.0, .most = 360.0, .tip = "Degrees around its front where it plays in full" ),
		ROWS_FIELD ( lathe::sound_3d, cone_outer, .least = 0.0, .most = 360.0, .tip = "Degrees around its front past which only the cone level is left" ),
		ROWS_FIELD ( lathe::sound_3d, cone_level, .least = 0.0, .most = 1.0, .tip = "What is heard from behind it" ),
		ROWS_FIELD ( lathe::sound_3d, doppler, .tip = "How much motion bends its pitch; 1 is as in life" ),
		ROWS_FIELD ( lathe::sound_3d, priority, .tip = "When more play than the mixer has room for, the lowest go quiet first" ),
		ROWS_FIELD ( lathe::sound_3d, speed, .least = 0.25, .most = 4.0, .tip = "How fast it plays at its own pitch" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::listener_3d > [ ] = {

		ROWS_FIELD ( lathe::listener_3d, volume, .tip = "How loud this listener hears everything" ),
		ROWS_FIELD ( lathe::listener_3d, active ),
		ROWS_FIELD ( lathe::listener_3d, spare, .spare = true )

	};

}