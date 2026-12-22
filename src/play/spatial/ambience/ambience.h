#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "play/music/music.h"
#include "play/spatial/listeners/listeners.h"
#include "sdk/lathe/lathe.h"
#include "sound/mixing/mixer/mixer.h"
#include "world/world/world.h"

#define AMBIENCE_PRIORITY 16384
#define AMBIENCE_SILENT 0.0001f
#define AMBIENCE_WAIT_LEAST 0.05f
#define AMBIENCE_PITCH_MOST 0.9f

namespace play {

	struct ambience_place {

		world::entity one;
		lathe::ambience_3d settings;
		float inside = 0.0f;
		float share = 0.0f;

	};

	struct ambience_bed {

		stock::text path;
		stock::text bus;
		bool field = false;
		stock::quaternion facing;
		music_track* track = nullptr;
		float level = 0.0f;
		float wanted = 0.0f;
		float fade = 1.0f;
		bool failed = false;

	};

	struct ambience_wait {

		uint64_t key = 0;
		float left = 0.0f;
		bool seen = false;

	};

	struct ambience_shot {

		stock::text path;
		stock::text bus;
		float volume = 0.0f;
		float angle = 0.0f;
		float pitch = 1.0f;

	};

	struct ambience_state {

		music_state streams;
		stock::list < ambience_bed > beds;
		stock::list < ambience_wait > waits;
		stock::list < ambience_shot > due;
		stock::random_state chance;

	};

	float ambience_inside ( const lathe::ambience_3d& one, stock::vector3 from_center );

	void ambience_places ( world::world& in, const listener& ear, stock::list < ambience_place >& out );

	void ambience_share ( stock::list < ambience_place >& places );

	void ambience_follow ( ambience_state& state, world::world& in, const listener& ear, double seconds );

	void ambience_layer ( ambience_state& state, const world::world& in, world::entity one, const ambience_place& place, const listener& ear, double seconds );

	ambience_bed& ambience_bed_of ( ambience_state& state, const stock::text& path, const stock::text& bus, bool field );

	void ambience_wait_for ( ambience_state& state, uint64_t key, const lathe::ambience_layer_3d& layer, const ambience_place& place, const stock::text& path, const stock::text& bus, double seconds );

	bool ambience_over ( const ambience_bed& bed );

	void ambience_stop ( ambience_state& state );

}