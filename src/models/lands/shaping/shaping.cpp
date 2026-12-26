#include "models/lands/shaping/shaping.h"
#include "models/outfits/wearing/wearing.h"
#include "content/packs/mounting/mounting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::lands_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::text bare = outfits_bare ( path );
	stock::shared < land_survey > ground;
	land_plan plan;
	land_asked asked;

	out = model ( );

	if ( !lands_file ( bare, plan, why ) || !lands_ask ( outfits_words ( path ), plan, asked, why ) || !surveys_find ( stock::path_normalize ( stock::path_join ( stock::path_parent ( bare ), plan.heights ) ), ground, why ) )
		return false;

	bool one = asked.tile [ 0 ] >= 0;
	int32_t count = one ? 1 : plan.tiles [ 0 ] * plan.tiles [ 1 ];

	for ( int32_t i = 0; i < count; i++ ) {

		land_shape work = { .plan = plan, .ground = *ground.get ( ), .out = out };

		work.tile [ 0 ] = one ? asked.tile [ 0 ] : i % plan.tiles [ 0 ];
		work.tile [ 1 ] = one ? asked.tile [ 1 ] : i / plan.tiles [ 0 ];

		if ( lands_shape ( work, why ) )
			continue;

		out = model ( );

		return false;

	}

	model_tangents ( out, 0, 0 );
	model_bounds ( out );

	return model_valid ( out, why );

}

bool models::lands_file ( const stock::text& path, land_plan& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !content::mounting_fetch ( path, "a land", LAND_BYTES_MOST, bytes, why ) )
		return false;

	return lands_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

}

void models::lands_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	land_plan plan;
	stock::text why;

	out.clear ( );

	if ( lands_file ( outfits_bare ( path ), plan, why ) )
		out.push ( stock::path_normalize ( plan.heights ) );

}

bool models::lands_rests_on ( const stock::text& full, const stock::text& changed ) {

	stock::list < stock::text > beside;
	stock::text bare = outfits_bare ( full );

	if ( !lands_is ( bare ) )
		return false;

	if ( bare == changed )
		return true;

	lands_side_files ( bare, beside );

	return !beside.empty ( ) && stock::path_normalize ( stock::path_join ( stock::path_parent ( bare ), beside [ 0 ] ) ) == changed;

}

bool models::lands_shape ( land_shape& work, stock::text& why ) {

	const int32_t all [ 2 ] = { work.ground.columns, work.ground.rows };
	int32_t first = work.out.indices.count ( );
	float wanted = 0.0f;

	for ( int32_t i = 0; i < 2; i++ ) {

		work.wide [ i ] = static_cast < float > ( all [ i ] ) / static_cast < float > ( work.plan.tiles [ i ] );
		work.from [ i ] = work.wide [ i ] * static_cast < float > ( work.tile [ i ] );
		wanted = stock::max ( wanted, work.wide [ i ] );

	}

	if ( wanted > static_cast < float > ( LAND_CELLS_MOST ) ) {

		why = stock::writer ( ).add ( "a tile of land is at most " ).number ( LAND_CELLS_MOST ).add ( " pixels of its picture wide; give this one more tiles" ).take ( );

		return false;

	}

	work.cells = 1;

	while ( static_cast < float > ( work.cells ) < wanted )
		work.cells *= 2;

	int32_t side = work.cells + 1;

	work.heights.reserve ( side * side );

	for ( int32_t y = 0; y < side; y++ ) {

		for ( int32_t x = 0; x < side; x++ ) {

			float at [ 2 ];

			lands_across ( work, x, y, at );
			work.heights.push ( surveys_height ( work.ground, at [ 0 ], at [ 1 ] ) * work.plan.size [ 1 ] );

		}

	}

	work.errors.fill ( side * side, 0.0f );
	work.places.fill ( side * side, -1 );
	lands_errors ( work );
	lands_split ( work, 0, 0, work.cells, work.cells, work.cells, 0 );
	lands_split ( work, work.cells, work.cells, 0, 0, 0, work.cells );

	if ( work.out.vertices.count ( ) > MODEL_VERTICES_MOST ) {

		why = stock::text ( "the land has more points than a model takes; raise its detail or show it tile by tile" );

		return false;

	}

	if ( work.out.indices.count ( ) == first )
		return true;

	model_part& made = work.out.parts.emplace ( );

	made.first_index = first;
	made.index_count = work.out.indices.count ( ) - first;
	made.material = stock::text ( LAND_MATERIAL );
	made.color [ 0 ] = 0.35f;
	made.color [ 1 ] = 0.4f;
	made.color [ 2 ] = 0.27f;
	made.rough = 0.95f;

	return true;

}

void models::lands_corners ( int32_t triangle, int32_t cells, int32_t ( &a ) [ 2 ], int32_t ( &b ) [ 2 ] ) {

	int32_t id = triangle + 2;
	int32_t c [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		a [ i ] = b [ i ] = 0;

	if ( id & 1 )
		b [ 0 ] = b [ 1 ] = c [ 0 ] = cells;
	else
		a [ 0 ] = a [ 1 ] = c [ 1 ] = cells;

	while ( ( id >>= 1 ) > 1 ) {

		for ( int32_t i = 0; i < 2; i++ ) {

			int32_t middle = ( a [ i ] + b [ i ] ) >> 1;

			if ( id & 1 ) {

				b [ i ] = a [ i ];
				a [ i ] = c [ i ];

			} else {

				a [ i ] = b [ i ];
				b [ i ] = c [ i ];

			}

			c [ i ] = middle;

		}

	}

}

void models::lands_errors ( land_shape& work ) {

	int32_t side = work.cells + 1;
	int32_t count = work.cells * work.cells * 2 - 2;
	int32_t parents = count - work.cells * work.cells;

	for ( int32_t y = 0; y < work.cells; y++ ) {

		for ( int32_t x = 0; x < work.cells; x++ ) {

			if ( !lands_hole ( work, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f ) )
				continue;

			for ( int32_t k = 0; k < 4; k++ )
				work.errors [ ( y + ( k >> 1 ) ) * side + x + ( k & 1 ) ] = LAND_WHOLE_ERROR;

		}

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		int32_t a [ 2 ];
		int32_t b [ 2 ];

		lands_corners ( i, work.cells, a, b );

		int32_t x = ( a [ 0 ] + b [ 0 ] ) >> 1;
		int32_t y = ( a [ 1 ] + b [ 1 ] ) >> 1;
		int32_t c [ 2 ] = { x + y - a [ 1 ], y + a [ 0 ] - x };
		int32_t middle = y * side + x;
		float flat = ( work.heights [ a [ 1 ] * side + a [ 0 ] ] + work.heights [ b [ 1 ] * side + b [ 0 ] ] ) * 0.5f;
		float error = stock::max ( work.errors [ middle ], stock::abs ( flat - work.heights [ middle ] ) );

		if ( i < parents ) {

			error = stock::max ( error, work.errors [ ( ( a [ 1 ] + c [ 1 ] ) >> 1 ) * side + ( ( a [ 0 ] + c [ 0 ] ) >> 1 ) ] );
			error = stock::max ( error, work.errors [ ( ( b [ 1 ] + c [ 1 ] ) >> 1 ) * side + ( ( b [ 0 ] + c [ 0 ] ) >> 1 ) ] );

		}

		work.errors [ middle ] = error;

	}

}

void models::lands_split ( land_shape& work, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t cx, int32_t cy ) {

	int32_t x = ( ax + bx ) >> 1;
	int32_t y = ( ay + by ) >> 1;

	if ( stock::abs ( ax - cx ) + stock::abs ( ay - cy ) > 1 && work.errors [ y * ( work.cells + 1 ) + x ] > work.plan.detail ) {

		lands_split ( work, cx, cy, ax, ay, x, y );
		lands_split ( work, bx, by, cx, cy, x, y );

		return;

	}

	const int32_t corners [ 3 ] [ 2 ] = { { ax, ay }, { bx, by }, { cx, cy } };

	if ( !lands_hole ( work, static_cast < float > ( ax + bx + cx ) / 3.0f, static_cast < float > ( ay + by + cy ) / 3.0f ) )
		lands_put ( work, corners );

}

void models::lands_put ( land_shape& work, const int32_t ( &corners ) [ 3 ] [ 2 ] ) {

	for ( const int32_t ( &one ) [ 2 ] : corners )
		work.out.indices.push ( lands_point ( work, one [ 0 ], one [ 1 ] ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		const int32_t ( &a ) [ 2 ] = corners [ i ];
		const int32_t ( &b ) [ 2 ] = corners [ ( i + 1 ) % 3 ];

		for ( int32_t k = 0; k < 2; k++ ) {

			bool low = a [ k ] == 0 && b [ k ] == 0 && work.tile [ k ] > 0;
			bool high = a [ k ] == work.cells && b [ k ] == work.cells && work.tile [ k ] < work.plan.tiles [ k ] - 1;

			if ( low || high )
				lands_skirt ( work, a, b );

		}

	}

}

void models::lands_skirt ( land_shape& work, const int32_t ( &a ) [ 2 ], const int32_t ( &b ) [ 2 ] ) {

	float deep = stock::max ( work.plan.size [ 0 ] / static_cast < float > ( work.plan.tiles [ 0 ] ), work.plan.size [ 2 ] / static_cast < float > ( work.plan.tiles [ 1 ] ) ) * LAND_SKIRT;
	uint32_t top [ 2 ] = { lands_point ( work, a [ 0 ], a [ 1 ] ), lands_point ( work, b [ 0 ], b [ 1 ] ) };
	uint32_t low [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		model_vertex made = work.out.vertices [ static_cast < int32_t > ( top [ i ] ) ];

		made.position [ 1 ] -= deep;
		low [ i ] = static_cast < uint32_t > ( work.out.vertices.count ( ) );
		work.out.vertices.push ( made );

	}

	const uint32_t made [ 6 ] = { top [ 0 ], low [ 0 ], low [ 1 ], top [ 0 ], low [ 1 ], top [ 1 ] };

	work.out.indices.add ( made, 6 );

}

uint32_t models::lands_point ( land_shape& work, int32_t column, int32_t row ) {

	int32_t& place = work.places [ row * ( work.cells + 1 ) + column ];

	if ( place >= 0 )
		return static_cast < uint32_t > ( place );

	const int32_t all [ 2 ] = { work.ground.columns, work.ground.rows };
	const float* size = work.plan.size;
	model_vertex made;
	float at [ 2 ];

	lands_across ( work, column, row, at );

	for ( int32_t i = 0; i < 2; i++ ) {

		float share = at [ i ] / static_cast < float > ( all [ i ] );
		float before [ 2 ] = { at [ 0 ] - ( i == 0 ? 1.0f : 0.0f ), at [ 1 ] - ( i == 1 ? 1.0f : 0.0f ) };
		float after [ 2 ] = { at [ 0 ] + ( i == 0 ? 1.0f : 0.0f ), at [ 1 ] + ( i == 1 ? 1.0f : 0.0f ) };
		float run = stock::min ( after [ i ], static_cast < float > ( all [ i ] ) ) - stock::max ( before [ i ], 0.0f );
		float rise = ( surveys_height ( work.ground, after [ 0 ], after [ 1 ] ) - surveys_height ( work.ground, before [ 0 ], before [ 1 ] ) ) * size [ 1 ];

		made.uv [ i ] = share;
		made.position [ i * 2 ] = ( share - 0.5f ) * size [ i * 2 ];
		made.normal [ i * 2 ] = -rise / ( run * size [ i * 2 ] / static_cast < float > ( all [ i ] ) );

	}

	made.position [ 1 ] = work.heights [ row * ( work.cells + 1 ) + column ];

	float length = stock::sqrt ( made.normal [ 0 ] * made.normal [ 0 ] + 1.0f + made.normal [ 2 ] * made.normal [ 2 ] );

	for ( float& one : made.normal )
		one /= length;

	place = work.out.vertices.count ( );
	work.out.vertices.push ( made );

	return static_cast < uint32_t > ( place );

}

void models::lands_across ( const land_shape& work, int32_t column, int32_t row, float ( &out ) [ 2 ] ) {

	out [ 0 ] = work.from [ 0 ] + work.wide [ 0 ] * static_cast < float > ( column ) / static_cast < float > ( work.cells );
	out [ 1 ] = work.from [ 1 ] + work.wide [ 1 ] * static_cast < float > ( row ) / static_cast < float > ( work.cells );

}

bool models::lands_hole ( const land_shape& work, float column, float row ) {

	float share = 1.0f / static_cast < float > ( work.cells );

	return surveys_open ( work.ground, static_cast < int32_t > ( work.from [ 0 ] + work.wide [ 0 ] * column * share ), static_cast < int32_t > ( work.from [ 1 ] + work.wide [ 1 ] * row * share ) );

}