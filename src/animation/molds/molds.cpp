#include "animation/molds/molds.h"
#include "animation/clips/clips.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool animation::molds_is ( const world::world& in, world::entity one ) {

	return in.types.morph_2d >= 0 && world::world_has ( in, one, in.types.morph_2d );

}

int32_t animation::molds_points ( uint32_t columns, uint32_t rows ) {

	if ( columns == 0 )
		return rows >= 3 && rows <= WEBS_POINTS_MOST ? static_cast < int32_t > ( rows ) : 0;

	return rows >= 1 && columns <= SKINS_GRID_MOST && rows <= SKINS_GRID_MOST ? skins_vertex_count ( columns, rows ) : 0;

}

bool animation::molds_decode ( const uint8_t* bytes, int32_t size, mold_data& data, stock::text& why ) {

	int32_t shapes = data.shapes.count ( );

	if ( size == 0 && shapes == 0 )
		return true;

	if ( size < MOLDS_HEAD_BYTES ) {

		why = stock::writer ( ).number ( shapes ).add ( " shapes are named, but there are no points for them" ).take ( );

		return false;

	}

	stock::bytes_copy ( &data.columns, bytes, 4 );
	stock::bytes_copy ( &data.rows, bytes + 4, 4 );

	if ( molds_points ( data.columns, data.rows ) == 0 || shapes > MOLDS_MOST ) {

		why = stock::text ( shapes > MOLDS_MOST ? "a sprite has at most 64 shapes" : "the grid of a sprite's shapes is 1 to 64 cells each way" );

		return false;

	}

	int32_t floats = molds_points ( data.columns, data.rows ) * 2;
	int32_t wanted = MOLDS_HEAD_BYTES + shapes * floats * 4;

	if ( size != wanted && data.columns == 0 ) {

		why = stock::writer ( ).add ( "the shapes hold " ).number ( size ).add ( " bytes, but " ).number ( shapes ).add ( " on a mesh of " ).natural ( data.rows ).add ( " points need " ).number ( wanted ).take ( );

		return false;

	}

	if ( size != wanted ) {

		why = stock::writer ( ).add ( "the shapes hold " ).number ( size ).add ( " bytes, but " ).number ( shapes ).add ( " on a " ).natural ( data.columns ).add ( " by " ).natural ( data.rows ).add ( " grid need " ).number ( wanted ).take ( );

		return false;

	}

	for ( int32_t s = 0; s < shapes; s++ ) {

		mold_shape& shape = data.shapes [ s ];

		shape.moves.fill ( floats, 0.0f );
		stock::bytes_copy ( shape.moves.data ( ), bytes + MOLDS_HEAD_BYTES + s * floats * 4, floats * 4 );

		for ( float move : shape.moves ) {

			if ( stock::is_finite ( move ) )
				continue;

			why = stock::writer ( ).add ( "a point of the shape " ).add ( shape.name ).add ( " is not a number" ).take ( );

			return false;

		}

	}

	return true;

}

void animation::molds_encode ( const mold_data& data, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( data.shapes.empty ( ) )
		return;

	out.add ( reinterpret_cast < const uint8_t* > ( &data.columns ), 4 );
	out.add ( reinterpret_cast < const uint8_t* > ( &data.rows ), 4 );

	for ( const mold_shape& shape : data.shapes )
		out.add ( reinterpret_cast < const uint8_t* > ( shape.moves.data ( ) ), shape.moves.count ( ) * 4 );

}

bool animation::molds_read ( const world::world& in, world::entity one, mold_data& out, stock::text& why ) {

	lathe::morph_2d held;
	stock::list < stock::text > names;

	out = mold_data ( );

	if ( !world::cells_read ( in, one, in.types.morph_2d, held ) ) {

		why = stock::text ( "the entity has no morph_2d" );

		return false;

	}

	clips_names_split ( world::store_text ( in.data, world::cells_handle ( held.names ) ), names );

	for ( const stock::text& name : names ) {

		mold_shape shape;

		shape.name = name;
		out.shapes.push ( stock::move ( shape ) );

	}

	world::store_handle shapes = world::cells_handle ( held.shapes );

	return molds_decode ( world::store_bytes ( in.data, shapes ), world::store_size ( in.data, shapes ), out, why );

}

bool animation::molds_write ( world::world& in, world::entity one, const mold_data& data ) {

	lathe::morph_2d held;
	stock::list < uint8_t > bytes;
	stock::list < stock::text > names;

	if ( !world::cells_read ( in, one, in.types.morph_2d, held ) )
		return false;

	for ( const mold_shape& shape : data.shapes )
		names.push ( shape.name );

	world::store_handle shapes = world::cells_handle ( held.shapes );
	world::store_handle lines = world::cells_handle ( held.names );

	molds_encode ( data, bytes );

	if ( !world::store_put ( in.data, shapes, bytes.data ( ), bytes.count ( ) ) || !world::store_text_set ( in.data, lines, clips_names_join ( names ).get ( ) ) )
		return false;

	world::cells_hold ( held.shapes, shapes );
	world::cells_hold ( held.names, lines );

	return world::cells_write ( in, one, in.types.morph_2d, held );

}

void animation::molds_resample ( const float* from, uint32_t columns, uint32_t rows, uint32_t to_columns, uint32_t to_rows, stock::list < float >& out ) {

	web at;

	webs_grid ( to_columns, to_rows, at );
	molds_sample ( from, columns, rows, at, out );

}

void animation::molds_sample ( const float* from, uint32_t columns, uint32_t rows, const web& at, stock::list < float >& out ) {

	int32_t across = static_cast < int32_t > ( columns ) + 1;

	out.clear ( );

	for ( stock::vector2 point : at.points ) {

		float x = point.x * static_cast < float > ( columns );
		float y = point.y * static_cast < float > ( rows );
		int32_t left = stock::min ( static_cast < int32_t > ( x ), static_cast < int32_t > ( columns ) - 1 );
		int32_t low = stock::min ( static_cast < int32_t > ( y ), static_cast < int32_t > ( rows ) - 1 );
		float right_share = x - static_cast < float > ( left );
		float high_share = y - static_cast < float > ( low );
		const float* below = from + ( low * across + left ) * 2;
		const float* above = below + across * 2;

		for ( int32_t c = 0; c < 2; c++ )
			out.push ( stock::lerp ( stock::lerp ( below [ c ], below [ c + 2 ], right_share ), stock::lerp ( above [ c ], above [ c + 2 ], right_share ), high_share ) );

	}

}

void animation::molds_fit ( mold_data& data, const skin_data& skin ) {

	uint32_t columns = skin.own ? 0u : skin.columns;
	uint32_t rows = skin.own ? static_cast < uint32_t > ( skin.mesh.points.count ( ) ) : skin.rows;

	if ( data.columns == columns && data.rows == rows )
		return;

	for ( mold_shape& shape : data.shapes ) {

		stock::list < float > made;

		if ( data.columns == 0 )
			made.fill ( skins_count ( skin ) * 2, 0.0f );
		else if ( skin.own )
			molds_sample ( shape.moves.data ( ), data.columns, data.rows, skin.mesh, made );
		else
			molds_resample ( shape.moves.data ( ), data.columns, data.rows, columns, rows, made );

		shape.moves = stock::move ( made );

	}

	data.columns = columns;
	data.rows = rows;

}

void animation::molds_carry ( mold_data& data, const web& from, const skin_data& skin ) {

	stock::list < web_side > sides;
	stock::list < web_share > shares;
	web to;

	if ( data.columns != 0 || static_cast < int32_t > ( data.rows ) != from.points.count ( ) ) {

		molds_fit ( data, skin );

		return;

	}

	if ( skin.own )
		to = skin.mesh;
	else
		webs_grid ( skin.columns, skin.rows, to );

	webs_sides ( from, sides );

	for ( stock::vector2 point : to.points )
		webs_carry ( from, sides, point, shares.emplace ( ) );

	for ( mold_shape& shape : data.shapes ) {

		stock::list < float > made;

		for ( const web_share& share : shares )
			for ( int32_t c = 0; c < 2; c++ )
				made.push ( shape.moves [ share.from [ 0 ] * 2 + c ] * share.part [ 0 ] + shape.moves [ share.from [ 1 ] * 2 + c ] * share.part [ 1 ] + shape.moves [ share.from [ 2 ] * 2 + c ] * share.part [ 2 ] );

		shape.moves = stock::move ( made );

	}

	data.columns = skin.own ? 0u : skin.columns;
	data.rows = skin.own ? static_cast < uint32_t > ( to.points.count ( ) ) : skin.rows;

}

int32_t animation::molds_find ( const mold_data& data, const char* name ) {

	for ( int32_t i = 0; name && i < data.shapes.count ( ); i++ )
		if ( stock::equal ( data.shapes [ i ].name.get ( ), name ) )
			return i;

	return -1;

}

float animation::molds_weight ( const world::world& in, world::entity one, const char* name ) {

	lathe::morph_2d held;

	return world::cells_read ( in, one, in.types.morph_2d, held ) ? held.get ( name ) * held.amount : 0.0f;

}

bool animation::molds_sum ( const world::world& in, world::entity one, const skin_data& skin, stock::list < float >& out ) {

	lathe::morph_2d held;
	uint32_t grid [ 2 ] = { };

	if ( !world::cells_read ( in, one, in.types.morph_2d, held ) || held.amount == 0.0f )
		return false;

	world::store_handle shapes = world::cells_handle ( held.shapes );
	const char* names = world::store_text ( in.data, world::cells_handle ( held.names ) );
	const uint8_t* bytes = world::store_bytes ( in.data, shapes );
	int32_t size = world::store_size ( in.data, shapes );

	if ( !names || !names [ 0 ] || size < MOLDS_HEAD_BYTES )
		return false;

	stock::bytes_copy ( grid, bytes, MOLDS_HEAD_BYTES );

	int32_t floats = molds_points ( grid [ 0 ], grid [ 1 ] ) * 2;

	if ( floats == 0 || ( grid [ 0 ] == 0 && ( !skin.own || floats != skins_count ( skin ) * 2 ) ) )
		return false;

	bool any = false;

	for ( int32_t at = MOLDS_HEAD_BYTES; names && at + floats * 4 <= size; at += floats * 4 ) {

		int32_t end = 0;

		while ( names [ end ] && names [ end ] != '\n' )
			end++;

		int32_t slot = held.find ( lathe::event_key ( stock::text ( names, end ).get ( ) ) );
		float weight = slot >= 0 ? held.values [ slot ] * held.amount : 0.0f;

		names = names [ end ] ? names + end + 1 : nullptr;

		if ( weight == 0.0f || !stock::is_finite ( weight ) )
			continue;

		if ( !any )
			out.fill ( floats, 0.0f );

		any = true;

		for ( int32_t i = 0; i < floats; i++ ) {

			float move = 0.0f;

			stock::bytes_copy ( &move, bytes + at + i * 4, 4 );
			out [ i ] += move * weight;

		}

	}

	if ( any && grid [ 0 ] != 0 && ( skin.own || grid [ 0 ] != skin.columns || grid [ 1 ] != skin.rows ) ) {

		stock::list < float > fitted;

		if ( skin.own )
			molds_sample ( out.data ( ), grid [ 0 ], grid [ 1 ], skin.mesh, fitted );
		else
			molds_resample ( out.data ( ), grid [ 0 ], grid [ 1 ], skin.columns, skin.rows, fitted );

		out = stock::move ( fitted );

	}

	return any;

}

bool animation::molds_reach ( const stock::list < double >& points, double x, double y, double radius, mold_grab& out ) {

	out.points.clear ( );
	out.shares.clear ( );

	for ( int32_t i = 0; i * 2 + 1 < points.count ( ); i++ ) {

		double across = points [ i * 2 ] - x;
		double up = points [ i * 2 + 1 ] - y;
		double near = 1.0 - ( across * across + up * up ) / ( radius * radius );

		if ( !( near > 0.0 ) )
			continue;

		out.points.push ( i );
		out.shares.push ( static_cast < float > ( near * near ) );

	}

	return !out.points.empty ( );

}

void animation::molds_pull ( const world::world& in, world::entity one, const skin_data& skin, mold_shape& shape, const mold_grab& grab, float weight, double x, double y ) {

	float size [ 2 ] = { };
	float pivot [ 2 ] = { };

	skins_sprite ( in, one, size, pivot );

	if ( stock::abs ( weight ) < MOLDS_FAINT || size [ 0 ] == 0.0f || size [ 1 ] == 0.0f )
		return;

	for ( int32_t i = 0; i < grab.points.count ( ); i++ ) {

		affine_2d back;
		int32_t point = grab.points [ i ];
		float across = 0.0f;
		float up = 0.0f;

		if ( !affine_invert ( skins_lean ( in, one, skin, point ), back ) )
			continue;

		affine_relative ( back, static_cast < float > ( x ), static_cast < float > ( y ), across, up );
		shape.moves [ point * 2 ] += across * grab.shares [ i ] / weight / size [ 0 ];
		shape.moves [ point * 2 + 1 ] += up * grab.shares [ i ] / weight / size [ 1 ];

	}

}

void animation::molds_ease ( mold_data& data, const skin_data& skin, int32_t which, const mold_grab& grab, float amount, bool smooth ) {

	mold_shape& shape = data.shapes [ which ];
	stock::list < float > before = shape.moves;
	stock::list < int32_t > near;

	for ( int32_t i = 0; i < grab.points.count ( ); i++ ) {

		int32_t point = grab.points [ i ];
		float wanted [ 2 ] = { };
		float share = stock::clamp ( amount * grab.shares [ i ], 0.0f, 1.0f );

		if ( smooth )
			skins_near ( skin, point, near );

		for ( int32_t other : near ) {

			wanted [ 0 ] += before [ other * 2 ];
			wanted [ 1 ] += before [ other * 2 + 1 ];

		}

		for ( int32_t c = 0; c < 2; c++ )
			shape.moves [ point * 2 + c ] = stock::lerp ( before [ point * 2 + c ], near.empty ( ) ? 0.0f : wanted [ c ] / static_cast < float > ( near.count ( ) ), share );

	}

}