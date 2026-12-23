#include "models/trees/growing/growing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"

bool models::trees_grow ( const tree_recipe& by, tree_grown& out, stock::text& why ) {

	out = tree_grown ( );
	trees_grow_trunks ( by, out );

	if ( !trees_grow_limbs ( by, 1, out, why ) || !trees_grow_limbs ( by, 2, out, why ) || !trees_grow_leaves ( by, out, why ) )
		return false;

	trees_measure ( out );

	return true;

}

void models::trees_grow_trunks ( const tree_recipe& by, tree_grown& out ) {

	const tree_limb& limb = by.limbs [ 0 ];
	stock::random_state drawn = stock::random_seeded ( static_cast < uint64_t > ( by.seed ) );
	float around = stock::random_between ( drawn, 0.0f, 360.0f );
	int32_t count = stock::max ( limb.count, 1 );

	for ( int32_t i = 0; i < count; i++ ) {

		tree_wood wood;
		tree_joint from;
		float drawn_length = stock::random_between ( drawn, -1.0f, 1.0f );
		float vary = i > 0 ? drawn_length : 0.0f;
		float turned = stock::random_between ( drawn, -1.0f, 1.0f );
		float leaned = stock::random_between ( drawn, -1.0f, 1.0f );

		wood.seed = stock::random_next ( drawn );
		wood.phase = stock::random_unit ( drawn );
		wood.lean = 1.0f;
		wood.age = stock::max ( by.age, TREE_AGE_LEAST );
		wood.grown = by.height * ( 1.0f + vary * limb.length_vary );

		float turn = ( around + limb.turn * static_cast < float > ( i ) + turned * limb.turn_vary ) * stock::pi_float / 180.0f;
		float lean = ( limb.angle + leaned * limb.angle_vary ) * stock::pi_float / 180.0f;
		float radius = by.width * 0.5f * ( 1.0f + vary * limb.length_vary );

		from.ahead = { 0.0f, 1.0f, 0.0f };
		from.side = { stock::cos ( turn ), 0.0f, stock::sin ( turn ) };
		from.place = from.side * ( count > 1 ? by.width * 0.5f * stock::sqrt ( static_cast < float > ( i ) ) : 0.0f );
		from.ahead = stock::normalize ( from.ahead * stock::cos ( lean ) + from.side * stock::sin ( lean ) );
		from.side = trees_across ( from.ahead, from.side );
		trees_grow_wood ( by, wood, from, radius, out );

	}

}

bool models::trees_grow_limbs ( const tree_recipe& by, int32_t level, tree_grown& out, stock::text& why ) {

	const tree_limb& limb = by.limbs [ level ];
	int32_t parents = out.woods.count ( );

	for ( int32_t p = 0; p < parents && limb.count > 0; p++ ) {

		tree_wood parent = out.woods [ p ];

		if ( parent.level != level - 1 )
			continue;

		stock::random_state drawn = stock::random_seeded ( parent.seed, static_cast < uint64_t > ( level ) );
		float first = stock::random_between ( drawn, 0.0f, 360.0f );
		float fullness = level == 1 ? 1.0f : stock::clamp ( parent.lean, 0.2f, 1.0f );
		int32_t count = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( limb.count ) * fullness ) ), 1 );
		int32_t rings = ( count + limb.ring - 1 ) / limb.ring;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t ring = i / limb.ring;
			float jitter = limb.ring > 1 ? 0.0f : stock::random_between ( drawn, -0.35f, 0.35f );
			float vary = stock::random_between ( drawn, -1.0f, 1.0f );
			float leaned = stock::random_between ( drawn, -1.0f, 1.0f );
			float turned = stock::random_between ( drawn, -1.0f, 1.0f );
			tree_wood wood;

			wood.seed = stock::random_next ( drawn );
			wood.share = stock::random_unit ( drawn );
			wood.phase = stock::random_unit ( drawn );

			float height = stock::clamp ( ( static_cast < float > ( ring ) + 0.5f + jitter ) / static_cast < float > ( rings ), 0.0f, 1.0f );
			float place = limb.start + ( stock::max ( limb.end, limb.start ) - limb.start ) * height;
			float born = trees_born ( place );
			float kept = level == 1 ? trees_kept ( by.clear, height, parent.age ) : 1.0f;

			if ( parent.age <= born || kept <= 0.0f )
				continue;

			wood.level = level;
			wood.parent = p;
			wood.age = trees_age_after ( parent.age, born );
			wood.on_parent = stock::min ( place * parent.grown / stock::max ( parent.length, TREE_THIN_LEAST ), 1.0f );
			wood.lean = level == 1 ? trees_crown ( static_cast < tree_crown > ( by.crown ), height ) : 1.0f - height * 0.6f;
			wood.grown = parent.grown * limb.length * wood.lean * ( 1.0f + vary * limb.length_vary ) * kept;

			if ( wood.grown * trees_grown_share ( wood.age ) < by.height * 0.001f )
				continue;

			if ( out.woods.count ( ) >= TREE_LIMBS_MOST ) {

				why = stock::writer ( ).add ( "it would have more than " ).number ( TREE_LIMBS_MOST ).add ( " branches; lower branch_count or twig_count" ).take ( );

				return false;

			}

			tree_joint from = trees_joint ( out, parent, wood.on_parent );
			float around = ( first + limb.turn * static_cast < float > ( ring ) + 360.0f * static_cast < float > ( i % limb.ring ) / static_cast < float > ( limb.ring ) + turned * limb.turn_vary ) * stock::pi_float / 180.0f;
			float angle = ( limb.angle + ( limb.angle_tip - limb.angle ) * height + leaned * limb.angle_vary ) * stock::pi_float / 180.0f;
			stock::vector3 outward = trees_outward ( from, around, limb.flat );
			float radius = stock::max ( from.radius * limb.thick, TREE_THIN_LEAST );

			from.ahead = stock::normalize ( from.ahead * stock::cos ( angle ) + outward * stock::sin ( angle ) );
			from.side = trees_across ( from.ahead, outward );
			trees_grow_wood ( by, wood, from, radius, out );

		}

	}

	return true;

}

void models::trees_grow_wood ( const tree_recipe& by, tree_wood& wood, tree_joint from, float radius, tree_grown& out ) {

	const tree_limb& limb = by.limbs [ wood.level ];
	stock::random_state drawn = stock::random_seeded ( wood.seed );
	float share = trees_grown_share ( wood.age );
	float young = wood.level == 0 ? stock::pow ( share, 1.3f ) : 1.0f;
	float step = 1.0f / static_cast < float > ( limb.steps );

	wood.length = wood.grown * share;
	wood.first_ring = out.rings.count ( );
	wood.rings = limb.steps + 1;

	for ( int32_t i = 0; i <= limb.steps; i++ ) {

		float along = static_cast < float > ( i ) * step;
		float wide = 1.0f - limb.taper * along;
		float foot = wood.level == 0 ? stock::max ( 1.0f - along / TREE_FLARE_REACH, 0.0f ) : 0.0f;
		tree_ring ring;

		ring.place = from.place;
		ring.ahead = from.ahead;
		ring.side = from.side;
		ring.along = along;
		ring.radius = stock::max ( radius * young * ( wide + by.flare * foot * foot ), TREE_THIN_LEAST );
		out.rings.push ( ring );

		if ( i == limb.steps )
			break;

		from.ahead = trees_steer ( limb, drawn, from.ahead, from.side, step );
		from.side = trees_across ( from.ahead, from.side );
		from.place = from.place + from.ahead * ( wood.length * step );

	}

	out.woods.push ( wood );

}

stock::vector3 models::trees_steer ( const tree_limb& by, stock::random_state& drawn, stock::vector3 ahead, stock::vector3 side, float step ) {

	const stock::vector3 up = { 0.0f, 1.0f, 0.0f };
	stock::vector3 other = stock::cross ( ahead, side );
	float wander = by.gnarl * stock::sqrt ( step ) * stock::pi_float / 180.0f;
	float across = stock::random_between ( drawn, -1.0f, 1.0f ) * wander;
	float beside = stock::random_between ( drawn, -1.0f, 1.0f ) * wander;
	stock::vector3 level = stock::cross ( ahead, up );
	float steep = stock::length ( level );

	ahead = stock::normalize ( ahead + side * stock::sin ( across ) + other * stock::sin ( beside ) );
	level = steep > 0.01f ? level / steep : side;

	if ( by.bend != 0.0f )
		ahead = stock::normalize ( stock::rotate ( stock::axis_angle ( level, by.bend * step * stock::pi_float / 180.0f ), ahead ) );

	stock::vector3 lit = ahead + up * ( by.rise * step );

	return stock::length ( lit ) > 0.01f ? stock::normalize ( lit ) : ahead;

}

bool models::trees_grow_leaves ( const tree_recipe& by, tree_grown& out, stock::text& why ) {

	int32_t last = trees_last_level ( by );
	const stock::vector3 down = { 0.0f, -1.0f, 0.0f };

	for ( int32_t w = 0; w < out.woods.count ( ) && by.leaf_count > 0; w++ ) {

		const tree_wood& wood = out.woods [ w ];
		bool inner = wood.level == 1 && last == 2;
		int32_t wanted = inner ? by.leaf_inner : wood.level == last ? by.leaf_count : 0;
		float start = inner ? TREE_LEAF_INNER_FROM : by.leaf_start;

		if ( wanted <= 0 )
			continue;

		stock::random_state drawn = stock::random_seeded ( wood.seed, TREE_LIMBS );
		float first = stock::random_between ( drawn, 0.0f, 360.0f );
		int32_t count = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( wanted ) * stock::clamp ( wood.lean, 0.3f, 1.0f ) ) ), 1 );
		int32_t rings = ( count + by.leaf_ring - 1 ) / by.leaf_ring;

		for ( int32_t i = 0; i < count; i++ ) {

			tree_leaf leaf;
			int32_t ring = i / by.leaf_ring;
			float height = rings > 1 ? static_cast < float > ( ring ) / static_cast < float > ( rings - 1 ) : 1.0f;
			float place = start + ( 1.0f - start ) * height;
			float vary = stock::random_between ( drawn, -1.0f, 1.0f );
			float turned = stock::random_between ( drawn, -14.0f, 14.0f );
			float leaned = stock::random_between ( drawn, -10.0f, 10.0f );
			float rolled = stock::random_between ( drawn, -0.6f, 0.6f );

			leaf.share = stock::random_unit ( drawn );

			if ( stock::random_unit ( drawn ) < by.leaf_fall )
				continue;

			if ( out.leaves.count ( ) >= TREE_LEAVES_MOST ) {

				why = stock::writer ( ).add ( "it would have more than " ).number ( TREE_LEAVES_MOST ).add ( " leaf cards; lower leaf_count or twig_count" ).take ( );

				return false;

			}

			tree_joint from = trees_joint ( out, wood, place );
			float around = ( first + by.leaf_turn * static_cast < float > ( ring ) + 360.0f * static_cast < float > ( i % by.leaf_ring ) / static_cast < float > ( by.leaf_ring ) + turned ) * stock::pi_float / 180.0f;
			float angle = ( by.leaf_angle + leaned ) * stock::pi_float / 180.0f;
			stock::vector3 outward = trees_outward ( from, around, by.leaf_flat );
			stock::vector3 ahead = stock::normalize ( from.ahead * stock::cos ( angle ) + outward * stock::sin ( angle ) );
			stock::vector3 hung = ahead + down * by.leaf_droop;

			leaf.ahead = stock::length ( hung ) > 0.01f ? stock::normalize ( hung ) : ahead;
			leaf.across = trees_across ( leaf.ahead, stock::cross ( leaf.ahead, down ) + stock::cross ( leaf.ahead, from.side ) * rolled );
			leaf.place = from.place;
			leaf.wood = w;
			leaf.along = place;
			leaf.size = by.leaf_size * ( 1.0f + vary * by.leaf_vary ) * stock::min ( wood.age * TREE_LEAF_OPENS, 1.0f ) * stock::min ( 0.25f + by.age, 1.0f );
			out.leaves.push ( leaf );

		}

	}

	return true;

}

models::tree_joint models::trees_joint ( const tree_grown& in, const tree_wood& wood, float along ) {

	float at = stock::clamp ( along, 0.0f, 1.0f ) * static_cast < float > ( wood.rings - 1 );
	int32_t low = stock::min ( static_cast < int32_t > ( at ), wood.rings - 2 );
	float part = at - static_cast < float > ( low );
	const tree_ring& a = in.rings [ wood.first_ring + low ];
	const tree_ring& b = in.rings [ wood.first_ring + low + 1 ];
	tree_joint out;

	out.place = stock::lerp ( a.place, b.place, part );
	out.ahead = stock::normalize ( stock::lerp ( a.ahead, b.ahead, part ) );
	out.side = trees_across ( out.ahead, a.side );
	out.radius = a.radius + ( b.radius - a.radius ) * part;

	return out;

}

stock::vector3 models::trees_outward ( const tree_joint& at, float around, float flat ) {

	stock::vector3 other = stock::cross ( at.ahead, at.side );
	stock::vector3 outward = at.side * stock::cos ( around ) + other * stock::sin ( around );
	stock::vector3 level = stock::cross ( at.ahead, stock::vector3 { 0.0f, 1.0f, 0.0f } );
	float steep = stock::length ( level );

	if ( flat <= 0.0f || steep < 0.05f )
		return outward;

	level = level / steep;

	stock::vector3 sideways = stock::dot ( outward, level ) < 0.0f ? level * -1.0f : level;
	stock::vector3 mixed = stock::lerp ( outward, sideways, flat );

	return stock::length ( mixed ) > 0.01f ? stock::normalize ( mixed ) : sideways;

}

stock::vector3 models::trees_across ( stock::vector3 ahead, stock::vector3 side ) {

	stock::vector3 out = side - ahead * stock::dot ( side, ahead );

	if ( stock::length ( out ) > 0.001f )
		return stock::normalize ( out );

	out = stock::abs ( ahead.x ) < 0.7f ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, 1.0f };

	return stock::normalize ( out - ahead * stock::dot ( out, ahead ) );

}

float models::trees_crown ( tree_crown shape, float height ) {

	float middle = 2.0f * height - 1.0f;

	switch ( shape ) {

		case tree_crown::EVEN:
			return 1.0f;

		case tree_crown::CONE:
			return 1.0f - 0.94f * height;

		case tree_crown::BALL:
			return 0.35f + 0.65f * stock::sqrt ( stock::max ( 1.0f - middle * middle, 0.0f ) );

		case tree_crown::DOME:
			return 0.3f + 0.7f * stock::sqrt ( stock::max ( 1.0f - height * height, 0.0f ) );

		case tree_crown::FLAME:
			return height < 0.3f ? 0.5f + 0.5f * height / 0.3f : 1.0f - 0.85f * ( height - 0.3f ) / 0.7f;

		case tree_crown::COLUMN:
			return height < 0.7f ? 1.0f : 1.0f - 0.7f * ( height - 0.7f ) / 0.3f;

		case tree_crown::FLAT:
			return 0.25f + 0.75f * height;

		case tree_crown::VASE:
			return 0.4f + 0.6f * stock::sqrt ( height );

	}

	return 1.0f;

}

float models::trees_grown_share ( float age ) {

	float left = 1.0f - stock::clamp ( age, 0.0f, 1.0f );

	return 1.0f - left * left;

}

float models::trees_born ( float place ) {

	return 1.0f - stock::sqrt ( 1.0f - stock::clamp ( place, 0.0f, 1.0f ) );

}

float models::trees_age_after ( float age, float born ) {

	return age >= 1.0f || born >= 1.0f ? 1.0f : stock::max ( ( age - born ) / ( 1.0f - born ), TREE_LIMB_LEAST );

}

float models::trees_kept ( float clear, float height, float age ) {

	if ( clear <= 0.0f || height >= clear )
		return 1.0f;

	float shed = TREE_SHED_FROM + ( 1.0f - TREE_SHED_FROM ) * height / clear;

	return stock::clamp ( ( shed - age ) / TREE_SHED_FADE, 0.0f, 1.0f );

}

void models::trees_measure ( tree_grown& out ) {

	stock::vector3 low = { 0.0f, 0.0f, 0.0f };
	stock::vector3 high = low;
	bool any = false;

	for ( const tree_ring& ring : out.rings )
		out.top = stock::max ( out.top, ring.place.y );

	for ( const tree_leaf& leaf : out.leaves ) {

		low = any ? stock::min ( low, leaf.place ) : leaf.place;
		high = any ? stock::max ( high, leaf.place ) : leaf.place;
		any = true;

	}

	out.middle = ( low + high ) * 0.5f;
	out.reach = ( high - low ) * 0.5f;

}

int32_t models::trees_last_level ( const tree_recipe& by ) {

	return by.limbs [ 1 ].count <= 0 ? 0 : by.limbs [ 2 ].count <= 0 ? 1 : 2;

}