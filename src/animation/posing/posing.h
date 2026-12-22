#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "animation/clips/clips.h"

#define POSING_DEPTH 64
#define POSING_LOOPS_MOST 4
#define POSING_KEY_START 2166136261u
#define POSING_KEY_STEP 16777619u

namespace animation {

	struct animator_state {

		world::entity clip;
		world::entity next;
		float time = 0.0f;
		float speed = 1.0f;
		float next_time = 0.0f;
		float fade = 0.25f;
		float faded = 0.0f;
		bool playing = true;

	};

	struct posing_turn {

		world::entity target;
		int32_t type = -1;
		int32_t offset = 0;
		float angles [ 3 ] = { };
		bool given [ 3 ] = { };

	};

	uint32_t posing_key ( const char* name );

	bool posing_read ( const world::world& in, world::entity one, animator_state& out );

	void posing_write ( world::world& in, world::entity one, const animator_state& state );

	world::entity posing_find ( const world::world& in, world::entity root, const char* path );

	bool posing_path ( const world::world& in, world::entity root, world::entity one, stock::text& out, stock::text& why );

	bool posing_get ( const world::world& in, world::entity target, const clip_data& clip, uint32_t channel, float& out );

	bool posing_mix ( world::world& in, world::entity target, const clip_data& clip, uint32_t channel, float here, float there, float weight, stock::list < posing_turn >& turns );

	void posing_turn_all ( world::world& in, const stock::list < posing_turn >& turns );

	bool posing_same ( const clip_data& a, uint32_t first, const clip_data& b, uint32_t second );

	bool posing_rest ( const world::world& in, world::entity target, uint32_t channel, float& out );

	const char* posing_picture ( const clip_data& clip, float index );

	void posing_apply ( world::world& in, world::entity root, const clip_data& clip, float time, const clip_data* other, float other_time, float blend );

	void posing_events ( world::world& in, world::entity animator, world::entity holder, const clip_data& clip, float from, float to );

	void posing_fire ( world::world& in, world::entity animator, world::entity holder, const clip_data& clip, float low, float high, bool closed );

	void posing_tick ( world::world& in, float step );

	void posing_one ( world::world& in, world::entity animator, float step );

}