#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/shelf/shelf.h"

namespace play {

	void characters_tick ( world::world& in, float step );

	void characters_remember ( world::world& in );

	void characters_gather ( world::world& in, int32_t type, stock::list < world::entity >& out );

	void characters_one ( world::world& in, world::entity one, float step, animation::animator_scratch& scratch, animation::animator_output& out );

	const animation::shelf_model* characters_model ( const world::world& in, world::entity one );

	bool characters_pose_read ( const world::world& in, world::entity one, const animation::skeleton& bones, animation::pose& out );

	void characters_pose_write ( world::world& in, world::entity one, const animation::pose& posed, stock::vector3 moved );

	void characters_input_read ( const world::world& in, const uint8_t* cell, animation::animator_input& out );

	void characters_input_write ( world::world& in, world::entity one, const animation::animator_input& from );

	void characters_text_set ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::text& value );

	void characters_move ( world::world& in, world::entity one, stock::vector3 moved );

	void characters_heard ( world::world& in, world::entity one, const stock::list < animation::animator_heard >& heard );

	void characters_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item );

}