#include "play/zoning/zoning.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

void play::zoning_run ( world::world& in, shared_space& of, float step ) {

	int32_t slot = of.flat ? BODIES_ZONES_2D : BODIES_ZONES_3D;
	int32_t size = 0;
	const uint8_t* saved = bodies_saved ( in, slot, size );
	stock::list < world::entity > found;
	stock::list < zoning_record > before;
	stock::list < zoning_record > now;
	stock::list < physics::zone >& zones = of.zones;
	stock::list < uint8_t > bytes;

	zones.clear ( );
	of.zone_marks.clear ( );
	of.swells.clear ( );

	lathe::tick clock;
	double seconds = world::cells_resource ( in, in.types.tick, clock ) ? static_cast < double > ( clock.number ) * clock.step : 0.0;

	moving_gather ( in, of.flat ? in.types.force_zone_2d : in.types.force_zone_3d, found );
	before.resize ( size / static_cast < int32_t > ( sizeof ( zoning_record ) ) );
	stock::bytes_copy ( before.data ( ), saved, before.count ( ) * static_cast < int32_t > ( sizeof ( zoning_record ) ) );

	for ( world::entity one : found ) {

		physics::zone made;
		zoning_record record;

		if ( !zoning_read ( in, of, one, made ) )
			continue;

		record.key = bodies_key ( one );
		record.within = bodies_key ( enclosing_of ( in, one ) );
		record.hash = zoning_hash ( in, of, one, made );
		record.box = physics::zones_box ( of.space, made );

		swell waves;

		if ( !of.flat && made.kind == physics::zone_kind::WATER && swelling_read ( in, one, seconds, waves ) ) {

			waves.zone = zones.count ( );
			record.hash = stock::hash_bytes ( &seconds, sizeof ( seconds ), record.hash );
			of.swells.push ( waves );

		}

		zones.push ( made );
		now.push ( record );
		of.zone_marks.push ( record.hash );

	}

	for ( const swell& one : of.swells )
		zones [ one.zone ].swell = { &one, swelling_height };

	zoning_wake ( of, before, now, zones );

	for ( const physics::zone& one : zones )
		physics::zones_run ( of.space, one, step );

	bytes.add ( reinterpret_cast < const uint8_t* > ( now.data ( ) ), now.count ( ) * static_cast < int32_t > ( sizeof ( zoning_record ) ) );
	bodies_save ( in, slot, bytes );

	if ( !of.flat )
		zoning_winds ( in, of );

}

void play::zoning_winds ( const world::world& in, shared_space& of ) {

	stock::list < world::entity > found;
	bool everywhere = false;

	moving_gather ( in, in.types.wind_3d, found );

	for ( world::entity one : found ) {

		lathe::wind_3d wind;
		physics::zone made;
		world::placed_transform placed = enclosing_place ( in, one );

		world::cells_read ( in, one, in.types.wind_3d, wind );

		if ( wind.reach <= 0.0f && everywhere )
			continue;

		everywhere = everywhere || wind.reach <= 0.0f;

		stock::vector3 toward = stock::rotate ( stock::normalize ( placed.rotation ), { 0.0f, 0.0f, -1.0f } );
		float speed = stock::clamp ( wind.strength, 0.0f, 10.0f ) * stock::max ( wind.speed, 0.0f );
		float level = stock::sqrt ( toward.x * toward.x + toward.z * toward.z );

		if ( !( speed > 0.0f ) || ( level <= ZONING_NEAREST && wind.reach <= 0.0f ) )
			continue;

		made.frame = enclosing_find ( of, enclosing_of ( in, one ) );
		made.place.position = physics::frames_split ( placed.position, made.block );
		made.flow = level > ZONING_NEAREST ? stock::vector3 { toward.x * speed / level, 0.0f, toward.z * speed / level } : stock::vector3 { 0.0f, 0.0f, -speed };
		made.gust = stock::clamp ( wind.gusts, 0.0f, 1.0f );
		made.reach = stock::max ( wind.reach, 0.0f );
		made.outward = made.reach > 0.0f ? stock::clamp ( wind.outward, 0.0f, 1.0f ) : 0.0f;

		if ( made.reach <= 0.0f ) {

			made.place.position = { };
			made.block = { };

		}

		const float marks [ 12 ] = { made.flow.x, made.flow.y, made.flow.z, made.gust, made.reach, made.outward, made.place.position.x, made.place.position.y, made.place.position.z, made.block.x, made.block.y, made.block.z };

		of.zones.push ( made );
		of.zone_marks.push ( stock::hash_bytes ( marks, sizeof ( marks ) ) );

	}

}

void play::zoning_settings ( const world::world& in, world::entity one, bool flat, physics::zone& out ) {

	lathe::force_zone_3d what;

	if ( flat ) {

		lathe::force_zone_2d plain;

		stock::bytes_copy ( &plain, world::world_read ( in, one, in.types.force_zone_2d ), sizeof ( plain ) );
		what.kind = plain.kind;
		what.push = { plain.push.x, plain.push.y, 0.0f };
		what.pull = plain.pull;
		what.near = plain.near;
		what.fade = plain.fade;
		what.density = plain.density;
		what.flow = { plain.flow.x, plain.flow.y, 0.0f };
		what.drag = plain.drag;
		what.turn_drag = plain.turn_drag;
		what.layers = plain.layers;
		what.by_mass = plain.by_mass;

	} else {

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.force_zone_3d ), sizeof ( what ) );

	}

	out.kind = what.kind <= lathe::ZONE_CLIMB ? static_cast < physics::zone_kind > ( what.kind ) : physics::zone_kind::PUSH;
	out.push = { what.push.x, what.push.y, what.push.z };
	out.pull = what.pull;
	out.near = stock::max ( what.near, ZONING_NEAREST );
	out.fade = static_cast < int32_t > ( stock::min ( what.fade, static_cast < uint32_t > ( lathe::ZONE_FADE_SQUARE ) ) );
	out.density = stock::max ( what.density, 0.0f );
	out.flow = { what.flow.x, what.flow.y, what.flow.z };
	out.gust = stock::max ( what.gust, 0.0f );
	out.smash = what.smash;
	out.drag = stock::max ( what.drag, 0.0f );
	out.turn_drag = stock::max ( what.turn_drag, 0.0f );
	out.layers = what.layers;
	out.by_mass = what.by_mass;

}

bool play::zoning_read ( const world::world& in, const shared_space& of, world::entity one, physics::zone& out ) {

	zoning_settings ( in, one, of.flat, out );
	out.frame = enclosing_find ( of, enclosing_of ( in, one ) );

	if ( world::world_has ( in, one, of.flat ? in.types.collider_2d : in.types.collider_3d ) ) {

		out.body = sharing_find ( of, one );

		if ( out.body == SPACE_NONE )
			return false;

		out.block = of.space.bodies [ out.body ].block;
		out.place = of.space.bodies [ out.body ].place;

		return true;

	}

	world::placed_transform placed = enclosing_place ( in, one );

	out.place.position = physics::frames_split ( of.flat ? stock::vector3d { placed.position.x, placed.position.y, 0.0 } : placed.position, out.block );
	out.place.rotation = stock::normalize ( placed.rotation );

	return true;

}

uint64_t play::zoning_hash ( const world::world& in, const shared_space& of, world::entity one, const physics::zone& from ) {

	int32_t type = of.flat ? in.types.force_zone_2d : in.types.force_zone_3d;
	physics::bounds box = physics::zones_box ( of.space, from );
	uint64_t hash = stock::hash_bytes ( world::world_read ( in, one, type ), of.flat ? sizeof ( lathe::force_zone_2d ) : sizeof ( lathe::force_zone_3d ) );

	hash = stock::hash_bytes ( &from.place, sizeof ( from.place ), hash );

	if ( stock::length_squared ( from.block ) > 0.0f )
		hash = stock::hash_bytes ( &from.block, sizeof ( from.block ), hash );

	return stock::hash_bytes ( &box, sizeof ( box ), hash );

}

void play::zoning_wake ( shared_space& of, const stock::list < zoning_record >& before, const stock::list < zoning_record >& now, const stock::list < physics::zone >& zones ) {

	int32_t old = 0;

	auto wake_old = [ & ] {

		const zoning_record& was = before [ old ];

		physics::zones_wake_box ( of.space, enclosing_find ( of, moving_entity ( was.within ) ), was.box );

	};

	for ( int32_t i = 0; i <= now.count ( ); i++ ) {

		for ( ; old < before.count ( ) && ( i == now.count ( ) || before [ old ].key < now [ i ].key ); old++ )
			wake_old ( );

		if ( i == now.count ( ) )
			return;

		bool known = old < before.count ( ) && before [ old ].key == now [ i ].key;

		if ( known && before [ old ].hash == now [ i ].hash ) {

			old++;

			continue;

		}

		if ( known ) {

			wake_old ( );
			old++;

		}

		physics::zones_wake ( of.space, zones [ i ] );

	}

}