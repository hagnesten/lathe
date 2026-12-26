#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/positions/positions.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/meshes/meshes.h"
#include "graphics/sheets/sheets.h"
#include "play/forming/forming.h"
#include "world/links/transforms/transforms.h"
#include "world/world/world.h"

#define GROUND_LOOKS_SIDE 64
#define GROUND_LOOKS_MOST 1024
#define GROUND_LOOKS_NEAR 1.5f
#define GROUND_LOOKS_ROUGH 0.9f

namespace play {

	struct ground_piece {

		int32_t level = 0;
		int32_t x = 0;
		int32_t z = 0;

	};

	struct ground_look {

		uint64_t mark = 0;
		uint64_t key = 0;
		uint64_t used = 0;
		ground_piece at;
		stock::shared < graphics::mesh_sheet > sheet;

	};

	struct ground_looks_shelf {

		stock::list < ground_look > looks;
		uint64_t used = 0;

	};

	struct ground_looks_hold {

		ground_looks_shelf* open = nullptr;
		stock::spin guard;

	};

	struct ground_samples {

		int32_t columns = 0;
		int32_t rows = 0;
		stock::list < int32_t > across;
		stock::list < int32_t > down;
		stock::list < float > heights;
		stock::list < uint8_t > holes;

	};

	extern ground_looks_hold ground_looks_now;

	void ground_looks_close ( );

	bool ground_looks_place ( const world::world& in, world::entity one, world::placed_transform& placed, stock::vector3& size, stock::shared < forming_relief >& relief );

	void ground_looks_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void ground_looks_split ( const forming_relief& of, stock::vector3 size, stock::vector3 eye, ground_piece at, stock::list < ground_piece >& out );

	void ground_looks_find ( const forming_relief& of, stock::vector3 size, ground_piece at, stock::shared < graphics::mesh_sheet >& out );

	void ground_looks_sample ( const forming_relief& of, ground_piece at, ground_samples& out );

	uint64_t ground_looks_key ( const forming_relief& of, stock::vector3 size, ground_piece at, const ground_samples& samples );

	void ground_looks_make ( const forming_relief& of, stock::vector3 size, const ground_samples& samples, graphics::mesh_sheet& out );

	void ground_looks_keep ( ground_looks_shelf& into, const ground_look& made );

}