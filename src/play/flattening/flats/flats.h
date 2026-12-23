#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"

#define FLATS_LAYERS_MOST 32u
#define FLATS_CARDS_MOST 65536
#define FLATS_INNER_SHADE 0.82f

namespace play {

	struct flat_card {

		float x = 0.0f;
		float y = 0.0f;
		float wide = 1.0f;
		float high = 1.0f;
		bool flip_x = false;
		bool flip_y = false;
		int32_t quarter = 0;
		uint32_t index = 0;
		uint32_t columns = 1;
		uint32_t rows = 1;

	};

	bool flats_read ( const world::world& in, world::entity one, lathe::flat_3d& out, stock::text& relief );

	void flats_depth ( const world::world& in, world::entity one, const world::placed_transform& placed, graphics::mesh_item& item );

	void flats_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void flats_sprite ( const world::world& in, world::entity one, const world::placed_transform& placed, const lathe::flat_3d& flat, const stock::text& relief, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out );

	void flats_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const lathe::flat_3d& flat, const stock::text& relief, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out );

	void flats_card ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, float offset, graphics::mesh_item& item );

	stock::name flats_cut ( const flat_card& card, stock::name whole );

	void flats_layers ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, const lathe::flat_3d& flat, const char* picture, const stock::text& relief, const graphics::mesh_item& base, stock::list < graphics::mesh_item >& out );

	void flats_edges ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, float thickness, const graphics::mesh_item& base, stock::list < graphics::mesh_item >& out );

}