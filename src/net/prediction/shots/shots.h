#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/threading/locks/locks.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define SHOTS_KEPT 256
#define SHOTS_NEAR 8
#define SHOTS_APART 0.01
#define SHOTS_PARTS 0u

namespace net {

	struct shot_body {

		uint32_t net = 0;
		double place [ 3 ] = { };

	};

	struct shot {

		int64_t tick = -1;
		int32_t slot = -1;
		int32_t order = 0;
		float moment = 0.0f;
		double seen = 0.0;
		bool limited = false;
		bool asked = false;
		float from [ 3 ] = { };
		float direction [ 3 ] = { };
		float distance = 0.0f;
		uint32_t layers = 0;
		bool hit = false;
		uint32_t net = 0;
		int32_t owner = -1;
		float point [ 3 ] = { };
		shot_body near [ SHOTS_NEAR ];
		int32_t bodies = 0;

	};

	struct shot_log {

		bool on = false;
		int64_t tick = -1;
		os::lock guard;
		stock::list < shot > kept;

	};

	enum class shot_ruling : uint8_t {

		WAITING,
		AGREED,
		UNMATCHED,
		TOO_OLD,
		SHOOTER_APART,
		TARGET_APART,
		OTHER

	};

	struct shot_verdict {

		shot_ruling ruling = shot_ruling::WAITING;
		double apart = 0.0;

	};

	bool shots_wants ( const shot_log& log, const lathe::probe& what );

	shot shots_start ( int64_t tick, int32_t slot, float moment, const float* from, const float* direction, float distance, uint32_t layers );

	void shots_near ( shot& one, const world::world& in, world::entity who, const double* place );

	void shots_land ( shot& one, const world::world& in, bool hit, const lathe::hit& found );

	void shots_add ( shot_log& of, shot& one );

	const shot* shots_match ( const shot_log& of, const shot& one );

	const shot_body* shots_body ( const shot& one, uint32_t net );

	double shots_from_line ( const shot& one, const double* place );

	double shots_rewound ( const shot& one );

	shot_verdict shots_judge ( const shot& seen, const shot* ruled, int64_t server_tick );

}