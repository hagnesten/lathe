#include "models/trees/covering/covering.h"
#include "models/gathering/gathering.h"
#include "models/outfits/wearing/wearing.h"
#include "models/trees/coloring/coloring.h"
#include "content/packs/mounting/mounting.h"
#include "image/png/png.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::trees_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::text bare = outfits_bare ( path );
	tree_recipe by;
	tree_asked asked;

	out = model ( );

	if ( !trees_file ( bare, by, why ) || !trees_ask ( outfits_words ( path ), by, asked, why ) )
		return false;

	return trees_make ( by, asked, stock::path_parent ( bare ), out, why );

}

bool models::trees_file ( const stock::text& path, tree_recipe& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !content::mounting_fetch ( path, "a tree", TREE_BYTES_MOST, bytes, why ) )
		return false;

	return trees_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

}

bool models::trees_make ( const tree_recipe& by, const tree_asked& asked, const stock::text& folder, model& out, stock::text& why ) {

	tree_recipe one = by;
	tree_grown grown;

	trees_vary ( one, asked.variant );

	if ( !trees_grow ( one, grown, why ) || !trees_mesh ( one, grown, asked.level, out, why ) || !trees_pictures ( one, folder, !grown.leaves.empty ( ), out, why ) ) {

		out = model ( );

		return false;

	}

	model_tangents ( out, 0, 0 );
	model_bounds ( out );

	return model_valid ( out, why );

}

bool models::trees_mesh ( const tree_recipe& by, const tree_grown& grown, int32_t level, model& out, stock::text& why ) {

	tree_cover with;
	float cards = static_cast < float > ( stock::max ( grown.leaves.count ( ), 1 ) );
	model_part bark;
	model_part leaves;

	with.by = &by;
	with.grown = &grown;
	with.saving = trees_saving ( level );
	with.bent = level == 0 && by.leaf_bend > 0.0f;
	with.saving.leaves = stock::min ( stock::clamp ( with.saving.leaves, TREE_LEAVES_KEPT / cards, stock::max ( static_cast < float > ( with.saving.cards ), TREE_LEAVES_KEPT ) / cards ), 1.0f );
	with.bark_around = stock::max ( stock::round ( by.width * stock::pi_float / by.bark_size ), 1.0f );

	for ( const tree_wood& wood : grown.woods )
		if ( wood.level < 2 || wood.share < with.saving.twigs )
			trees_wood ( with, wood, out );

	bark.material = stock::text ( TREE_BARK_NAME );
	bark.index_count = out.indices.count ( );
	bark.rough = by.bark_rough;

	for ( const tree_leaf& leaf : grown.leaves )
		if ( leaf.share < with.saving.leaves )
			trees_leaf ( with, leaf, out );

	leaves.material = stock::text ( TREE_LEAVES_NAME );
	leaves.first_index = bark.index_count;
	leaves.index_count = out.indices.count ( ) - bark.index_count;
	leaves.rough = by.leaf_rough;
	leaves.cutout = TREE_CUTOUT;
	leaves.thin = true;
	leaves.cards = true;

	if ( out.vertices.count ( ) > MODEL_VERTICES_MOST ) {

		why = stock::text ( "it has too many corners; lower its sides, steps or counts" );

		return false;

	}

	out.parts.push ( stock::move ( bark ) );

	if ( leaves.index_count > 0 )
		out.parts.push ( stock::move ( leaves ) );

	return true;

}

void models::trees_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	tree_recipe by;
	stock::text why;

	out.clear ( );

	if ( !trees_file ( outfits_bare ( path ), by, why ) )
		return;

	const stock::text* pictures [ 3 ] = { &by.leaf_picture, &by.bark_picture, &by.bark_bumps };

	for ( const stock::text* one : pictures )
		if ( !one->empty ( ) && !out.has ( stock::path_normalize ( *one ) ) )
			out.push ( stock::path_normalize ( *one ) );

}

bool models::trees_rests_on ( const stock::text& full, const stock::text& changed ) {

	stock::list < stock::text > beside;
	stock::text bare = outfits_bare ( full );

	if ( !trees_is ( bare ) )
		return false;

	if ( bare == changed )
		return true;

	trees_side_files ( bare, beside );

	for ( const stock::text& one : beside )
		if ( stock::path_normalize ( stock::path_join ( stock::path_parent ( bare ), one ) ) == changed )
			return true;

	return false;

}

models::tree_saving models::trees_saving ( int32_t level ) {

	const tree_saving savings [ TREE_LEVELS ] = { { 1.0f, TREE_LEAVES_MOST, 1.0f, 1, 64 }, { 0.5f, 6000, 0.6f, 2, 6 }, { 0.22f, 2600, 0.2f, 3, 4 }, { 0.08f, 950, 0.0f, 5, 3 } };

	return savings [ stock::clamp ( level, 0, TREE_LEVELS - 1 ) ];

}

void models::trees_wood ( const tree_cover& with, const tree_wood& wood, model& out ) {

	const tree_grown& in = *with.grown;
	int32_t sides = stock::clamp ( with.by->limbs [ wood.level ].sides, 3, stock::max ( with.saving.sides, 3 ) );
	int32_t first = out.vertices.count ( );
	int32_t made = 0;
	float far = 0.0f;
	int32_t before = 0;

	if ( wood.level == 0 && with.by->depth > 0.0f ) {

		tree_ring under = in.rings [ wood.first_ring ];

		under.place.y -= with.by->depth;
		trees_ring ( with, wood, under, 0.0f, sides, -with.by->depth, out );
		made++;

	}

	for ( int32_t i = 0; i < wood.rings; i = i + with.saving.skip >= wood.rings && i < wood.rings - 1 ? wood.rings - 1 : i + with.saving.skip ) {

		const tree_ring& ring = in.rings [ wood.first_ring + i ];
		const tree_ring& low = in.rings [ wood.first_ring + stock::max ( i - 1, 0 ) ];
		const tree_ring& high = in.rings [ wood.first_ring + stock::min ( i + 1, wood.rings - 1 ) ];
		float apart = stock::length ( high.place - low.place );

		far += stock::length ( ring.place - in.rings [ wood.first_ring + before ].place );
		before = i;
		trees_ring ( with, wood, ring, apart > 0.0f ? ( low.radius - high.radius ) / apart : 0.0f, sides, far, out );
		made++;

	}

	for ( int32_t i = 0; i + 1 < made; i++ ) {

		for ( int32_t s = 0; s < sides; s++ ) {

			uint32_t a = static_cast < uint32_t > ( first + i * ( sides + 1 ) + s );
			uint32_t b = a + static_cast < uint32_t > ( sides + 1 );
			const uint32_t corners [ 6 ] = { a, a + 1, b + 1, a, b + 1, b };

			out.indices.add ( corners, 6 );

		}

	}

	trees_tip ( with, wood, sides, out );

}

void models::trees_ring ( const tree_cover& with, const tree_wood& wood, const tree_ring& ring, float slope, int32_t sides, float far, model& out ) {

	stock::vector3 other = stock::cross ( ring.ahead, ring.side );
	float around = wood.level == 0 ? with.bark_around : 1.0f;
	model_sway sway = trees_sway ( *with.grown, wood, ring.along, ring.place.y );

	for ( int32_t s = 0; s <= sides; s++ ) {

		float share = static_cast < float > ( s ) / static_cast < float > ( sides );
		float angle = share * 2.0f * stock::pi_float;
		stock::vector3 outward = ring.side * stock::cos ( angle ) + other * stock::sin ( angle );

		trees_vertex ( out, ring.place + outward * ring.radius, stock::normalize ( outward + ring.ahead * slope ), share * around + wood.phase, wood.phase - far / with.by->bark_size, sway );

	}

}

void models::trees_tip ( const tree_cover& with, const tree_wood& wood, int32_t sides, model& out ) {

	const tree_ring& ring = with.grown->rings [ wood.first_ring + wood.rings - 1 ];
	int32_t first = out.vertices.count ( ) - sides - 1;
	const model_vertex edge = out.vertices [ first ];

	trees_vertex ( out, ring.place + ring.ahead * ring.radius, ring.ahead, edge.uv [ 0 ] + 0.5f, edge.uv [ 1 ] - ring.radius / with.by->bark_size, trees_sway ( *with.grown, wood, 1.0f, ring.place.y ) );

	for ( int32_t s = 0; s < sides; s++ ) {

		const uint32_t corners [ 3 ] = { static_cast < uint32_t > ( first + s ), static_cast < uint32_t > ( first + s + 1 ), static_cast < uint32_t > ( first + sides + 1 ) };

		out.indices.add ( corners, 3 );

	}

}

void models::trees_leaf ( const tree_cover& with, const tree_leaf& leaf, model& out ) {

	const tree_recipe& by = *with.by;
	const tree_grown& in = *with.grown;
	float more = 1.0f / with.saving.leaves;
	float longer = stock::sqrt ( more ) + ( 1.0f - stock::sqrt ( more ) ) * by.leaf_flat;
	float length = leaf.size * longer;
	float half = leaf.size * by.leaf_width * 0.5f * more / longer;
	stock::vector3 facing = stock::cross ( leaf.across, leaf.ahead );
	stock::vector3 foot = leaf.place - leaf.ahead * ( ( length - leaf.size ) * 0.5f );
	stock::vector3 outward = leaf.place + leaf.ahead * ( leaf.size * 0.5f ) - in.middle;
	uint32_t first = static_cast < uint32_t > ( out.vertices.count ( ) );

	outward = { outward.x / stock::max ( in.reach.x, 0.05f ), outward.y / stock::max ( in.reach.y, 0.05f ) + 0.35f, outward.z / stock::max ( in.reach.z, 0.05f ) };
	outward = stock::length ( outward ) > 0.01f ? stock::normalize ( outward ) : stock::vector3 { 0.0f, 1.0f, 0.0f };
	facing = stock::dot ( facing, outward ) < 0.0f ? facing * -1.0f : facing;

	int32_t cuts = with.bent ? 2 : 1;
	float fold = with.bent ? by.leaf_bend * TREE_CARD_FOLD * stock::pi_float / 180.0f : 0.0f;
	float hang = with.bent ? by.leaf_bend * TREE_CARD_HANG : 0.0f;

	for ( int32_t i = 0; i < ( cuts + 1 ) * ( cuts + 1 ); i++ ) {

		float side = static_cast < float > ( i % ( cuts + 1 ) ) / static_cast < float > ( cuts ) * 2.0f - 1.0f;
		float far = static_cast < float > ( i / ( cuts + 1 ) ) / static_cast < float > ( cuts );
		stock::vector3 place = foot + leaf.across * ( side * half * stock::cos ( fold ) ) + leaf.ahead * ( far * length ) + facing * ( stock::abs ( side ) * half * stock::sin ( fold ) - far * far * length * hang );
		stock::vector3 lit = facing * stock::cos ( fold ) - leaf.across * ( side * stock::sin ( fold ) ) + leaf.ahead * ( far * hang * 2.0f );
		model_sway sway = trees_sway ( in, in.woods [ leaf.wood ], leaf.along, place.y );

		sway.leaf = far;
		trees_vertex ( out, place, stock::normalize ( stock::lerp ( stock::normalize ( lit ), outward, by.leaf_soft ) ), side * 0.5f + 0.5f, 1.0f - far, sway );

	}

	for ( int32_t i = 0; i < cuts * cuts; i++ ) {

		uint32_t at = first + static_cast < uint32_t > ( i / cuts * ( cuts + 1 ) + i % cuts );
		uint32_t up = at + static_cast < uint32_t > ( cuts ) + 1;
		const uint32_t corners [ 6 ] = { at, at + 1, up + 1, at, up + 1, up };

		out.indices.add ( corners, 6 );

	}

}

models::model_sway models::trees_sway ( const tree_grown& in, const tree_wood& wood, float along, float height ) {

	model_sway out;
	float up = in.top > 0.0f ? stock::clamp ( height / in.top, 0.0f, 1.0f ) : 0.0f;

	out.trunk = up * up;
	out.phase = wood.phase;

	if ( wood.level == 0 )
		return out;

	out.branch = along * along;

	if ( wood.level == 1 )
		return out;

	const tree_wood& parent = in.woods [ wood.parent ];

	out.phase = parent.phase;
	out.branch = stock::min ( wood.on_parent * wood.on_parent * 0.7f + along * along * 0.3f, 1.0f );

	return out;

}

bool models::trees_pictures ( const tree_recipe& by, const stock::text& folder, bool leaves, model& out, stock::text& why ) {

	const stock::text* named [ 3 ] = { &by.bark_picture, &by.bark_bumps, &by.leaf_picture };
	int32_t found [ 3 ] = { -1, -1, -1 };
	image::picture color;
	image::picture bumps;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( named [ i ]->empty ( ) || ( i == 2 && !leaves ) )
			continue;

		found [ i ] = gather_image ( folder, *named [ i ], out );

		if ( found [ i ] >= 0 )
			continue;

		why = stock::writer ( ).add ( "its picture " ).add ( *named [ i ] ).add ( " is not in the tree's folder" ).take ( );

		return false;

	}

	bool painted = found [ 0 ] >= 0 || coloring_bark ( by, color, bumps );

	if ( painted && found [ 0 ] < 0 ) {

		found [ 0 ] = trees_picture ( "bark.png", color, out );
		found [ 1 ] = found [ 1 ] >= 0 ? found [ 1 ] : trees_picture ( "bark bumps.png", bumps, out );

	}

	if ( painted && leaves && found [ 2 ] < 0 )
		found [ 2 ] = coloring_leaf ( by, color ) ? trees_picture ( "leaves.png", color, out ) : -1;

	if ( found [ 0 ] < 0 || ( leaves && found [ 2 ] < 0 ) ) {

		why = stock::text ( "there is no memory left for its pictures" );

		return false;

	}

	out.parts [ 0 ].image = found [ 0 ];
	out.parts [ 0 ].bumps = found [ 1 ];

	if ( out.parts.count ( ) > 1 )
		out.parts [ 1 ].image = found [ 2 ];

	return true;

}

int32_t models::trees_picture ( const char* name, const image::picture& painted, model& out ) {

	model_image one;

	if ( !image::png_write ( painted, one.bytes ) )
		return -1;

	one.name = stock::text ( name );
	one.source = out.images.count ( );
	out.images.push ( stock::move ( one ) );

	return out.images.count ( ) - 1;

}

void models::trees_vertex ( model& out, stock::vector3 place, stock::vector3 normal, float u, float v, const model_sway& sway ) {

	model_vertex one;

	one.position [ 0 ] = place.x;
	one.position [ 1 ] = place.y;
	one.position [ 2 ] = place.z;
	one.normal [ 0 ] = normal.x;
	one.normal [ 1 ] = normal.y;
	one.normal [ 2 ] = normal.z;
	one.uv [ 0 ] = u;
	one.uv [ 1 ] = v;
	out.vertices.push ( one );
	out.sways.push ( sway );

}