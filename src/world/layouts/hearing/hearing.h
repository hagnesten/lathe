#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::sound_falloff > [ ] = { "inverse", "linear", "square", "curve" };

	template < >
	inline constexpr field_row rows_fields < lathe::sound_3d > [ ] = {

		ROWS_FIELD ( lathe::sound_3d, clip, .asset = TYPES_ASSET_SOUND, .tip = "A sound file, a .sounds set of them, or a .tone" ),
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
		ROWS_FIELD ( lathe::sound_3d, speed, .least = 0.25, .most = 4.0, .tip = "How fast it plays at its own pitch" ),
		ROWS_FIELD ( lathe::sound_3d, walls, .tip = "How much what stands between muffles it; 1 is as in life" ),
		ROWS_FIELD ( lathe::sound_3d, air, .tip = "How much the air_3d of the scene dulls it from afar; 1 is as in life" ),
		ROWS_FIELD ( lathe::sound_3d, paths, .least = 0.0, .most = 1.0, .tip = "How much of it is heard round corners and through openings" ),
		ROWS_FIELD ( lathe::sound_3d, echoes, .least = 0.0, .most = 4.0, .tip = "How much of it the room echoes; 1 is as in life" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::listener_3d > [ ] = {

		ROWS_FIELD ( lathe::listener_3d, volume, .tip = "How loud this listener hears everything" ),
		ROWS_FIELD ( lathe::listener_3d, active ),
		ROWS_FIELD ( lathe::listener_3d, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::surface_kind > [ ] = { "stone", "brick", "wood", "plaster", "glass", "metal", "earth", "water", "cloth" };

	template < >
	inline constexpr field_row rows_fields < lathe::surface_3d > [ ] = {

		ROWS_FIELD ( lathe::surface_3d, kind, .names = rows_names < lathe::surface_kind > ( ), .tip = "What it is made of, for how it blocks and echoes sound" ),
		ROWS_FIELD ( lathe::surface_3d, density, .tip = "Kilograms in a cubic meter; 0 is the usual for its kind" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::air_3d > [ ] = {

		ROWS_FIELD ( lathe::air_3d, temperature, .tip = "Degrees Celsius" ),
		ROWS_FIELD ( lathe::air_3d, humidity, .tip = "Relative humidity in percent; dry air dulls more" ),
		ROWS_FIELD ( lathe::air_3d, pressure, .tip = "In kilopascals" ),
		ROWS_FIELD ( lathe::air_3d, loss, .tip = "How much of the loss is heard; 1 is as in life" )

	};

	template < >
	inline constexpr const char* rows_words < lathe::echoes_mode > [ ] = { "baked", "live" };

	template < >
	inline constexpr field_row rows_fields < lathe::echoes_3d > [ ] = {

		ROWS_FIELD ( lathe::echoes_3d, bus, .tip = "The mixer bus with a room effect that the echoes play on" ),
		ROWS_FIELD ( lathe::echoes_3d, mode, .names = rows_names < lathe::echoes_mode > ( ), .tip = "Baked reads the echo points; live traces the level around the listener as it plays" ),
		ROWS_FIELD ( lathe::echoes_3d, level, .tip = "Decibels added to every echo" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::echo_point_3d > [ ] = {

		ROWS_FIELD ( lathe::echo_point_3d, low, .tip = "Seconds the echo lasts below 500 Hz" ),
		ROWS_FIELD ( lathe::echo_point_3d, middle, .tip = "Seconds it lasts from 500 Hz to 4 kHz" ),
		ROWS_FIELD ( lathe::echo_point_3d, high, .tip = "Seconds it lasts above 4 kHz" ),
		ROWS_FIELD ( lathe::echo_point_3d, span, .tip = "Meters a sound goes between walls, on average" ),
		ROWS_FIELD ( lathe::echo_point_3d, level, .tip = "Decibels of echo against the sound itself" ),
		ROWS_FIELD ( lathe::echo_point_3d, baked, .tip = "Set by the bake; off has not been traced yet" ),
		ROWS_FIELD ( lathe::echo_point_3d, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::ambience_shape > [ ] = { "box", "ball", "everywhere" };

	template < >
	inline constexpr field_row rows_fields < lathe::ambience_3d > [ ] = {

		ROWS_FIELD ( lathe::ambience_3d, shape, .names = rows_names < lathe::ambience_shape > ( ) ),
		ROWS_FIELD ( lathe::ambience_3d, size, .tip = "The box in meters; a ball is as wide as the first" ),
		ROWS_FIELD ( lathe::ambience_3d, edge, .tip = "Meters outside the shape it takes to fade out" ),
		ROWS_FIELD ( lathe::ambience_3d, fade, .tip = "Seconds a full change of level takes at least" ),
		ROWS_FIELD ( lathe::ambience_3d, volume ),
		ROWS_FIELD ( lathe::ambience_3d, priority, .tip = "Where places overlap, the higher is heard over the lower" ),
		ROWS_FIELD ( lathe::ambience_3d, active ),
		ROWS_FIELD ( lathe::ambience_3d, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::ambience_kind > [ ] = { "bed", "shot", "field" };

	template < >
	inline constexpr field_row rows_fields < lathe::ambience_layer_3d > [ ] = {

		ROWS_FIELD ( lathe::ambience_layer_3d, clip, .asset = TYPES_ASSET_SOUND, .tip = "A WAV or Ogg Vorbis file" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, bus, .tip = "The mixer bus it plays through; empty is the master" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, kind, .names = rows_names < lathe::ambience_kind > ( ), .tip = "A bed loops all the time; a shot plays now and then; a field is a bed recorded all around that stays put as the listener turns" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, volume ),
		ROWS_FIELD ( lathe::ambience_layer_3d, every_least, .tip = "Seconds between shots at least" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, every_most, .tip = "Seconds between shots at most" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, near, .tip = "Meters away the nearest shot sounds" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, far, .tip = "Meters away the farthest shot sounds" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, pitch_swing, .tip = "How far a shot may stray from its pitch; 0.1 is a tenth" ),
		ROWS_FIELD ( lathe::ambience_layer_3d, spare, .spare = true )

	};

}