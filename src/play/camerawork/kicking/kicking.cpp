#include "play/camerawork/kicking/kicking.h"
#include "play/camerawork/shaking/shaking.h"
#include "play/camerawork/shots/shots.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::kicking_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, KICKING_SYSTEM ) >= 0 )
		return;

	const int32_t reads [ 10 ] = { types->tick, types->jolt, types->parent, types->children, types->position, types->rotation, types->scale, types->position_2d, types->rotation_2d, types->scale_2d };
	world::system_record made;

	made.name = stock::text ( KICKING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = kicking_tick;
	made.module = -1;

	for ( int32_t type : reads )
		made.reads.push ( type );

	made.writes.push ( types->kick );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::kicking_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.kick, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::kick kick;

			stock::bytes_copy ( &kick, world::world_read ( in, one, in.types.kick ), sizeof ( kick ) );

			if ( kicking_advance ( kick, shaking_jolted ( in, one ), step ) )
				stock::bytes_copy ( world::world_write ( in, one, in.types.kick ), &kick, sizeof ( kick ) );

		}

	}

}

bool play::kicking_advance ( lathe::kick& one, float jolted, float step ) {

	if ( jolted > 0.0f ) {

		lathe::vector3 moved;
		lathe::vector3 turned;

		if ( one.strength > 0.0f )
			kicking_at ( one, one.age, moved, turned );

		one.moved = moved;
		one.turned = turned;
		one.strength = stock::min ( jolted, 1.0f );
		one.age = 0.0f;

		return true;

	}

	if ( !( one.strength > 0.0f ) )
		return false;

	one.age += step;

	if ( one.age < one.lasts )
		return true;

	one.strength = 0.0f;
	one.age = 0.0f;
	one.moved = lathe::vector3 ( );
	one.turned = lathe::vector3 ( );

	return true;

}

void play::kicking_at ( const lathe::kick& one, float age, lathe::vector3& moved, lathe::vector3& turned ) {

	float part = one.lasts > 0.0f ? stock::clamp ( age / one.lasts, 0.0f, 1.0f ) : 1.0f;
	float left = ( 1.0f - part ) * ( 1.0f - part );
	float reach = one.reach * one.strength;
	float turn = one.turn * one.strength;

	moved.x = lathe::curve_level ( one.across, part ) * reach + one.moved.x * left;
	moved.y = lathe::curve_level ( one.up, part ) * reach + one.moved.y * left;
	moved.z = -lathe::curve_level ( one.forward, part ) * reach + one.moved.z * left;
	turned.x = lathe::curve_level ( one.tilt, part ) * turn + one.turned.x * left;
	turned.y = lathe::curve_level ( one.swing, part ) * turn + one.turned.y * left;
	turned.z = lathe::curve_level ( one.roll, part ) * turn + one.turned.z * left;

}

void play::kicking_frame ( const world::world& in, world::entity one, stock::vector3d& place, stock::quaternion& turn ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.kick );
	const uint8_t* seen = world::resource_read ( in, in.types.view );
	lathe::kick kick;
	lathe::view facts;
	lathe::vector3 moved;
	lathe::vector3 turned;

	if ( !cell || !seen )
		return;

	stock::bytes_copy ( &kick, cell, sizeof ( kick ) );
	stock::bytes_copy ( &facts, seen, sizeof ( facts ) );

	if ( !( kick.strength > 0.0f ) )
		return;

	kicking_at ( kick, kick.age + ( facts.blend - 1.0f ) * shots_step_of ( in ), moved, turned );
	place = stock::offset ( place, stock::rotate ( turn, stock::vector3 { moved.x, moved.y, moved.z } ) );
	turn = stock::normalize ( turn * stock::axis_angle ( stock::vector3 { 1.0f, 0.0f, 0.0f }, turned.x ) );
	turn = stock::normalize ( turn * stock::axis_angle ( stock::vector3 { 0.0f, 1.0f, 0.0f }, turned.y ) );
	turn = stock::normalize ( turn * stock::axis_angle ( stock::vector3 { 0.0f, 0.0f, 1.0f }, turned.z ) );

}