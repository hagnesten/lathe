#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "net/prediction/shots/shots.h"
#include "net/replication/figures/figures.h"
#include "net/replication/publisher/publisher.h"
#include "play/hitting/hitting.h"
#include "sdk/lathe/lathe.h"

#define REWINDING_TICKS_MOST 4096

namespace net {

	struct rewind_pose {

		world::entity who;
		world::entity above;
		int32_t owner = -1;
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

	struct rewind_figures {

		world::entity who;
		stock::list < figure > kept;

	};

	struct rewind_history {

		stock::list < rewind_frame > frames;
		stock::list < rewind_figures > figures;
		int32_t every = 1;
		int64_t newest = -1;
		stock::atomic < int64_t > clamped;

	};

	struct rewind_posing {

		rewind_history* of = nullptr;
		double when = 0.0;
		double step = 0.0;
		play::posed_sight sight;

	};

	void rewind_start ( rewind_history& of, int32_t ticks, int32_t every );

	void rewind_record ( rewind_history& of, world::world& in, int64_t tick );

	void rewind_record_ties ( rewind_frame& into, world::world& in );

	void rewind_keep ( rewind_frame& into, const world::world& in, world::entity who );

	const rewind_frame* rewind_frame_at ( const rewind_history& of, int64_t tick );

	int64_t rewind_oldest ( const rewind_history& of );

	void rewind_places ( rewind_history& of, const world::world& in, double when, world::entity keep, stock::list < world::moved_transform >& moved );

	void rewind_restore ( world::world& in, const stock::list < rewind_saved >& saved );

	void rewind_note ( const rewind_history& of, const world::world& in, double when, bool hit, const lathe::hit& found, const stock::list < world::moved_transform >& moved, shot& out );

	int32_t rewind_probe ( rewind_history& of, world::world& in, double when, world::entity shooter, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most, shot* noted );

	bool rewind_cast ( rewind_history& of, world::world& in, double when, world::entity shooter, const float* from, const float* direction, float distance, uint32_t layers, lathe::hit& out );

	void rewind_figures_take ( rewind_history& of, const publisher& from );

	void rewind_pose_put ( void* given, world::world& in, world::entity one );

	bool rewind_parts ( rewind_history& of, world::world& in, double when, double step, const halting& still, const lathe::part_ray& ray, lathe::part_hit& out, shot* noted = nullptr );

}