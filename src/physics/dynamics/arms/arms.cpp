#include "physics/dynamics/arms/arms.h"
#include "physics/dynamics/exact/exact.h"
#include "stock/math/scalar/scalar.h"

void physics::arms_reach ( arm& of, const arm_goal& goal ) {

	float span = arms_span ( of );

	if ( !( span > FRAMES_TINY ) )
		return;

	for ( int32_t round = 0; round < ARMS_ROUNDS; round++ ) {

		stock::vector3 move = arms_no_more ( goal.place - of.tip, span * ARMS_STRIDE );
		stock::vector3 turn;

		if ( goal.turns ) {

			stock::vector3 axis;
			float angle = 0.0f;

			stock::to_axis_angle ( goal.facing * stock::conjugate ( of.facing ), axis, angle );
			turn = arms_no_more ( axis * ( angle > stock::pi_float ? angle - 2.0f * stock::pi_float : angle ), ARMS_TURN );

		}

		for ( arm_link& link : of.links )
			link.stopped = false;

		do
			arms_steps ( of, move, turn, span, goal.turns );
		while ( arms_stop ( of ) );

		arms_bend ( of, move, span );
		arms_take ( of );

	}

}

float physics::arms_span ( const arm& of ) {

	float span = 0.0f;

	for ( const arm_link& link : of.links )
		span = stock::max ( span, stock::length ( of.tip - link.anchor ) );

	return span;

}

void physics::arms_steps ( arm& of, stock::vector3 move, stock::vector3 turn, float span, bool turns ) {

	const float weight = span * ARMS_STRIDE;
	const float asked [ ARMS_ROWS ] = { move.x, move.y, move.z, turn.x * weight, turn.y * weight, turn.z * weight };
	const int32_t rows = turns ? ARMS_ROWS : ARMS_ROWS / 2;
	double inverse [ ARMS_ROWS ] [ ARMS_ROWS ] = { };
	double push [ ARMS_ROWS ] = { };
	float widest = 0.0f;

	auto way = [ & ] ( const arm_link& link, float ( &out ) [ ARMS_ROWS ] ) {

		stock::vector3 carried = link.slides ? link.axis : stock::cross ( link.axis, of.tip - link.anchor );
		stock::vector3 turned = link.slides ? stock::vector3 { } : link.axis * weight;
		const float values [ ARMS_ROWS ] = { carried.x, carried.y, carried.z, turned.x, turned.y, turned.z };

		for ( int32_t r = 0; r < ARMS_ROWS; r++ )
			out [ r ] = values [ r ];

	};

	for ( const arm_link& link : of.links ) {

		float ways [ ARMS_ROWS ];

		if ( link.stopped )
			continue;

		way ( link, ways );

		for ( int32_t r = 0; r < rows; r++ )
			for ( int32_t c = 0; c < rows; c++ )
				inverse [ r ] [ c ] += static_cast < double > ( ways [ r ] ) * static_cast < double > ( ways [ c ] );

	}

	const float ease = span * span * ARMS_EASE * ARMS_EASE + span * stock::length ( move ) * 0.5f;

	for ( int32_t r = 0; r < rows; r++ )
		inverse [ r ] [ r ] += static_cast < double > ( ease );

	exact_invert ( inverse, rows );

	for ( int32_t r = 0; r < rows; r++ )
		for ( int32_t c = 0; c < rows; c++ )
			push [ r ] += inverse [ r ] [ c ] * static_cast < double > ( asked [ c ] );

	for ( arm_link& link : of.links ) {

		float ways [ ARMS_ROWS ];
		double step = 0.0;

		way ( link, ways );

		for ( int32_t r = 0; r < rows && !link.stopped; r++ )
			step += static_cast < double > ( ways [ r ] ) * push [ r ];

		link.step = static_cast < float > ( step );
		widest = stock::max ( widest, link.slides ? 0.0f : stock::abs ( link.step ) );

	}

	if ( widest > ARMS_TURN )
		for ( arm_link& link : of.links )
			link.step *= ARMS_TURN / widest;

}

bool physics::arms_stop ( arm& of ) {

	bool found = false;

	for ( arm_link& link : of.links ) {

		if ( link.stopped || !link.limit || !( ( link.at <= link.lower && link.step < 0.0f ) || ( link.at >= link.upper && link.step > 0.0f ) ) )
			continue;

		link.stopped = true;
		found = true;

	}

	return found;

}

void physics::arms_bend ( arm& of, stock::vector3 move, float span ) {

	if ( of.links.count ( ) < 2 || stock::length ( move ) < span * ARMS_NEAR || stock::dot ( move, of.tip - of.links.back ( ).anchor ) >= 0.0f )
		return;

	for ( const arm_link& link : of.links )
		if ( stock::abs ( link.step ) > ARMS_STILL )
			return;

	arm_link& middle = of.links [ of.links.count ( ) / 2 - 1 ];

	middle.step = middle.limit && middle.at + ARMS_BEND > middle.upper ? -ARMS_BEND : ARMS_BEND;

}

void physics::arms_take ( arm& of ) {

	for ( int32_t i = 0; i < of.links.count ( ); i++ ) {

		arm_link& link = of.links [ i ];
		float to = link.limit ? stock::clamp ( link.at + link.step, link.lower, link.upper ) : link.at + link.step;
		float moved = to - link.at;
		stock::quaternion turn = link.slides ? stock::quaternion { } : stock::axis_angle ( link.axis, moved );

		auto carried = [ & ] ( stock::vector3 point ) {

			return link.slides ? point + link.axis * moved : link.anchor + stock::rotate ( turn, point - link.anchor );

		};

		link.at = to;
		of.tip = carried ( of.tip );
		of.facing = stock::normalize ( turn * of.facing );

		for ( int32_t k = 0; k < i; k++ ) {

			of.links [ k ].anchor = carried ( of.links [ k ].anchor );
			of.links [ k ].axis = stock::rotate ( turn, of.links [ k ].axis );

		}

	}

}

stock::vector3 physics::arms_no_more ( stock::vector3 of, float most ) {

	float size = stock::length ( of );

	return size > most ? of * ( most / size ) : of;

}