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

	if ( data.columns < 1 || data.rows < 1 || data.columns > SKINS_GRID_MOST || data.rows > SKINS_GRID_MOST || shapes > MOLDS_MOST ) {

		why = stock::text ( shapes > MOLDS_MOST ? "a sprite has at most 64 shapes" : "the grid of a sprite's shapes is 1 to 64 cells each way" );

		return false;

	}

	int32_t floats = skins_vertex_count ( data.columns, data.rows ) * 2;
	int32_t wanted = MOLDS_HEAD_BYTES + shapes * floats * 4;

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

	int32_t across = static_cast < int32_t > ( columns ) + 1;
	int32_t wide = static_cast < int32_t > ( to_columns ) + 1;
	int32_t count = skins_vertex_count ( to_columns, to_rows );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		float x = static_cast < float > ( i % wide ) / static_cast < float > ( to_columns ) * static_cast < float > ( columns );
		float y = static_cast < float > ( i / wide ) / static_cast < float > ( to_rows ) * static_cast < float > ( rows );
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

void animation::molds_fit ( mold_data& data, uint32_t columns, uint32_t rows ) {

	if ( data.columns == columns && data.rows == rows )
		return;

	for ( mold_shape& shape : data.shapes ) {

		stock::list < float > made;

		molds_resample ( shape.moves.data ( ), data.columns, data.rows, columns, rows, made );
		shape.moves = stock::move ( made );

	}

	data.columns = columns;
	data.rows = rows;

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

bool animation::molds_sum ( const world::world& in, world::entity one, uint32_t columns, uint32_t rows, stock::list < float >& out ) {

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

	if ( grid [ 0 ] < 1 || grid [ 1 ] < 1 || grid [ 0 ] > SKINS_GRID_MOST || grid [ 1 ] > SKINS_GRID_MOST )
		return false;

	int32_t floats = skins_vertex_count ( grid [ 0 ], grid [ 1 ] ) * 2;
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

	if ( any && ( grid [ 0 ] != columns || grid [ 1 ] != rows ) ) {

		stock::list < float > fitted;

		molds_resample ( out.data ( ), grid [ 0 ], grid [ 1 ], columns, rows, fitted );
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

void animation::molds_ease ( mold_data& data, int32_t which, const mold_grab& grab, float amount, bool smooth ) {

	const int32_t steps [ 4 ] [ 2 ] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
	mold_shape& shape = data.shapes [ which ];
	stock::list < float > before = shape.moves;
	int32_t columns = static_cast < int32_t > ( data.columns );
	int32_t rows = static_cast < int32_t > ( data.rows );

	for ( int32_t i = 0; i < grab.points.count ( ); i++ ) {

		int32_t point = grab.points [ i ];
		int32_t column = point % ( columns + 1 );
		int32_t row = point / ( columns + 1 );
		float wanted [ 2 ] = { };
		float share = stock::clamp ( amount * grab.shares [ i ], 0.0f, 1.0f );
		int32_t near = 0;

		for ( int32_t n = 0; smooth && n < 4; n++ ) {

			int32_t c = column + steps [ n ] [ 0 ];
			int32_t r = row + steps [ n ] [ 1 ];

			if ( c < 0 || r < 0 || c > columns || r > rows )
				continue;

			wanted [ 0 ] += before [ ( r * ( columns + 1 ) + c ) * 2 ];
			wanted [ 1 ] += before [ ( r * ( columns + 1 ) + c ) * 2 + 1 ];
			near++;

		}

		for ( int32_t c = 0; c < 2; c++ )
			shape.moves [ point * 2 + c ] = stock::lerp ( before [ point * 2 + c ], near > 0 ? wanted [ c ] / static_cast < float > ( near ) : 0.0f, share );

	}

}