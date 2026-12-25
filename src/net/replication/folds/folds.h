#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/soft/tearing/tearing.h"
#include "play/draping/draping.h"
#include "play/pouring/pouring.h"
#include "world/world/world.h"
#include "net/replication/publisher/publisher.h"
#include "sdk/lathe/lathe.h"

#define FOLDS_GRAIN 0.001f
#define FOLDS_DROP_GRAIN 0.02f
#define FOLDS_SPEED 0.01f
#define FOLDS_AGE 0.01f
#define FOLDS_WHOLE_MOST 1.0e9f
#define FOLDS_COUNT_MOST 262144
#define FOLDS_POINT_BITS 48
#define FOLDS_STILL 1
#define FOLDS_TORN 2
#define FOLDS_LIQUID 4
#define FOLDS_AGES 8
#define FOLDS_KILO 1000.0

namespace net {

	struct fold_lists {

		stock::list < play::drape > cloths;
		stock::list < play::pour > liquids;
		bool read = false;

	};

	struct fold_spot {

		bool liquid = false;
		int32_t index = -1;
		physics::pose held;
		float grain = FOLDS_GRAIN;
		float keep = 0.0f;
		float apart = 0.0f;

	};

	struct fold_shape {

		int64_t tick = -1;
		uint8_t flags = 0;
		int32_t born = 0;
		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > speeds;
		stock::list < int32_t > serials;
		stock::list < float > ages;
		physics::soft_rips rips;

	};

	struct fold_told {

		int32_t slot = -1;
		int32_t bytes = 0;
		int64_t tick = 0;
		uint64_t mark = 0;
		uint64_t rips = 0;

	};

	struct fold_row {

		uint32_t net = 0;
		int32_t row = -1;
		world::entity local;
		lathe::net_soft rule;
		bool seen = false;
		int64_t made = -1;
		uint8_t flags = 0;
		uint64_t mark = 0;
		uint64_t rips = 0;
		stock::pack_writer body;
		stock::pack_writer torn;
		stock::list < fold_told > told;

	};

	struct fold_book {

		stock::list < fold_row > rows;
		fold_lists all;
		int64_t sent = 0;
		int64_t bytes = 0;

	};

	void folds_read ( const world::world& in, fold_lists& out );

	bool folds_soft ( const world::world& in, world::entity one );

	bool folds_find ( const world::world& in, const fold_lists& all, world::entity one, fold_spot& out );

	void folds_shape ( const fold_lists& all, const fold_spot& at, fold_shape& out );

	void folds_pack_points ( const stock::list < stock::vector3 >& from, float grain, bool straight, stock::pack_writer& out );

	bool folds_unpack_points ( stock::pack_reader& in, int32_t count, float grain, bool straight, stock::list < stock::vector3 >& out );

	void folds_pack ( const fold_shape& from, float grain, stock::pack_writer& out );

	void folds_pack_ages ( const fold_shape& from, stock::pack_writer& out );

	bool folds_unpack ( stock::pack_reader& in, float grain, fold_shape& out );

	void folds_pack_rips ( const physics::soft_rips& from, stock::pack_writer& out );

	bool folds_unpack_rips ( stock::pack_reader& in, physics::soft_rips& out );

	void folds_look ( fold_book& of, const publisher& from, const world::world& in );

	bool folds_make ( fold_book& of, fold_row& one, const world::world& in, int64_t tick );

	bool folds_due ( const fold_row& one, const fold_told& told, int64_t tick, double step );

	void folds_tell ( fold_book& of, const publisher& from, const world::world& in, int32_t slot, int64_t tick, double step, stock::list < stock::pack_writer >& out );

}