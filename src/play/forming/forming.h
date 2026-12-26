#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/meshes/meshes.h"
#include "physics/geometry/splits/splits.h"
#include "physics/breaking/shards/shards.h"
#include "physics/soft/filling/filling.h"
#include "physics/soft/growing/growing.h"
#include "graphics/sheets/sheets.h"
#include "physics/soft/tailoring/tailoring.h"
#include "physics/soft/weaving/weaving.h"

#define FORMING_FORMS_MOST 256
#define FORMING_POOLS_MOST 16
#define FORMING_ROUND_SIDES 24
#define FORMING_SCALP 16
#define FORMING_FINEST 98304

namespace play {

	enum class forming_kind : uint8_t {

		GROUND = 0,
		WRAP = 1,
		PIECES = 2,
		HEIGHTS = 3

	};

	struct forming_want {

		forming_kind kind = forming_kind::GROUND;
		physics::split_settings split;

		bool operator== ( const forming_want& other ) const = default;

	};

	struct forming_model {

		stock::text full;
		bool failed = false;
		stock::text problem;
		uint64_t hash = 0;
		stock::list < stock::vector3 > points;
		stock::list < stock::vector2 > pictures;
		stock::list < int32_t > corners;
		stock::list < int32_t > looks;

	};

	struct forming_relief {

		stock::text full;
		stock::text problem;
		uint64_t hash = 0;
		int32_t columns = 0;
		int32_t rows = 0;
		stock::list < float > heights;
		stock::list < uint8_t > holes;

	};

	struct forming_form {

		uint64_t hash = 0;
		stock::vector3 scale;
		forming_want want;
		stock::text problem;
		stock::shared < physics::mesh > ground;
		stock::list < physics::hull > solids;

	};

	enum class soft_kind : uint8_t {

		CLOTH = 0,
		BALL = 1,
		BOX = 2,
		MODEL = 3,
		HAIR = 4

	};

	struct forming_weave {

		soft_kind kind = soft_kind::CLOTH;
		stock::vector3 size;
		int32_t columns = 1;
		int32_t rows = 1;
		stock::vector3 scale;
		physics::fabric how;
		physics::jelly inside;
		physics::hair_rule hair;
		stock::text steps;

		bool operator== ( const forming_weave& other ) const = default;

	};

	struct forming_cloth {

		uint64_t model = 0;
		uint64_t shape = 0;
		uint64_t torn = 0;
		forming_weave want;
		stock::text problem;
		stock::shared < physics::soft_form > form;

	};

	struct forming_crack {

		uint32_t shape = 0;
		stock::vector3 scale;
		physics::shard_rule rule;
		stock::text cuts;

		bool operator== ( const forming_crack& other ) const = default;

	};

	struct forming_shards {

		uint64_t model = 0;
		forming_crack want;
		stock::text problem;
		stock::shared < physics::shard_set > set;
		stock::shared < graphics::mesh_sheet > sheet;
		int32_t looks = 0;
		stock::list < int32_t > firsts;

	};

	struct forming_pool {

		uint64_t hash = 0;
		stock::shared < graphics::mesh_sheet > sheet;

	};

	struct forming_shelf {

		stock::list < forming_model > models;
		stock::list < stock::shared < forming_relief > > reliefs;
		stock::list < forming_form > forms;
		stock::list < forming_cloth > cloths;
		stock::list < forming_shards > shards;
		stock::list < forming_pool > pools;

	};

	struct forming_hold {

		stock::spin guard;
		stock::atomic < uint32_t > version;
		forming_shelf* open = nullptr;

	};

	extern forming_hold forming_now;

	uint32_t forming_version ( );

	uint64_t forming_hash ( const char* path );

	bool forming_find ( const char* path, stock::vector3 scale, const forming_want& want, forming_form& out );

	uint64_t forming_relief_hash ( const char* path );

	bool forming_find_heights ( const char* path, stock::vector3 size, forming_form& out );

	const forming_relief& forming_relief_of ( const char* path );

	stock::shared < forming_relief > forming_relief_share ( const char* path );

	void forming_relief_put ( const char* path, forming_relief&& made );

	void forming_relief_read ( forming_relief& made );

	void forming_relief_seal ( forming_relief& made, const stock::list < uint8_t >& clear );

	void forming_relief_mark ( forming_relief& made );

	void forming_raise ( const forming_relief& from, forming_form& made );

	void forming_take ( const forming_model& from, stock::vector3 scale, const forming_want& want, forming_form& out );

	bool forming_steps ( const forming_weave& want, bool model, stock::list < physics::tailor_step >& out, stock::text& why );

	uint64_t forming_cloth_shape ( const forming_weave& want, const physics::soft_form& form );

	bool forming_find_cloth ( const char* path, const forming_weave& want, forming_cloth& out );

	stock::shared < graphics::mesh_sheet > forming_find_pool ( const stock::list < stock::vector3 >& drops, float spacing );

	bool forming_find_shards ( const char* path, const forming_crack& want, forming_shards& out );

	void forming_crack_surface ( const forming_model* from, const forming_crack& want, physics::fill_surface& out );

	void forming_shard_sheet ( forming_shards& made );

	void forming_trim ( auto& all, auto&& used ) {

		if ( all.count ( ) < FORMING_FORMS_MOST )
			return;

		int32_t kept = 0;

		for ( auto& one : all )
			if ( used ( one ) )
				all [ kept++ ] = one;

		all.cut ( kept );

	}

	bool forming_tear_cloth ( const physics::soft_rips& rips, forming_cloth& cloth );

	bool forming_known_cloth ( forming_cloth& out );

	void forming_keep_cloth ( const forming_cloth& made );

	void forming_fill_body ( const forming_model* from, forming_cloth& made );

	void forming_grow_hair ( const forming_model* from, forming_cloth& made );

	void forming_weave_cloth ( const forming_model* from, forming_cloth& made );

	void forming_forget ( const char* path );

	void forming_close ( );

	const forming_model& forming_model_of ( const char* path );

	void forming_read ( forming_model& made );

	void forming_make ( const forming_model& from, forming_form& made );

	void forming_split ( const forming_model& from, forming_form& made );

}