#pragma once

#include "basics.h"
#include "input.h"
#include "graphics.h"

namespace lathe {

	enum sound_falloff : uint32_t {

		SOUND_INVERSE = 0,
		SOUND_LINEAR = 1,
		SOUND_SQUARE = 2,
		SOUND_CURVE = 3

	};

	struct sound_3d {

		text clip;
		float volume = 1.0f;
		float pitch = 1.0f;
		float near = 1.0f;
		float far = 40.0f;
		bool loop = true;
		bool playing = true;
		bool spare [ 6 ] = { };
		text bus;
		uint32_t falloff = SOUND_INVERSE;
		curve levels;
		float cone_inner = 360.0f;
		float cone_outer = 360.0f;
		float cone_level = 0.0f;
		float doppler = 0.0f;
		int32_t priority = 0;
		float speed = 1.0f;
		float walls = 0.0f;
		float air = 1.0f;
		float paths = 0.0f;
		float echoes = 1.0f;

	};

	struct listener_3d {

		float volume = 1.0f;
		bool active = true;
		bool spare [ 3 ] = { };

	};

	enum surface_kind : uint32_t {

		SURFACE_STONE = 0,
		SURFACE_BRICK = 1,
		SURFACE_WOOD = 2,
		SURFACE_PLASTER = 3,
		SURFACE_GLASS = 4,
		SURFACE_METAL = 5,
		SURFACE_EARTH = 6,
		SURFACE_WATER = 7,
		SURFACE_CLOTH = 8

	};

	struct surface_3d {

		uint32_t kind = SURFACE_STONE;
		float density = 0.0f;

	};

	struct air_3d {

		float temperature = 20.0f;
		float humidity = 50.0f;
		float pressure = 101.325f;
		float loss = 1.0f;

	};

	enum ambience_shape : uint32_t {

		AMBIENCE_BOX = 0,
		AMBIENCE_BALL = 1,
		AMBIENCE_EVERYWHERE = 2

	};

	struct ambience_3d {

		uint32_t shape = AMBIENCE_BOX;
		vector3 size = { 10.0f, 4.0f, 10.0f };
		float edge = 3.0f;
		float fade = 2.0f;
		float volume = 1.0f;
		int32_t priority = 0;
		bool active = true;
		bool spare [ 3 ] = { };

	};

	enum ambience_kind : uint32_t {

		AMBIENCE_BED = 0,
		AMBIENCE_SHOT = 1,
		AMBIENCE_FIELD = 2

	};

	struct ambience_layer_3d {

		text clip;
		text bus;
		uint32_t kind = AMBIENCE_BED;
		float volume = 1.0f;
		float every_least = 5.0f;
		float every_most = 20.0f;
		float near = 5.0f;
		float far = 20.0f;
		float pitch_swing = 0.1f;
		bool spare [ 4 ] = { };

	};

	enum echoes_mode : uint32_t {

		ECHOES_BAKED = 0,
		ECHOES_LIVE = 1

	};

	struct echoes_3d {

		text bus;
		uint32_t mode = ECHOES_BAKED;
		float level = 0.0f;

	};

	struct echo_point_3d {

		float low = 0.05f;
		float middle = 0.05f;
		float high = 0.05f;
		float span = 1.0f;
		float level = -60.0f;
		bool baked = false;
		bool spare [ 3 ] = { };

	};

	enum class sound_act : int32_t {

		PLAY,
		BUS_GAIN,
		BUS_MUTE,
		EFFECT,
		EFFECT_ENABLE,
		MUSIC,
		MOOD,
		PLAY_AT,
		CHOOSE,
		SCORE,
		SCORE_END,
		PART,
		LAYER,
		HIT,
		TUNE,
		VALUE,
		HEADPHONES,
		LATENCY_TEST,
		LATENCY_TAP,
		LATENCY_END,
		LATENCY_SET,
		CAPTION,
		SAY

	};

	struct sound_request {

		sound_act act = sound_act::PLAY;
		const char* name = nullptr;
		const char* bus = nullptr;
		float value = 1.0f;
		float pitch = 1.0f;
		float seconds = 0.0f;
		const char* setting = nullptr;
		float speed = 1.0f;
		vector3d place;
		float near = 1.0f;
		float far = 40.0f;
		float walls = 0.0f;
		int64_t when = -1;

	};

	struct latency_facts {

		float system = 0.0f;
		float sound = 0.0f;
		float input = 0.0f;
		bool testing = false;
		int32_t click = -1;
		float since = 0.0f;
		int32_t taps = 0;
		float offset = 0.0f;
		float spread = 0.0f;

	};

	struct sound_facts {

		int64_t frame = 0;
		int32_t sample_rate = 0;
		int32_t bar = 0;
		double beat = 0.0;
		float tempo = 0.0f;
		char part [ 32 ] = { };
		int64_t next_beat = 0;
		int64_t next_bar = 0;
		int64_t heard = 0;
		double beat_heard = 0.0;
		latency_facts latency;

		int64_t after ( double seconds ) const {

			return frame + static_cast < int64_t > ( seconds * sample_rate );

		}

		double beat_pressed ( double seconds_ago = 0.0 ) const {

			return beat_heard - ( static_cast < double > ( latency.input ) + seconds_ago ) * static_cast < double > ( tempo ) / 60.0;

		}

	};

}