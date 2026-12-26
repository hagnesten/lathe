#include "physics/soft/blowing/blowing.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/soft/pressing/pressing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void physics::blowing_gather ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const soft_state& of, float step, soft_run& run ) {

	bounds box = softness_box ( of, 0.0f );

	run.airs.clear ( );
	run.pulls.clear ( );

	run.airs.fill ( blowing_parts ( form ), { { }, rule.air } );

	for ( zone one : zones ) {

		if ( one.kind == zone_kind::CLIMB || one.frame != rule.frame || !( one.layers >> rule.layer & 1u ) || !bounds_overlap ( box, zones_box ( in, one ) ) )
			continue;

		one.place.position = one.place.position + ( one.block - of.from );
		one.block = of.from;

		if ( one.kind == zone_kind::WATER )
			blowing_sink ( in, form, one, of, step, run );
		else
			blowing_pull ( in, form, rule, one, of, step, run );

	}

}

stock::vector3 physics::blowing_wind ( const zone& from, stock::vector3 flow, stock::vector3 at, double time ) {

	float speed = stock::length ( flow );

	if ( !( speed > 0.0f ) || !( from.gust > 0.0f ) )
		return flow;

	stock::vector3 side = stock::any_perpendicular ( flow / speed );
	stock::vector3 up = stock::cross ( flow / speed, side );
	double gone = time * static_cast < double > ( speed ) - static_cast < double > ( stock::dot ( from.block, flow ) / speed + from.block.x + from.block.y + from.block.z );
	float slow = blowing_wave ( flow, speed, at, gone, BLOWING_LONG );
	float fast = blowing_wave ( flow, speed, at + up, gone, BLOWING_SHORT );

	return flow + ( flow * slow + ( side * slow + up * fast ) * speed ) * ( from.gust * BLOWING_SHARE );

}

stock::vector3 physics::blowing_around ( const zone& from, stock::vector3 flow, stock::vector3 at, double time ) {

	stock::vector3 wind = blowing_wind ( from, flow, at, time );

	if ( !( from.reach > 0.0f ) )
		return wind;

	stock::vector3 away = at - from.place.position;
	float share = stock::clamp ( 1.0f - stock::length_squared ( away ) / ( from.reach * from.reach ), 0.0f, 1.0f );
	stock::vector3 level = { away.x, 0.0f, away.z };

	level = level * ( stock::length ( flow ) / stock::max ( stock::length ( level ), BLOWING_CALM * from.reach ) );

	return ( wind + ( level - flow ) * from.outward ) * ( share * share );

}

float physics::blowing_wave ( stock::vector3 flow, float speed, stock::vector3 at, double gone, float length ) {

	double passed = stock::fraction ( gone / static_cast < double > ( length ) );

	return stock::sin ( ( ( stock::dot ( at, flow ) / speed + at.x + at.y + at.z ) / length - static_cast < float > ( passed ) ) * 2.0f * stock::pi_float );

}

bool physics::blowing_inside ( const space& in, const zone& of, stock::vector3 at ) {

	if ( of.body == SPACE_NONE )
		return true;

	const body& held = in.bodies [ of.body ];

	for ( int32_t p = 0; p < pieces_count ( in, held ); p++ ) {

		press_piece piece;
		stock::vector3 normal;
		float apart = 0.0f;

		piece.form = &pieces_at ( in, held, p );
		piece.solid = space_hull_of ( in, *piece.form );

		if ( piece.form->kind != shape_kind::MESH && pressing_feel ( piece, press_spot ( ), pose_point_back ( pose_multiply ( bodies_pose ( held, of.block ), piece.form->offset ), at ), 0.0f, normal, apart ) )
			return true;

	}

	return false;

}

void physics::blowing_sink ( const space& in, const soft_form& form, const zone& from, const soft_state& of, float step, soft_run& run ) {

	water_line line = zones_surface ( in, from );
	stock::vector3 flow = pose_vector ( from.place, from.flow );
	stock::vector3 gravity = space_pull ( in, from.frame, of.from, 1.0f );

	for ( int32_t i = 0; i < blowing_parts ( form ); i++ ) {

		stock::vector3 at = blowing_middle ( form, i, of.points );

		if ( stock::dot ( line.up, at ) < line.height && blowing_inside ( in, from, at ) )
			run.airs [ i ] = { flow, from.density };

	}

	if ( !form.cells.empty ( ) )
		run.pulls.resize ( of.points.count ( ) );

	for ( const soft_cell& cell : form.cells ) {

		stock::vector3 at = ( of.points [ cell.points [ 0 ] ] + of.points [ cell.points [ 1 ] ] + of.points [ cell.points [ 2 ] ] + of.points [ cell.points [ 3 ] ] ) * 0.25f;

		if ( stock::dot ( line.up, at ) >= line.height || !blowing_inside ( in, from, at ) )
			continue;

		for ( int32_t point : cell.points ) {

			float grip = from.density * cell.volume * 0.25f * form.light [ point ];
			float held = grip * from.drag / ( 1.0f + grip * from.drag * step );

			run.pulls [ point ] = run.pulls [ point ] - gravity * grip + ( flow - of.velocities [ point ] ) * held;

		}

	}

}

void physics::blowing_pull ( const space& in, const soft_form& form, const soft_rule& rule, const zone& from, const soft_state& of, float step, soft_run& run ) {

	stock::vector3 flow = pose_vector ( from.place, from.flow );
	float held = from.drag / ( 1.0f + from.drag * step );
	float mass = 0.0f;

	for ( int32_t i = 0; i < blowing_parts ( form ) && stock::length ( flow ) > 0.0f; i++ ) {

		stock::vector3 at = blowing_middle ( form, i, of.points );

		if ( blowing_inside ( in, from, at ) )
			run.airs [ i ].wind = run.airs [ i ].wind + blowing_around ( from, flow, at, rule.time );

	}

	run.gusty = run.gusty || ( from.gust > 0.0f && rule.air > 0.0f && stock::length ( flow ) > 0.0f );
	run.pulls.resize ( of.points.count ( ) );

	for ( float light : form.light )
		mass += light > 0.0f ? 1.0f / light : 0.0f;

	for ( int32_t i = 0; i < of.points.count ( ) && mass > 0.0f; i++ )
		if ( blowing_inside ( in, from, of.points [ i ] ) )
			run.pulls [ i ] = run.pulls [ i ] + zones_force ( from, of.points [ i ], mass ) / mass + ( flow - of.velocities [ i ] ) * held;

}

int32_t physics::blowing_parts ( const soft_form& form ) {

	return form.hair.points > 0 ? form.links.count ( ) : form.faces.count ( );

}

stock::vector3 physics::blowing_middle ( const soft_form& form, int32_t part, const stock::list < stock::vector3 >& points ) {

	if ( form.hair.points > 0 )
		return ( points [ form.links [ part ].points [ 0 ] ] + points [ form.links [ part ].points [ 1 ] ] ) * 0.5f;

	const soft_face& face = form.faces [ part ];

	return ( points [ face.points [ 0 ] ] + points [ face.points [ 1 ] ] + points [ face.points [ 2 ] ] ) / 3.0f;

}