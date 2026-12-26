#include "fonts/writing/curves/curves.h"
#include "fonts/writing/builder/builder.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void fonts::curves_shares ( const styling& made, const view& store, stock::list < float >& out ) {

	view regions = store.rest ( store.u32 ( 2 ) );
	int64_t axes = regions.u16 ( 0 );
	int32_t count = regions.u16 ( 2 );

	out.clear ( );

	if ( axes != made.axes.count ( ) || !regions.holds ( 4, count * axes * 6 ) )
		return;

	for ( int32_t i = 0; i < count; i++ )
		out.push ( static_cast < float > ( styling_region ( made, regions, 4 + i * axes * 6 ) ) );

}

double fonts::curves_advance ( const styling& made, uint32_t glyph ) {

	view table = styling_table ( made, "HVAR" );
	view map = table.u32 ( 8 ) != 0 ? table.rest ( table.u32 ( 8 ) ) : view ( );
	uint32_t outer = 0;
	uint32_t inner = glyph;

	if ( table.empty ( ) )
		return 0.0;

	if ( !map.empty ( ) ) {

		bool large = map.u8 ( 0 ) == 1;
		uint32_t count = large ? map.u32 ( 2 ) : map.u16 ( 2 );
		int32_t size = ( map.u8 ( 1 ) >> 4 & 3 ) + 1;
		int32_t bits = ( map.u8 ( 1 ) & 15 ) + 1;

		if ( count == 0 )
			return 0.0;

		uint32_t entry = cff_offset ( map, ( large ? 6 : 4 ) + static_cast < int64_t > ( stock::min ( glyph, count - 1 ) ) * size, size );

		outer = entry >> bits;
		inner = entry & ( ( 1u << bits ) - 1u );

	}

	return styling_stored ( made, table.rest ( table.u32 ( 4 ) ), outer, inner );

}

void fonts::curves_letter ( const outline& shape, stock::list < uint8_t >& out ) {

	float x = 0.0f;
	float y = 0.0f;
	int32_t at = 0;

	for ( outline_step step : shape.steps ) {

		int32_t count = outline_step_points ( step );

		for ( int32_t i = 0; i < count; i++ ) {

			const point& given = shape.points [ at++ ];
			float next_x = stock::floor ( stock::clamp ( given.x, -16000.0f, 16000.0f ) + 0.5f );
			float next_y = stock::floor ( stock::clamp ( given.y, -16000.0f, 16000.0f ) + 0.5f );

			builder_cff_number ( out, next_x - x );
			builder_cff_number ( out, next_y - y );
			x = next_x;
			y = next_y;

		}

		builder_u8 ( out, step == outline_step::MOVE ? CURVES_MOVE : step == outline_step::LINE ? CURVES_LINE : CURVES_BEND );

	}

	builder_u8 ( out, CURVES_END );

}

bool fonts::curves_write ( styling& made, stock::list < uint8_t >& out ) {

	stock::list < stock::list < uint8_t > > letters;
	stock::list < stock::list < uint8_t > > names;
	stock::list < stock::list < uint8_t > > tops;
	stock::list < stock::list < uint8_t > > none;
	stock::list < float > shares;
	cff_font font = made.from.charstrings;
	int64_t total = 0;

	curves_shares ( made, font.store, shares );
	font.shares = shares.data ( );
	font.share_count = shares.count ( );
	made.advances.clear ( );
	made.bearings.clear ( );

	for ( int32_t glyph = 0; glyph < made.from.glyph_count; glyph++ ) {

		outline shape;
		float width = 0.0f;

		if ( !cff_outline ( font, static_cast < uint32_t > ( glyph ), shape, width ) )
			return false;

		stock::list < uint8_t >& one = letters.emplace ( );
		extent box = outline_extent ( shape );
		double advance = face_glyph_metrics ( made.from, static_cast < uint32_t > ( glyph ) ).advance + curves_advance ( made, static_cast < uint32_t > ( glyph ) );

		curves_letter ( shape, one );
		total += one.count ( );
		made.advances.push ( stock::round_to_int32 ( stock::clamp ( stock::floor ( advance + 0.5 ), 0.0, 65535.0 ) ) );
		made.bearings.push ( box.any ? stock::round_to_int32 ( stock::clamp ( box.x_least, -16000.0f, 16000.0f ) ) : 0 );

		if ( total > STYLING_BYTES_MOST )
			return false;

	}

	names.emplace ( ).add ( reinterpret_cast < const uint8_t* > ( "Styled" ), 6 );

	stock::list < uint8_t >& top = tops.emplace ( );

	builder_u8 ( top, CURVES_WIDE );
	builder_u32 ( top, 0 );
	builder_u8 ( top, CFF_CHAR_STRINGS );
	out.clear ( );
	builder_u8 ( out, 1 );
	builder_u8 ( out, 0 );
	builder_u8 ( out, CURVES_HEAD );
	builder_u8 ( out, 4 );
	builder_cff_index ( out, names );
	builder_cff_index ( out, tops );

	int32_t place = out.count ( ) - 5;

	builder_cff_index ( out, none );
	builder_cff_index ( out, none );
	builder_set_u32 ( out, place, static_cast < uint32_t > ( out.count ( ) ) );
	builder_cff_index ( out, letters );

	return true;

}