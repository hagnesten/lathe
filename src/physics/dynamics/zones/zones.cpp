#include "physics/dynamics/zones/zones.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/queries/queries.h"
#include "stock/math/scalar/scalar.h"

physics::bounds physics::zones_box ( const space& in, const zone& of ) {

	if ( of.body != SPACE_NONE )
		return in.bodies [ of.body ].box;

	if ( of.reach > 0.0f )
		return bounds_shifted ( bounds_grow ( bounds_add ( bounds ( ), of.place.position ), of.reach ), of.block );

	bounds all;

	stock::swap ( all.least, all.most );

	return all;

}

physics::water_line physics::zones_surface ( const space& in, const zone& of ) {

	water_line line;
	stock::vector3 top;

	if ( of.body != SPACE_NONE ) {

		body level = in.bodies [ of.body ];

		level.place = pose ( );
		top.y = pieces_bounds ( in, level ).most.y;

	}

	line.up = pose_vector ( of.place, { 0.0f, 1.0f, 0.0f } );
	line.height = stock::dot ( line.up, pose_point ( of.place, top ) );

	return line;

}

void physics::zones_inside ( const space& in, const zone& of, stock::list < int32_t >& out ) {

	query_filter filter;
	stock::list < int32_t > found;

	out.clear ( );
	filter.layers = of.layers;
	filter.skip = of.body;
	filter.frame = of.frame;

	if ( of.body == SPACE_NONE ) {

		for ( int32_t i = 0; i < in.bodies.count ( ); i++ )
			if ( in.bodies [ i ].frame == of.frame && queries_accepts ( in, i, filter ) )
				out.push ( i );

		return;

	}

	const body& held = in.bodies [ of.body ];

	filter.block = held.block;

	for ( int32_t p = 0; p < pieces_count ( in, held ); p++ ) {

		const shape& form = pieces_at ( in, held, p );

		if ( form.kind == shape_kind::MESH )
			continue;

		queries_overlap ( in, form, space_hull_of ( in, form ), held.place, filter, found );

		for ( int32_t i : found )
			if ( !out.has ( i ) )
				out.push ( i );

	}

}

void physics::zones_wake ( space& in, const zone& of ) {

	stock::list < int32_t > inside;

	zones_inside ( in, of, inside );

	for ( int32_t i : inside )
		space_wake ( in, i );

}

void physics::zones_wake_box ( space& in, int32_t frame, const bounds& box ) {

	stock::list < int32_t > found;

	tree_query ( space_tree ( in, frame ), box, found );

	for ( int32_t i : found )
		if ( bounds_overlap ( in.bodies [ i ].box, box ) )
			space_wake ( in, i );

}

bool physics::zones_swelled ( const body& one, const zone& of, float step, water_line& line, stock::vector3& flow ) {

	stock::vector3 middle = bodies_center ( one, of.block );
	stock::vector3 half = ( one.box.most - one.box.least ) * 0.25f;
	double x = static_cast < double > ( of.block.x ) + static_cast < double > ( middle.x );
	double z = static_cast < double > ( of.block.z ) + static_cast < double > ( middle.z );
	float wide = stock::max ( half.x, 0.05f );
	float deep = stock::max ( half.z, 0.05f );
	float now = 0.0f;
	float before = 0.0f;
	float sides [ 4 ] = { };

	if ( !of.swell.height ( of.swell.of, x, z, 0.0f, now ) || !of.swell.height ( of.swell.of, x, z, step, before ) )
		return false;

	for ( float& side : sides )
		side = now;

	of.swell.height ( of.swell.of, x - static_cast < double > ( wide ), z, 0.0f, sides [ 0 ] );
	of.swell.height ( of.swell.of, x + static_cast < double > ( wide ), z, 0.0f, sides [ 1 ] );
	of.swell.height ( of.swell.of, x, z - static_cast < double > ( deep ), 0.0f, sides [ 2 ] );
	of.swell.height ( of.swell.of, x, z + static_cast < double > ( deep ), 0.0f, sides [ 3 ] );

	stock::vector3 top = { middle.x, of.place.position.y + ( sides [ 0 ] + sides [ 1 ] + sides [ 2 ] + sides [ 3 ] ) * 0.25f, middle.z };

	line.up = stock::normalize ( stock::vector3 { ( sides [ 0 ] - sides [ 1 ] ) / ( wide * 2.0f ), 1.0f, ( sides [ 2 ] - sides [ 3 ] ) / ( deep * 2.0f ) } );
	line.height = stock::dot ( line.up, top );

	if ( step > 0.0f )
		flow = flow + pose_vector ( pose { { }, stock::conjugate ( of.place.rotation ) }, { 0.0f, ( now - before ) / step, 0.0f } );

	return true;

}

void physics::zones_run ( space& in, const zone& of, float step ) {

	stock::list < int32_t > inside;
	water_line line = zones_surface ( in, of );

	zones_inside ( in, of, inside );

	for ( int32_t i : inside )
		if ( in.bodies [ i ].kind == body_kind::DYNAMIC && !in.bodies [ i ].sleeping ) {

			zone moved = of;
			water_line here = line;

			if ( !of.swell.height )
				zones_push ( in, in.bodies [ i ], of, line, step );
			else if ( zones_swelled ( in.bodies [ i ], of, step, here, moved.flow ) )
				zones_push ( in, in.bodies [ i ], moved, here, step );

		}

}

stock::vector3 physics::zones_force ( const zone& of, stock::vector3 at, float mass ) {

	stock::vector3 force;

	if ( of.kind == zone_kind::DRAW ) {

		stock::vector3 way = of.place.position - at;
		float distance = stock::length ( way );
		float eased = stock::min ( distance, of.near );
		float strength = of.pull;

		for ( int32_t i = 0; i < of.fade && distance > of.near; i++ )
			strength *= of.near / distance;

		if ( eased > 0.0f )
			force = way * ( strength * eased / ( of.near * distance ) );

	} else {

		force = pose_vector ( of.place, of.push );

	}

	return of.by_mass ? force * mass : force;

}

void physics::zones_push ( const space& in, body& one, const zone& of, const water_line& line, float step ) {

	if ( of.kind == zone_kind::CLIMB )
		return;

	float grip = 1.0f;
	stock::vector3 center = bodies_center ( one, of.block );
	stock::vector3 force;

	if ( of.kind == zone_kind::WATER ) {

		sunk under = zones_sunk ( in, one, of.block, line );

		if ( !( under.volume > 0.0f ) )
			return;

		grip = of.density * under.volume / one.mass;
		force = space_pull ( in, of.frame, bodies_center ( one, { } ), 1.0f ) * ( -of.density * under.volume );
		one.torque = one.torque + stock::cross ( under.center - center, force );

	} else {

		force = zones_force ( of, center, one.mass );

	}

	float held = grip * of.drag / ( 1.0f + grip * of.drag * step );
	float turned = grip * of.turn_drag * step;

	one.force = one.force + force + ( pose_vector ( of.place, of.flow ) - one.velocity ) * ( held * one.mass );
	one.angular_velocity = one.angular_velocity / ( 1.0f + turned );

}

physics::sunk physics::zones_sunk ( const space& in, const body& one, stock::vector3 block, const water_line& line ) {

	sunk all;

	for ( int32_t p = 0; p < pieces_count ( in, one ); p++ ) {

		const shape& form = pieces_at ( in, one, p );
		sunk under = sinking_shape ( form, space_hull_of ( in, form ), bodies_pose ( one, block ), line );

		all.center = all.center + under.center * under.volume;
		all.volume += under.volume;

	}

	if ( all.volume > 0.0f )
		all.center = all.center / all.volume;

	return all;

}