#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "net/prediction/shots/shots.h"
#include "sdk/lathe/lathe.h"

#define REWINDING_TICKS_MOST 4096

namespace net {

	struct rewind_pose {

		world::entity who;
		double place [ 3 ] = { };
		float turn [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		bool has_turn = false;

	};

	struct rewind_frame {

		int64_t tick = -1;
		stock::list < rewind_pose > poses;

	};

	struct rewind_saved {

		world::entity who;
		uint8_t place [ 24 ] = { };
		uint8_t turn [ 16 ] = { };
		bool has_turn = false;

	};

	struct rewind_history {

		stock::list < rewind_frame > frames;
		int32_t every = 1;
		int64_t newest = -1;
		int64_t casts = 0;
		int64_t clamped = 0;

	};

	void rewind_start ( rewind_history& of, int32_t ticks, int32_t every );

	void rewind_record ( rewind_history& of, world::world& in, int64_t tick );

	const rewind_frame* rewind_frame_at ( const rewind_history& of, int64_t tick );

	int64_t rewind_oldest ( const rewind_history& of );

	int32_t rewind_apply ( rewind_history& of, world::world& in, double when, world::entity keep, stock::list < rewind_saved >& saved );

	void rewind_restore ( world::world& in, const stock::list < rewind_saved >& saved );

	bool rewind_cast ( rewind_history& of, world::world& in, double when, world::entity shooter, const float* from, const float* direction, float distance, uint32_t layers, lathe::hit& out, shot* noted = nullptr );

}