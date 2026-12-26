#pragma once

#include "graphics/baked/shapes/shapes.h"
#include "graphics/stills/paths/paths.h"
#include "graphics/stills/scenes/scenes.h"
#include "jobs/pool/pool.h"
#include "models/packing/packing.h"
#include "models/unfolding/unfolding.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/names/names.h"
#include "stock/threading/atomic/atomic.h"

#define BAKING_NONE -1
#define BAKING_GAP 1
#define BAKING_SHRINK 0.85f
#define BAKING_TRIES 64
#define BAKING_REACH 1.5f
#define BAKING_PROBES 32
#define BAKING_BEHIND 0.25f
#define BAKING_SPREAD 2
#define BAKING_PASSES 4
#define BAKING_DOUBT 8.0f
#define BAKING_INSIDE 0.05f
#define BAKING_INSIDE_MOST 0.1f
#define BAKING_FILLS 8
#define BAKING_WHOLE 65535.0f
#define BAKING_LAMP_RAYS 64
#define BAKING_PAGES_MOST 16
#define BAKING_TEXELS_MOST 134217728ll

namespace graphics {

	struct baked_light {

		int32_t width = 0;
		int32_t height = 0;
		int32_t pages = 1;
		float fine = 0.0f;
		stock::list < baked_shape > shapes;
		stock::list < baked_item > items;
		stock::list < uint32_t > corners;
		stock::list < uint8_t > leaves;
		stock::list < uint64_t > lamps;
		stock::list < baked_grid > grids;
		stock::list < uint32_t > dots;
		stock::list < stock::vector3 > texels;

	};

	struct bake_source {

		uint64_t key = 0;
		mesh_item item;
		float finer = 1.0f;

	};

	struct bake_order {

		stock::text root;
		float fine = 8.0f;
		int32_t samples = 256;
		int32_t bounces = 6;
		int32_t most = 4096;
		int32_t pages = 1;
		uint64_t seed = 1;
		bool smooth = true;
		mesh_light light;
		stock::list < bake_source > sources;
		stock::list < baked_grid > grids;
		stock::atomic < int32_t > stopping;
		stock::atomic < int64_t > done;
		stock::atomic < int64_t > total;

	};

	struct bake_layout {

		models::unfolded parts;
		stock::list < stock::vector3 > corners;
		bool failed = false;

	};

	struct bake_placed {

		int32_t source = 0;
		int32_t shape = 0;
		int32_t first = 0;
		int32_t rects = 0;
		stock::matrix4 place;

	};

	struct bake_texel {

		int32_t triangle = BAKING_NONE;
		int32_t piece = BAKING_NONE;
		float u = 0.0f;
		float v = 0.0f;
		float off = BAKING_REACH;
		float unsure = 0.0f;
		bool behind = false;
		stock::vector3 light;

	};

	struct baking {

		bake_order* order = nullptr;
		baked_light* out = nullptr;
		still_scene scene;
		stock::list < bake_layout > layouts;
		stock::list < bake_placed > placed;
		stock::list < models::pack_rect > rects;
		stock::list < float > steps;
		stock::list < int32_t > lamps;
		stock::list < bake_texel > texels;
		stock::vector2 strengths [ PATHS_ACROSS * PATHS_ACROSS ];

	};

	struct bake_rows {

		baking* work = nullptr;

		void operator ( ) ( const jobs::piece& part ) const;

	};

	struct bake_shade {

		stock::vector3 light;
		float unsure = 0.0f;

	};

	struct bake_smooth {

		const baking* work = nullptr;
		const stock::list < bake_shade >* from = nullptr;
		stock::list < bake_shade >* into = nullptr;
		int32_t apart = 1;

		void operator ( ) ( const jobs::piece& part ) const;

	};

	bool baking_make ( bake_order& order, jobs::pool& on, baked_light& out, stock::text& why );

	int32_t baking_shape ( baking& work, const mesh_item& item );

	void baking_corners ( baking& work, const mesh_item& item, baked_shape& shape, stock::list < stock::vector3 >& corners );

	void baking_add ( baking& work, int32_t source );

	bool baking_lay ( baking& work );

	void baking_place ( baking& work, const bake_placed& one );

	void baking_cover ( baking& work, int32_t triangle, int32_t piece, const stock::vector2* corners );

	float baking_nearest ( const stock::vector2* corners, stock::vector2 at, float& u, float& v );

	void baking_spot ( const baking& work, const bake_texel& texel, path_place& out );

	stock::vector3 baking_around ( stock::vector3 normal, stock::vector3 faces, stock::random_state& random );

	void baking_lamps ( baking& work );

	stock::vector3 baking_aside ( const baking& work, const path_place& spot, float step, stock::random_state& random );

	void baking_lamp ( const baking& work, const mesh_lamp& lamp, const path_place& spot, stock::random_state& random, bake_texel& texel );

	void baking_gather ( const baking& work, int64_t number, bake_texel& texel );

	void baking_fill ( baking& work );

	void baking_even ( const baking& work, jobs::pool& on );

	float baking_unsure ( const baking& work, const stock::list < bake_shade >& from, int32_t x, int32_t y );

}