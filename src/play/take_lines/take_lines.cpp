#include "play/take_lines/take_lines.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/taking/taking.h"
#include "stock/math/scalar/scalar.h"

bool play::take_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	taking_one of;
	double first = 0.0;
	double last = 0.0;

	out.clear ( );

	if ( !taking_look_up ( in, one, of ) )
		return false;

	const physics::take& made = *of.made.get ( );
	world::placed_transform at = enclosing_place ( in, one );

	if ( !of.what.begun ) {

		of.what.place = { at.position.x, at.position.y, at.position.z };
		of.what.turn = { at.rotation.x, at.rotation.y, at.rotation.z, at.rotation.w };

	}

	taking_span ( of, first, last );

	for ( int32_t t = 0; t < made.bodies.count ( ); t++ ) {

		const physics::take_body& track = made.bodies [ t ];
		stock::vector3d from;
		stock::vector3d to;
		stock::quaternion turned;
		double begin = stock::max ( first, static_cast < double > ( track.born ) * made.step );
		double end = stock::min ( last, static_cast < double > ( track.gone ) * made.step );

		if ( !( begin < end ) || !taking_pose ( of, t, begin, from, turned ) )
			continue;

		for ( const physics::take_key& key : track.keys ) {

			double when = static_cast < double > ( key.tick ) * made.step;

			if ( when <= begin || out.count ( ) >= TAKE_LINES_MOST )
				continue;

			taking_pose ( of, t, stock::min ( when, end ), to, turned );
			out.push ( from );
			out.push ( to );
			from = to;

			if ( when >= end )
				break;

		}

	}

	stock::quaternion turn = { of.what.turn.x, of.what.turn.y, of.what.turn.z, of.what.turn.w };
	stock::vector3d place = { of.what.place.x, of.what.place.y, of.what.place.z };

	for ( const physics::take_soft& track : made.softs ) {

		physics::space scratch;
		physics::shape form;
		physics::pose pose;

		pose.rotation = turn;
		form.half = track.size * 0.5f;
		bodies_form_lines ( scratch, form, pose, stock::offset ( place, stock::rotate ( turn, track.least + form.half ) ), out );

	}

	enclosing_lines ( in, of.within, 0, out );

	return !out.empty ( );

}