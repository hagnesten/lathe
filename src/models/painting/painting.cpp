#include "models/painting/painting.h"
#include "image/png/png.h"
#include "stock/essentials/basics/basics.h"

bool models::painting_same ( const painting_ink& a, const painting_ink& b ) {

	return a.parts [ 0 ] == b.parts [ 0 ] && a.parts [ 1 ] == b.parts [ 1 ] && a.parts [ 2 ] == b.parts [ 2 ] && a.parts [ 3 ] == b.parts [ 3 ];

}

bool models::painting_apply ( model& made, const stock::list < painting_ink >& inks, const stock::list < int32_t >& point_of ) {

	int32_t triangles = made.indices.count ( ) / 3;
	bool one_ink = true;

	if ( triangles == 0 || inks.empty ( ) || point_of.count ( ) != made.vertices.count ( ) )
		return false;

	const painting_ink& first = inks [ point_of [ static_cast < int32_t > ( made.indices [ 0 ] ) ] ];

	for ( uint32_t index : made.indices )
		one_ink = one_ink && painting_same ( first, inks [ point_of [ static_cast < int32_t > ( index ) ] ] );

	if ( one_ink ) {

		for ( model_part& part : made.parts )
			for ( int32_t k = 0; k < 4; k++ )
				part.color [ k ] = static_cast < float > ( first.parts [ k ] ) / 255.0f;

		return true;

	}

	if ( triangles > PAINTING_TRIANGLES_MOST )
		return false;

	int32_t across = 1;

	while ( static_cast < int64_t > ( across ) * across < triangles )
		across *= 2;

	int32_t down = ( triangles + across - 1 ) / across;
	image::picture sheet;
	stock::list < model_vertex > vertices;
	model_image kept;

	if ( !sheet.create ( across * PAINTING_CELL, down * PAINTING_CELL, image::layout::RGBA8 ) )
		return false;

	vertices.reserve ( triangles * 3 );

	for ( int32_t y = 0; y < sheet.height; y++ )
		stock::bytes_zero ( sheet.row ( y ), sheet.row_bytes ( ) );

	for ( int32_t t = 0; t < triangles; t++ ) {

		int32_t x = t % across * PAINTING_CELL;
		int32_t y = t / across * PAINTING_CELL;
		uint8_t* texels [ 4 ] = { sheet.row ( y ) + x * 4, sheet.row ( y ) + x * 4 + 4, sheet.row ( y + 1 ) + x * 4, sheet.row ( y + 1 ) + x * 4 + 4 };
		const painting_ink* corner [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t from = static_cast < int32_t > ( made.indices [ t * 3 + k ] );
			model_vertex one = made.vertices [ from ];

			corner [ k ] = &inks [ point_of [ from ] ];
			one.uv [ 0 ] = ( static_cast < float > ( x + ( k == 1 ? 1 : 0 ) ) + 0.5f ) / static_cast < float > ( sheet.width );
			one.uv [ 1 ] = ( static_cast < float > ( y + ( k == 2 ? 1 : 0 ) ) + 0.5f ) / static_cast < float > ( sheet.height );
			made.indices [ t * 3 + k ] = static_cast < uint32_t > ( vertices.count ( ) );
			vertices.push ( one );

		}

		for ( int32_t k = 0; k < 4; k++ ) {

			for ( int32_t at = 0; at < 3; at++ )
				texels [ at ] [ k ] = corner [ at ]->parts [ k ];

			texels [ 3 ] [ k ] = static_cast < uint8_t > ( stock::clamp ( corner [ 1 ]->parts [ k ] + corner [ 2 ]->parts [ k ] - corner [ 0 ]->parts [ k ], 0, 255 ) );

		}

	}

	if ( !image::png_write ( sheet, kept.bytes ) )
		return false;

	kept.name = stock::text ( "colors" );
	kept.source = made.images.count ( );
	made.vertices = stock::move ( vertices );
	made.sways.clear ( );

	for ( model_part& part : made.parts ) {

		part.image = made.images.count ( );

		for ( float& one : part.color )
			one = 1.0f;

	}

	made.images.push ( stock::move ( kept ) );
	model_tangents ( made, 0, 0 );

	return true;

}