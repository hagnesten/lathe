#include "play/sloshing/sloshing.h"
#include "play/characters/characters.h"
#include "play/drawing/drawing.h"
#include "gpu/formats/formats.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"

void play::sloshing_tick ( world::world& in, float step ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.liquid_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			world::placed_transform placed = world::transforms_world ( in, one );
			lathe::liquid_3d liquid;
			slosh_state state;
			stock::list < uint8_t > bytes;

			world::cells_read ( in, one, in.types.liquid_3d, liquid );

			if ( !sloshing_read ( in, liquid, state ) ) {

				state.place = placed.position;
				state.up = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );

			}

			slosh_state was = state;

			sloshing_step ( liquid, placed, step, state );

			if ( liquid.state.slot != 0 && stock::bytes_equal ( &was, &state, sizeof ( state ) ) )
				continue;

			bytes.resize ( sizeof ( state ) );
			stock::bytes_copy ( bytes.data ( ), &state, sizeof ( state ) );
			characters_buffer_set ( in, one, in.types.liquid_3d, __builtin_offsetof ( lathe::liquid_3d, state ), bytes );

		}

	}

}

void play::sloshing_step ( const lathe::liquid_3d& of, const world::placed_transform& placed, float step, slosh_state& state ) {

	stock::vector3d moved = placed.position - state.place;
	stock::vector3 way = { static_cast < float > ( moved.x ), static_cast < float > ( moved.y ), static_cast < float > ( moved.z ) };
	stock::vector3 up = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );
	bool jumped = stock::length ( way ) > SLOSHING_JUMP;
	stock::vector3 speed = jumped ? stock::vector3 ( ) : way * ( 1.0f / step );
	stock::vector3 push = jumped ? stock::vector3 ( ) : ( speed - state.speed ) * ( 1.0f / step );
	float weight = stock::max ( SLOSHING_GRAVITY + push.y, SLOSHING_LIGHTEST );
	stock::vector2 wanted = stock::vector2 { push.x, push.z } * ( of.sway / weight );
	float steep = stock::length ( wanted ) / SLOSHING_STEEPEST;

	state.before = state.lean;
	state.lean = state.lean + stock::vector2 { up.x - state.up.x, up.z - state.up.z } * ( SLOSHING_DRAG * of.sway );
	state.place = placed.position;
	state.speed = speed;
	state.up = up;

	if ( steep > 1.0f )
		wanted = wanted * ( 1.0f / steep );

	float damping = stock::clamp ( of.damping, 0.0f, 0.99f );
	float swing = stock::max ( of.pace, 0.0f ) * 2.0f * stock::pi_float;
	float turn = swing * stock::sqrt ( 1.0f - damping * damping );
	float left = stock::exp ( -damping * swing * step );
	float across = stock::cos ( turn * step );
	float along = turn > 0.0f ? stock::sin ( turn * step ) / turn : step;
	stock::vector2 off = state.lean - wanted;

	state.lean = wanted + ( off * across + ( state.turning + off * ( damping * swing ) ) * along ) * left;
	state.turning = ( state.turning * across - ( off * ( swing * swing ) + state.turning * ( damping * swing ) ) * along ) * left;
	steep = stock::length ( state.lean ) / SLOSHING_STEEPEST;

	if ( steep > 1.0f )
		state.lean = state.lean * ( 1.0f / steep );

	if ( stock::length ( push ) == 0.0f && stock::length ( state.lean ) < SLOSHING_CALM && stock::length ( state.turning ) < SLOSHING_CALM * swing ) {

		state.lean = { };
		state.turning = { };

	}

}

bool play::sloshing_read ( const world::world& in, const lathe::liquid_3d& of, slosh_state& out ) {

	world::store_handle handle = world::cells_handle ( of.state );

	if ( world::store_size ( in.data, handle ) != static_cast < int32_t > ( sizeof ( out ) ) )
		return false;

	stock::bytes_copy ( &out, world::store_bytes ( in.data, handle ), sizeof ( out ) );

	return true;

}

void play::sloshing_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::liquid_3d liquid;
	slosh_state state;

	if ( !world::cells_read ( in, one, in.types.liquid_3d, liquid ) )
		return;

	sloshing_read ( in, liquid, state );

	stock::vector2 lean = state.before + ( state.lean - state.before ) * ( in.smooth ? stock::saturate ( in.smooth->blend ) : 1.0f );

	item.liquid = true;
	item.fill = stock::saturate ( liquid.fill );
	item.lean [ 0 ] = lean.x;
	item.lean [ 1 ] = lean.y;
	gpu::format_srgb_light ( &liquid.top.x, item.top );

}

void play::sloshing_gather ( world::world& in, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.liquid_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::mesh_3d mesh;
			graphics::mesh_item item;

			if ( world::world_has ( in, one, in.types.model_3d ) || !world::cells_read ( in, one, in.types.mesh_3d, mesh ) || !world::world_shown ( in, one ) )
				continue;

			item.shape = drawing_shape ( mesh.shape );
			item.metal = mesh.metal;
			item.rough = mesh.rough;
			gpu::format_srgb_light ( &mesh.color.x, item.color );

			if ( drawing_material ( in, one, item ) ) {

				item.metal = 1.0f;
				item.rough = 1.0f;

			}

			drawing_item_place ( in, one, origin, item );
			sloshing_drawn ( in, one, item );
			out.push ( item );

		}

	}

}