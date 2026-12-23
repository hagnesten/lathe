#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"

#define INTERPOLATOR_SAMPLES 32

namespace net {

	struct pose_sample {

		int64_t tick = 0;
		double place [ 3 ] = { };
		float turn [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		bool has_place = false;
		bool has_turn = false;
		entity_link link;

	};

	struct interpolated {

		uint32_t net = 0;
		stock::list < pose_sample > samples;

	};

	struct interpolator {

		stock::table < uint32_t, int32_t > index;
		stock::list < interpolated > entities;
		stock::list < int32_t > free_rows;
		int32_t kept = INTERPOLATOR_SAMPLES;

	};

	bool interpolator_pose ( const net_catalog& catalog, const world::type_registry& types, const entity_state& state, pose_sample& out );

	void interpolator_feed ( interpolator& of, uint32_t net, const pose_sample& one );

	bool interpolator_sample ( const interpolator& of, uint32_t net, double time, pose_sample& out );

	void interpolator_blend ( const pose_sample& a, const pose_sample& b, double part, pose_sample& out );

	void interpolator_forget ( interpolator& of, uint32_t net );

}