#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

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
		ROWS_FIELD ( lathe::sound_3d, bus, .tip = "The mixer bus it plays through; empty is the master" )

	};

}