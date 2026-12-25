#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"
#include "sim/voxels/carving/carving.h"
#include "sim/voxels/covering/covering.h"
#include "sim/voxels/matter/matter.h"
#include "sim/voxels/parting/parting.h"

#define CARVING_SYSTEM "lathe_voxels"
#define CARVING_FORMS_MOST 128
#define CARVING_BOXES_MOST 64
#define CARVING_CELLS_MOST ( CHUNKS_MOST * CHUNKS_SIDE )
#define CARVING_SHOT_SHARE 0.2387f
#define CARVING_LIGHTEST 0.001f

namespace play {

	struct carving_kit {

		stock::text full;
		sim::matter_kit kit;
		uint64_t stamp = 0;
		stock::text problem;

	};

	struct carving_form {

		uint64_t key = 0;
		stock::shared < physics::mesh > ground;
		stock::list < physics::bounds > boxes;

	};

	struct carving_shelf {

		stock::list < carving_kit* > kits;
		stock::list < carving_form > forms;

	};

	struct carving_hold {

		carving_shelf* open = nullptr;
		stock::spin guard;

	};

	struct carving_volume {

		lathe::voxels_3d rule;
		world::placed_transform placed;
		sim::chunk_place cells;
		float wide = 0.1f;
		bool kept = false;
		stock::list < uint8_t > bytes;
		sim::chunk_grid grid;

	};

	struct carving_edit {

		world::entity into;
		uint32_t shape = lathe::CARVE_BALL;
		stock::vector3d at;
		stock::vector3d to;
		stock::quaternion turn;
		stock::vector3 half;
		float radius = 0.0f;
		bool fills = false;
		bool struck = false;
		uint32_t kind = 0;
		float power = 0.0f;

	};

	extern carving_hold carving_now;

	void carving_add ( world::schedule& plan, const world::type_registry* types );

	void carving_close ( );

	void carving_forget ( const stock::text& full );

	carving_shelf& carving_get ( );

	const carving_kit* carving_kit_find ( const char* path );

	bool carving_look_up ( const world::world& in, world::entity one, carving_volume& out );

	bool carving_open ( const world::world& in, world::entity one, carving_volume& out, bool first = false );

	bool carving_shared ( const world::world& in, world::entity one );

	bool carving_follows ( const world::world& in );

	uint64_t carving_mark ( const world::world& in, const carving_volume& of );

	uint64_t carving_hash ( const world::world& in, world::entity one );

	bool carving_find ( const world::world& in, world::entity one, carving_form& out );

	void carving_make ( const carving_volume& of, carving_form& out );

	void carving_boxes ( const carving_volume& of, stock::list < physics::bounds >& out );

	void carving_coarser ( stock::list < uint8_t >& bytes );

	bool carving_moves ( const world::world& in, world::entity one );

	bool carving_shapes ( const world::world& in, world::entity one, physics::space& into, stock::list < physics::shape >& out );

	stock::vector3 carving_into ( const carving_volume& of, stock::vector3d point );

	stock::vector3d carving_out ( const carving_volume& of, stock::vector3 cells );

	bool carving_shape_of ( const carving_volume& of, const carving_edit& edit, const uint32_t* strengths, sim::carve_shape& out );

	void carving_edits ( const world::world& in, const shared_space& of, stock::list < carving_edit >& out );

	void carving_tick ( world::system_context& context );

	void carving_change ( world::world& in, world::entity one, const stock::list < carving_edit >& edits, const shared_space* of );

	uint32_t carving_sides ( const carving_volume& of );

	float carving_weight ( const carving_volume& of, const sim::matter_kit& kit, const int32_t* counts );

	int32_t carving_part ( world::world& in, world::entity one, carving_volume& of, const sim::matter_kit& kit, const shared_space* space, sim::carve_tally& gone );

	world::entity carving_spawn ( world::world& in, world::entity from, const carving_volume& of, const sim::matter_kit& kit, const sim::part_piece& piece, const stock::list < uint8_t >& bytes, const shared_space* space );

	bool carving_keep ( world::world& in, world::entity one, const carving_volume& of );

	void carving_clear ( world::world& in, const stock::list < world::entity >& all );

}