#include "net/prediction/shots/shots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool net::shots_wants ( const shot_log& log, const lathe::probe& what ) {

	return log.on && ( what.kind == lathe::PROBE_RAY || what.kind == lathe::PROBE_THROUGH );

}

net::shot net::shots_start ( int64_t tick, int32_t slot, float moment, const float* from, const float* direction, float distance, uint32_t layers ) {

	shot made;
	float size = stock::sqrt ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

	made.tick = tick;
	made.slot = slot;
	made.moment = stock::clamp ( moment, 0.0f, 1.0f );
	made.distance = distance;
	made.layers = layers;
	stock::bytes_copy ( made.from, from, 12 );

	for ( int32_t i = 0; i < 3 && size > 0.0f; i++ )
		made.direction [ i ] = direction [ i ] / size;

	return made;

}

void net::shots_near ( shot& one, const world::world& in, world::entity who, const double* place ) {

	const uint8_t* tag = world::world_read ( in, who, in.types.net_entity );
	shot_body made;

	if ( !tag )
		return;

	stock::bytes_copy ( &made.net, tag, 4 );
	stock::bytes_copy ( made.place, place, 24 );

	double far = shots_from_line ( one, made.place );
	int32_t at = one.bodies;

	while ( at > 0 && shots_from_line ( one, one.near [ at - 1 ].place ) > far )
		at--;

	if ( at == SHOTS_NEAR )
		return;

	if ( one.bodies < SHOTS_NEAR )
		one.bodies++;

	for ( int32_t i = one.bodies - 1; i > at; i-- )
		one.near [ i ] = one.near [ i - 1 ];

	one.near [ at ] = made;

}

void net::shots_land ( shot& one, const world::world& in, bool hit, const lathe::hit& found ) {

	one.hit = hit;

	if ( !hit )
		return;

	world::entity what;

	stock::bytes_copy ( &what, &found.what, 8 );
	stock::bytes_copy ( one.point, &found.point, 12 );

	const uint8_t* tag = nullptr;

	for ( ; what.valid ( ) && !tag; what = world::hierarchy_parent ( in, what ) )
		tag = in.types.net_entity >= 0 ? world::world_read ( in, what, in.types.net_entity ) : nullptr;

	if ( !tag )
		return;

	stock::bytes_copy ( &one.net, tag, 4 );
	stock::bytes_copy ( &one.owner, tag + 4, 4 );

}

void net::shots_add ( shot_log& of, shot& one ) {

	os::lock_hold held ( of.guard );

	one.order = 0;

	for ( const shot& before : of.kept )
		one.order += before.tick == one.tick && before.slot == one.slot ? 1 : 0;

	if ( of.kept.count ( ) >= SHOTS_KEPT )
		of.kept.remove ( 0 );

	of.kept.push ( one );

}

const net::shot* net::shots_match ( const shot_log& of, const shot& one ) {

	for ( const shot& other : of.kept )
		if ( other.tick == one.tick && other.slot == one.slot && other.order == one.order )
			return &other;

	return nullptr;

}

const net::shot_body* net::shots_body ( const shot& one, uint32_t net ) {

	for ( int32_t i = 0; i < one.bodies; i++ )
		if ( one.near [ i ].net == net )
			return &one.near [ i ];

	return nullptr;

}

double net::shots_from_line ( const shot& one, const double* place ) {

	double offset [ 3 ] = { };
	double along = 0.0;
	double size = 0.0;

	for ( int32_t i = 0; i < 3; i++ ) {

		offset [ i ] = place [ i ] - static_cast < double > ( one.from [ i ] );
		along += offset [ i ] * static_cast < double > ( one.direction [ i ] );

	}

	along = stock::clamp ( along, 0.0, static_cast < double > ( one.distance ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		double left = offset [ i ] - along * static_cast < double > ( one.direction [ i ] );

		size += left * left;

	}

	return stock::sqrt ( size );

}

double net::shots_rewound ( const shot& one ) {

	return static_cast < double > ( one.tick - 1 ) + static_cast < double > ( one.moment ) - one.seen;

}

net::shot_verdict net::shots_judge ( const shot& seen, const shot* ruled, int64_t server_tick ) {

	if ( !ruled )
		return { server_tick < seen.tick ? shot_ruling::WAITING : shot_ruling::UNMATCHED, 0.0 };

	if ( seen.hit == ruled->hit && seen.net == ruled->net )
		return { shot_ruling::AGREED, 0.0 };

	if ( ruled->limited )
		return { shot_ruling::TOO_OLD, ruled->seen - seen.seen };

	double shooter = 0.0;
	double target = 0.0;
	uint32_t net = seen.net != 0 ? seen.net : ruled->net;
	const shot_body* one = shots_body ( seen, net );
	const shot_body* other = shots_body ( *ruled, net );

	for ( int32_t i = 0; i < 3; i++ ) {

		double step = static_cast < double > ( seen.from [ i ] ) - static_cast < double > ( ruled->from [ i ] );
		double apart = one && other ? one->place [ i ] - other->place [ i ] : 0.0;

		shooter += step * step;
		target += apart * apart;

	}

	shooter = stock::sqrt ( shooter );
	target = stock::sqrt ( target );

	if ( shooter > SHOTS_APART && shooter >= target )
		return { shot_ruling::SHOOTER_APART, shooter };

	if ( target > SHOTS_APART )
		return { shot_ruling::TARGET_APART, target };

	return { shot_ruling::OTHER, 0.0 };

}