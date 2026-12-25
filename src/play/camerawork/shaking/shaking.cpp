#include "play/camerawork/shaking/shaking.h"
#include "play/camerawork/shots/shots.h"
#include "world/events/events.h"
#include "world/links/smoothing/smoothing.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::shaking_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, SHAKING_SYSTEM ) >= 0 )
		return;

	const int32_t reads [ 10 ] = { types->tick, types->jolt, types->parent, types->children, types->position, types->rotation, types->scale, types->position_2d, types->rotation_2d, types->scale_2d };
	world::system_record made;

	made.name = stock::text ( SHAKING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = shaking_tick;
	made.module = -1;

	for ( int32_t type : reads )
		made.reads.push ( type );

	made.writes.push ( types->shake );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::shaking_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.shake, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::shake shake;

			stock::bytes_copy ( &shake, world::world_read ( in, one, in.types.shake ), sizeof ( shake ) );

			float left = stock::clamp ( stock::max ( shake.amount - shake.fade * step, 0.0f ) + shaking_jolted ( in, one ), 0.0f, 1.0f );

			if ( left == shake.amount )
				continue;

			shake.amount = left;
			stock::bytes_copy ( world::world_write ( in, one, in.types.shake ), &shake, sizeof ( shake ) );

		}

	}

}

float play::shaking_jolted ( const world::world& in, world::entity one ) {

	int32_t count = 0;
	const uint8_t* events = world::events_read ( in, in.types.jolt, count );
	float sum = 0.0f;

	if ( count == 0 )
		return 0.0f;

	stock::vector3d place = world::transforms_world ( in, one ).position;

	for ( int32_t e = 0; e < count; e++ ) {

		lathe::jolt jolt;

		stock::bytes_copy ( &jolt, events + e * sizeof ( jolt ), sizeof ( jolt ) );

		float away = stock::length ( stock::relative ( place, stock::precise ( stock::vector3 { jolt.at.x, jolt.at.y, jolt.at.z } ) ) );

		sum += jolt.strength * ( jolt.radius > 0.0f ? stock::max ( 1.0f - away / jolt.radius, 0.0f ) : 1.0f );

	}

	return sum;

}

float play::shaking_noise ( double at, uint32_t line ) {

	double low = stock::floor ( at );
	float part = shots_ease ( static_cast < float > ( at - low ) );
	float ends [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		ends [ i ] = static_cast < float > ( stock::hash_fold ( stock::hash_of ( static_cast < int64_t > ( low ) + i ), line ) >> 40 ) / 8388607.5f - 1.0f;

	return ends [ 0 ] + ( ends [ 1 ] - ends [ 0 ] ) * part;

}

void play::shaking_frame ( const world::world& in, world::entity one, stock::vector3d& place, stock::quaternion& turn ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.shake );
	const uint8_t* seen = world::resource_read ( in, in.types.view );
	lathe::shake shake;
	lathe::view facts;

	if ( !cell || !seen )
		return;

	stock::bytes_copy ( &shake, cell, sizeof ( shake ) );
	stock::bytes_copy ( &facts, seen, sizeof ( facts ) );

	if ( !( shake.amount > 0.0f ) )
		return;

	float amount = shake.amount * shake.amount;
	double at = facts.time * shake.speed;
	stock::vector3 moved = { shake.reach.x * amount * shaking_noise ( at, 1 ), shake.reach.y * amount * shaking_noise ( at, 2 ), shake.reach.z * amount * shaking_noise ( at, 3 ) };

	place = stock::offset ( place, stock::rotate ( turn, moved ) );

	for ( uint32_t i = 0; i < 3; i++ ) {

		stock::vector3 axis = { i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f };

		turn = stock::normalize ( turn * stock::axis_angle ( axis, shake.turn * amount * shaking_noise ( at, 4 + i ) ) );

	}

}