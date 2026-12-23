#include "animation/flesh/growing/growing.h"
#include "animation/flesh/learning/learning.h"
#include "jobs/loops/loops.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

bool animation::growing_make ( const models::model& from, const growing_choice& with, jobs::pool* on, models::flesh& out, stock::text& why ) {

	stock::list < int32_t > joints;
	stock::list < models::flesh_region > made;
	settling_skin skin;

	out = models::flesh ( );
	growing_joints ( from, joints );

	if ( joints.empty ( ) || from.binds.count ( ) != from.vertices.count ( ) ) {

		why = stock::text ( "the model has no skin that joints bend" );

		return false;

	}

	settling_open ( from, skin );
	made.resize ( joints.count ( ) );

	auto some = [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			growing_joint ( from, skin, joints [ static_cast < int32_t > ( i ) ], with, made [ static_cast < int32_t > ( i ) ] );

	};

	if ( on )
		jobs::parallel_for ( *on, joints.count ( ), 1, some );
	else
		some ( jobs::piece { 0, 0, joints.count ( ) } );

	for ( models::flesh_region& region : made )
		if ( !region.shapes.empty ( ) && out.regions.count ( ) < FLESH_REGIONS_MOST )
			out.regions.push ( stock::move ( region ) );

	out.fits = models::flesh_fits ( from );

	if ( !out.regions.empty ( ) )
		return true;

	why = stock::text ( "no joint of the model bends its skin enough to need correcting" );

	return false;

}

void animation::growing_joints ( const models::model& from, stock::list < int32_t >& out ) {

	stock::list < uint8_t > bends;

	bends.fill ( from.nodes.count ( ), 0 );

	for ( const models::model_skin& skin : from.skins )
		for ( int32_t node : skin.joints )
			if ( node >= 0 && node < bends.count ( ) )
				bends [ node ] = 1;

	for ( int32_t n = 0; n < bends.count ( ); n++ )
		if ( bends [ n ] && from.nodes [ n ].parent >= 0 && !from.nodes [ n ].name.empty ( ) )
			out.push ( n );

}

void animation::growing_clip_turns ( const models::model& from, int32_t joint, stock::list < stock::quaternion >& out ) {

	for ( const models::model_clip& clip : from.clips ) {

		for ( const models::model_channel& channel : clip.channels ) {

			if ( channel.node != joint || channel.path != MODEL_TURN )
				continue;

			for ( int32_t i = 0; i < GROWING_CLIP_LOOKS && out.count ( ) < GROWING_CLIP_TURNS_READ; i++ ) {

				float value [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

				models::model_sample ( channel, clip.length * static_cast < float > ( i ) / static_cast < float > ( GROWING_CLIP_LOOKS ), value );
				out.push ( models::flesh_turn ( stock::quaternion { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] }, from.nodes [ joint ].rest.rotation ) );

			}

		}

	}

}

void animation::growing_spread ( stock::list < stock::quaternion >& turns, int32_t most ) {

	stock::list < stock::quaternion > kept;
	stock::list < float > apart;

	for ( const stock::quaternion& turn : turns )
		apart.push ( stock::angle_between ( turn, stock::quaternion ( ) ) );

	while ( kept.count ( ) < most ) {

		int32_t far = 0;

		for ( int32_t i = 1; i < turns.count ( ); i++ )
			if ( apart [ i ] > apart [ far ] )
				far = i;

		if ( turns.empty ( ) || apart [ far ] <= GROWING_ALIKE )
			break;

		stock::quaternion next = turns [ far ];

		kept.push ( next );

		for ( int32_t i = 0; i < turns.count ( ); i++ )
			apart [ i ] = stock::min ( apart [ i ], stock::angle_between ( turns [ i ], next ) );

	}

	turns = stock::move ( kept );

}

void animation::growing_turns ( const models::model& from, int32_t joint, int32_t count, stock::list < stock::quaternion >& out ) {

	const stock::text& name = from.nodes [ joint ].name;
	stock::random_state random = stock::random_seeded ( stock::hash_bytes ( name.get ( ), name.size ( ) ) );
	stock::list < stock::quaternion > clips;

	growing_clip_turns ( from, joint, clips );
	growing_spread ( clips, GROWING_CLIP_TURNS_MOST );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 axis = growing_axis ( random );
		float share = stock::random_between ( random, 0.1f, 1.0f );

		if ( clips.empty ( ) || i % 4 == 1 ) {

			out.push ( models::flesh_turn ( stock::axis_angle ( axis, share * ( clips.empty ( ) ? GROWING_WIDE : GROWING_WIDE_CLIPS ) ), stock::quaternion ( ) ) );

			continue;

		}

		stock::quaternion known = clips [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( clips.count ( ) ) ) ) ];
		stock::quaternion along = growing_scaled ( known, stock::random_between ( random, GROWING_BEFORE, GROWING_BEYOND ) );

		out.push ( models::flesh_turn ( stock::axis_angle ( axis, share * GROWING_AROUND ) * along, stock::quaternion ( ) ) );

	}

}
stock::quaternion animation::growing_scaled ( stock::quaternion turn, float amount ) {

	stock::vector3 axis;
	float angle = 0.0f;

	stock::to_axis_angle ( turn, axis, angle );

	return stock::axis_angle ( axis, angle * amount );

}

stock::vector3 animation::growing_axis ( stock::random_state& random ) {

	for ( ;; ) {

		stock::vector3 one { stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, -1.0f, 1.0f ) };
		float size = stock::length_squared ( one );

		if ( size > 0.01f && size <= 1.0f )
			return stock::normalize ( one );

	}

}

void animation::growing_joint ( const models::model& from, const settling_skin& skin, int32_t joint, const growing_choice& with, models::flesh_region& out ) {

	settling_region region;
	shapes_found found;
	stock::list < stock::quaternion > turns;
	stock::list < stock::list < float > > moves;
	stock::list < stock::list < float > > known;
	stock::list < stock::list < float > > leaning;
	stock::list < stock::list < stock::vector3 > > shown;
	float furthest = 0.0f;

	if ( !settling_region_open ( from, skin, joint, region ) )
		return;

	growing_turns ( from, joint, with.poses, turns );

	for ( int32_t i = 0; i < turns.count ( ); i++ ) {

		stock::list < float > move;
		stock::list < float > lean;
		stock::list < stock::vector3 > seen;

		settling_moves ( region, turns [ i ], with.settle, move, lean, seen );
		out.wide = stock::max ( out.wide, stock::angle_between ( turns [ i ], stock::quaternion ( ) ) );

		for ( int32_t c = 0; c < region.moving; c++ )
			furthest = stock::max ( furthest, stock::length ( stock::vector3 { move [ c * 3 ], move [ c * 3 + 1 ], move [ c * 3 + 2 ] } ) );

		if ( i % GROWING_HELD_BACK != 0 ) {

			known.push ( move );
			leaning.push ( stock::move ( lean ) );

		}

		moves.push ( stock::move ( move ) );
		shown.push ( stock::move ( seen ) );

	}

	out.joint = from.nodes [ joint ].name;
	out.most = furthest;

	stock::matrix3 bound;

	if ( stock::invert ( region.unbound [ 0 ], bound ) )
		furthest *= stock::length ( bound.columns [ 0 ] );

	if ( furthest < region.reach * GROWING_STILL )
		return;

	shapes_find ( known, leaning, stock::min ( with.shapes, FLESH_SHAPES_MOST ), found );

	if ( found.moves.empty ( ) )
		return;

	growing_learn ( turns, moves, found, with, stock::hash_bytes ( out.joint.get ( ), out.joint.size ( ) ), out );
	growing_measure ( region, turns, shown, found, out );
	growing_pack ( skin, region, found, out );

}

void animation::growing_learn ( const stock::list < stock::quaternion >& turns, const stock::list < stock::list < float > >& moves, const shapes_found& found, const growing_choice& with, uint64_t seed, models::flesh_region& out ) {

	int32_t shapes = found.moves.count ( );
	int32_t count = 0;
	stock::list < float > inputs;
	stock::list < float > wanted;
	learning_net net;

	for ( int32_t i = 0; i < turns.count ( ); i++ ) {

		if ( i % GROWING_HELD_BACK == 0 )
			continue;

		float given [ FLESH_INPUTS ] = { };
		float amounts [ FLESH_SHAPES_MOST ] = { };

		models::flesh_inputs ( turns [ i ], out.wide, given );
		shapes_fit ( found, moves [ i ], amounts );
		inputs.add ( given, FLESH_INPUTS );
		wanted.add ( amounts, shapes );
		count++;

	}

	learning_start ( net, stock::min ( with.hidden, FLESH_HIDDEN_MOST ), shapes, seed );
	learning_run ( net, inputs, wanted, count, with.rounds );
	out.hidden = net.hidden;
	out.values = net.values;

}

void animation::growing_measure ( const settling_region& of, const stock::list < stock::quaternion >& turns, const stock::list < stock::list < stock::vector3 > >& shown, const shapes_found& found, models::flesh_region& out ) {

	int32_t shapes = found.moves.count ( );
	stock::list < stock::matrix3 > bound;
	double before = 0.0;
	double after = 0.0;

	bound.resize ( of.moving );

	for ( int32_t i = 0; i < of.moving; i++ )
		stock::invert ( of.unbound [ i ], bound [ i ] );

	for ( int32_t p = 0; p < turns.count ( ); p += GROWING_HELD_BACK ) {

		stock::matrix3 turned = settling_turn ( of, turns [ p ] );
		float given [ FLESH_INPUTS ] = { };
		float amounts [ FLESH_SHAPES_MOST ] = { };

		models::flesh_inputs ( turns [ p ], out.wide, given );
		models::flesh_answer ( out.values.data ( ), out.hidden, shapes, given, amounts );

		for ( int32_t i = 0; i < of.moving; i++ ) {

			stock::vector3 move;

			for ( int32_t k = 0; k < shapes; k++ )
				move = move + stock::vector3 { found.moves [ k ] [ i * 3 ], found.moves [ k ] [ i * 3 + 1 ], found.moves [ k ] [ i * 3 + 2 ] } * amounts [ k ];

			before += static_cast < double > ( stock::length_squared ( shown [ p ] [ i ] ) );
			after += static_cast < double > ( stock::length_squared ( shown [ p ] [ i ] - settling_blend ( of, turned, i ) * ( bound [ i ] * move ) ) );

		}

	}

	out.left = before > 0.0 ? static_cast < float > ( stock::sqrt ( after / before ) ) : 0.0f;

}
void animation::growing_steps ( const stock::list < float >& values, const stock::list < int32_t >& from, float& scale, stock::list < int16_t >& out ) {

	float furthest = 0.0f;

	for ( float value : values )
		furthest = stock::max ( furthest, stock::abs ( value ) );

	scale = furthest / 32767.0f;

	for ( int32_t at : from )
		for ( int32_t a = 0; a < 3; a++ )
			out.push ( static_cast < int16_t > ( furthest > 0.0f ? stock::clamp ( stock::round_to_int32 ( values [ at * 3 + a ] / scale ), -32767, 32767 ) : 0 ) );

}

void animation::growing_pack ( const settling_skin& skin, const settling_region& region, const shapes_found& found, models::flesh_region& out ) {

	stock::list < int32_t > local;
	stock::list < int32_t > from;

	local.fill ( skin.spots.count ( ), -1 );

	for ( int32_t i = 0; i < region.moving; i++ )
		local [ region.spots [ i ] ] = i;

	for ( int32_t v = 0; v < skin.spot_of.count ( ); v++ ) {

		if ( local [ skin.spot_of [ v ] ] < 0 )
			continue;

		out.points.push ( v );
		from.push ( local [ skin.spot_of [ v ] ] );

	}

	for ( int32_t k = 0; k < found.moves.count ( ); k++ ) {

		models::flesh_shape shape;

		growing_steps ( found.moves [ k ], from, shape.scale, shape.moves );
		growing_steps ( found.turns [ k ], from, shape.turning, shape.turns );
		out.shapes.push ( stock::move ( shape ) );

	}

}