#include "fonts/writing/builder/builder.h"
#include "fonts/file/view/view.h"
#include "fonts/file/glyf/glyf.h"
#include "fonts/file/cff/cff.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"

void fonts::builder_u8 ( stock::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );

}

void fonts::builder_u16 ( stock::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );

}

void fonts::builder_u32 ( stock::list < uint8_t >& out, uint32_t value ) {

	builder_u16 ( out, value >> 16 );
	builder_u16 ( out, value & 0xFFFF );

}

void fonts::builder_set_u16 ( stock::list < uint8_t >& out, int32_t at, uint32_t value ) {

	out [ at ] = static_cast < uint8_t > ( value >> 8 );
	out [ at + 1 ] = static_cast < uint8_t > ( value );

}

void fonts::builder_set_u32 ( stock::list < uint8_t >& out, int32_t at, uint32_t value ) {

	builder_set_u16 ( out, at, value >> 16 );
	builder_set_u16 ( out, at + 2, value & 0xFFFF );

}

void fonts::builder_pad ( stock::list < uint8_t >& out, int32_t multiple ) {

	while ( out.count ( ) % multiple != 0 )
		out.push ( 0 );

}

int32_t fonts::builder_power ( int32_t count ) {

	int32_t power = 1;

	while ( power * 2 <= count )
		power *= 2;

	return power;

}

int32_t fonts::builder_log ( int32_t count ) {

	int32_t log = 0;

	while ( ( 2 << log ) <= count )
		log++;

	return log;

}

int32_t fonts::builder_add_glyph ( font_builder& font, int32_t advance ) {

	builder_glyph& made = font.glyphs.emplace ( );

	made.advance = advance;

	return font.glyphs.count ( ) - 1;

}

void fonts::builder_contour ( builder_glyph& glyph, const builder_point* points, int32_t count ) {

	if ( count <= 0 )
		return;

	glyph.points.add ( points, count );
	glyph.ends.push ( glyph.points.count ( ) - 1 );

}

void fonts::builder_rectangle ( builder_glyph& glyph, int32_t x_least, int32_t y_least, int32_t x_most, int32_t y_most ) {

	builder_point corners [ 4 ] = { { x_least, y_least, true }, { x_least, y_most, true }, { x_most, y_most, true }, { x_most, y_least, true } };

	builder_contour ( glyph, corners, 4 );

}

void fonts::builder_map ( font_builder& font, uint32_t code, uint32_t glyph ) {

	font.codes.push ( builder_code { code, glyph } );

}

void fonts::builder_kern ( font_builder& font, uint32_t left, uint32_t right, int32_t value ) {

	font.kerning.push ( builder_pair { left, right, value } );

}

void fonts::builder_table_add ( font_builder& font, uint32_t name, const stock::list < uint8_t >& bytes ) {

	builder_table& made = font.extra.emplace ( );

	made.name = name;
	made.bytes = bytes;

}

fonts::builder_box fonts::builder_bounds ( const font_builder& font, uint32_t glyph, int32_t depth ) {

	builder_box made;

	if ( glyph >= static_cast < uint32_t > ( font.glyphs.count ( ) ) || depth > BUILDER_DEPTH_MOST )
		return made;

	const builder_glyph& given = font.glyphs [ static_cast < int32_t > ( glyph ) ];

	auto take = [ & ] ( int32_t x, int32_t y ) {

		if ( !made.any ) {

			made.x_least = x;
			made.x_most = x;
			made.y_least = y;
			made.y_most = y;
			made.any = true;

			return;

		}

		made.x_least = stock::min ( made.x_least, x );
		made.x_most = stock::max ( made.x_most, x );
		made.y_least = stock::min ( made.y_least, y );
		made.y_most = stock::max ( made.y_most, y );

	};

	for ( const builder_point& each : given.points )
		take ( each.x, each.y );

	for ( const builder_part& part : given.parts ) {

		builder_box inner = builder_bounds ( font, part.glyph, depth + 1 );

		if ( !inner.any )
			continue;

		take ( stock::round_to_int32 ( inner.x_least * part.scale ) + part.dx, stock::round_to_int32 ( inner.y_least * part.scale ) + part.dy );
		take ( stock::round_to_int32 ( inner.x_most * part.scale ) + part.dx, stock::round_to_int32 ( inner.y_most * part.scale ) + part.dy );

	}

	return made;

}

bool fonts::builder_outline ( const font_builder& font, uint32_t glyph, int32_t depth, float scale, float dx, float dy, outline& out ) {

	if ( glyph >= static_cast < uint32_t > ( font.glyphs.count ( ) ) || depth > BUILDER_DEPTH_MOST )
		return false;

	const builder_glyph& given = font.glyphs [ static_cast < int32_t > ( glyph ) ];
	glyf_shape shape;
	outline own;

	for ( const builder_point& each : given.points )
		shape.points.push ( glyf_point { static_cast < float > ( each.x ) * scale + dx, static_cast < float > ( each.y ) * scale + dy, each.on } );

	shape.ends.add ( given.ends.data ( ), given.ends.count ( ) );
	glyf_contours ( shape, own );
	outline_add ( out, own );

	for ( const builder_part& part : given.parts )
		if ( !builder_outline ( font, part.glyph, depth + 1, scale * part.scale, dx + static_cast < float > ( part.dx ) * scale, dy + static_cast < float > ( part.dy ) * scale, out ) )
			return false;

	return true;

}

void fonts::builder_head ( const font_builder& font, builder_box all, stock::list < uint8_t >& out ) {

	builder_u32 ( out, 0x00010000u );
	builder_u32 ( out, 0x00010000u );
	builder_u32 ( out, 0 );
	builder_u32 ( out, 0x5F0F3CF5u );
	builder_u16 ( out, 0x000B );
	builder_u16 ( out, static_cast < uint32_t > ( font.units_per_em ) );

	for ( int32_t i = 0; i < 4; i++ )
		builder_u32 ( out, 0 );

	builder_u16 ( out, static_cast < uint32_t > ( all.x_least ) );
	builder_u16 ( out, static_cast < uint32_t > ( all.y_least ) );
	builder_u16 ( out, static_cast < uint32_t > ( all.x_most ) );
	builder_u16 ( out, static_cast < uint32_t > ( all.y_most ) );
	builder_u16 ( out, font.weight >= 700 ? 1 : 0 );
	builder_u16 ( out, 8 );
	builder_u16 ( out, 2 );
	builder_u16 ( out, font.long_offsets ? 1 : 0 );
	builder_u16 ( out, 0 );

}

void fonts::builder_hhea ( const font_builder& font, builder_box all, stock::list < uint8_t >& out ) {

	int32_t widest = 0;

	for ( const builder_glyph& each : font.glyphs )
		widest = stock::max ( widest, each.advance );

	builder_u32 ( out, 0x00010000u );
	builder_u16 ( out, static_cast < uint32_t > ( font.ascender ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.descender ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.line_gap ) );
	builder_u16 ( out, static_cast < uint32_t > ( widest ) );
	builder_u16 ( out, static_cast < uint32_t > ( all.x_least ) );
	builder_u16 ( out, 0 );
	builder_u16 ( out, static_cast < uint32_t > ( all.x_most ) );
	builder_u16 ( out, 1 );
	builder_u16 ( out, 0 );
	builder_u16 ( out, 0 );

	for ( int32_t i = 0; i < 5; i++ )
		builder_u16 ( out, 0 );

	builder_u16 ( out, static_cast < uint32_t > ( font.glyphs.count ( ) ) );

}

void fonts::builder_maxp ( const font_builder& font, stock::list < uint8_t >& out ) {

	if ( font.cff ) {

		builder_u32 ( out, 0x00005000u );
		builder_u16 ( out, static_cast < uint32_t > ( font.glyphs.count ( ) ) );

		return;

	}

	int32_t points = 0;
	int32_t contours = 0;
	int32_t parts = 0;

	for ( const builder_glyph& each : font.glyphs ) {

		points = stock::max ( points, each.points.count ( ) );
		contours = stock::max ( contours, each.ends.count ( ) );
		parts = stock::max ( parts, each.parts.count ( ) );

	}

	builder_u32 ( out, 0x00010000u );
	builder_u16 ( out, static_cast < uint32_t > ( font.glyphs.count ( ) ) );
	builder_u16 ( out, static_cast < uint32_t > ( points ) );
	builder_u16 ( out, static_cast < uint32_t > ( contours ) );
	builder_u16 ( out, static_cast < uint32_t > ( points * 4 ) );
	builder_u16 ( out, static_cast < uint32_t > ( contours * 4 ) );
	builder_u16 ( out, 2 );

	for ( int32_t i = 0; i < 6; i++ )
		builder_u16 ( out, 0 );

	builder_u16 ( out, static_cast < uint32_t > ( parts ) );
	builder_u16 ( out, parts > 0 ? 1 : 0 );

}

void fonts::builder_os2 ( const font_builder& font, stock::list < uint8_t >& out ) {

	uint32_t first = 0xFFFF;
	uint32_t last = 0;

	for ( const builder_code& each : font.codes ) {

		first = stock::min ( first, stock::min ( each.code, 0xFFFFu ) );
		last = stock::max ( last, stock::min ( each.code, 0xFFFFu ) );

	}

	builder_u16 ( out, 4 );
	builder_u16 ( out, static_cast < uint32_t > ( font.units_per_em / 2 ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.weight ) );
	builder_u16 ( out, 5 );
	builder_u16 ( out, 0 );

	for ( int32_t i = 0; i < 10; i++ )
		builder_u16 ( out, 0 );

	builder_u16 ( out, 0 );

	for ( int32_t i = 0; i < 10; i++ )
		builder_u8 ( out, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		builder_u32 ( out, 0 );

	builder_u32 ( out, tag ( "LATH" ) );
	builder_u16 ( out, 0x00C0 | ( font.weight >= 700 ? 0x0020 : 0 ) );
	builder_u16 ( out, first );
	builder_u16 ( out, last );
	builder_u16 ( out, static_cast < uint32_t > ( font.ascender ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.descender ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.line_gap ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.ascender ) );
	builder_u16 ( out, static_cast < uint32_t > ( -font.descender ) );
	builder_u32 ( out, 1 );
	builder_u32 ( out, 0 );
	builder_u16 ( out, static_cast < uint32_t > ( font.ascender / 2 ) );
	builder_u16 ( out, static_cast < uint32_t > ( font.ascender * 7 / 10 ) );
	builder_u16 ( out, 0 );
	builder_u16 ( out, 32 );
	builder_u16 ( out, 2 );

}

void fonts::builder_name ( const font_builder& font, stock::list < uint8_t >& out ) {

	stock::list < stock::text > values;
	stock::text family = font.family.empty ( ) ? stock::text ( "Lathe Test" ) : font.family;
	stock::text style = font.style.empty ( ) ? stock::text ( "Regular" ) : font.style;
	stock::list < char > full;
	stock::list < char > script;
	int32_t ids [ 4 ] = { 1, 2, 4, 6 };

	full.add ( family.get ( ), family.size ( ) );
	full.push ( ' ' );
	full.add ( style.get ( ), style.size ( ) );

	for ( int32_t i = 0; i < family.size ( ); i++ )
		if ( family [ i ] != ' ' )
			script.push ( family [ i ] );

	script.push ( '-' );
	script.add ( style.get ( ), style.size ( ) );
	values.push ( family );
	values.push ( style );
	values.push ( stock::text ( full.data ( ), full.count ( ) ) );
	values.push ( stock::text ( script.data ( ), script.count ( ) ) );

	stock::list < uint8_t > storage;

	builder_u16 ( out, 0 );
	builder_u16 ( out, 4 );
	builder_u16 ( out, 6 + 4 * 12 );

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t began = storage.count ( );
		const stock::text& value = values [ i ];
		int32_t at = 0;

		while ( at < value.size ( ) ) {

			uint32_t code = 0;
			int32_t used = stock::utf8_read ( value.get ( ) + at, value.size ( ) - at, code );

			at += used > 0 ? used : 1;

			if ( code >= 0x10000 ) {

				builder_u16 ( storage, 0xD800 + ( ( code - 0x10000 ) >> 10 ) );
				builder_u16 ( storage, 0xDC00 + ( ( code - 0x10000 ) & 0x3FF ) );

			} else {

				builder_u16 ( storage, code );

			}

		}

		builder_u16 ( out, 3 );
		builder_u16 ( out, 1 );
		builder_u16 ( out, 0x409 );
		builder_u16 ( out, static_cast < uint32_t > ( ids [ i ] ) );
		builder_u16 ( out, static_cast < uint32_t > ( storage.count ( ) - began ) );
		builder_u16 ( out, static_cast < uint32_t > ( began ) );

	}

	out.add ( storage.data ( ), storage.count ( ) );

}

void fonts::builder_cmap ( const font_builder& font, stock::list < uint8_t >& out ) {

	stock::list < builder_code > codes = font.codes;

	for ( int32_t i = 1; i < codes.count ( ); i++ )
		for ( int32_t j = i; j > 0 && codes [ j ].code < codes [ j - 1 ].code; j-- )
			stock::swap ( codes [ j ], codes [ j - 1 ] );

	stock::list < builder_code > starts;
	stock::list < uint32_t > lasts;

	for ( int32_t i = 0; i < codes.count ( ); i++ ) {

		bool joins = !starts.empty ( ) && codes [ i ].code == lasts.back ( ) + 1 && codes [ i ].glyph == starts.back ( ).glyph + ( codes [ i ].code - starts.back ( ).code );

		if ( i > 0 && codes [ i ].code == codes [ i - 1 ].code )
			continue;

		if ( joins ) {

			lasts.back ( ) = codes [ i ].code;

		} else {

			starts.push ( codes [ i ] );
			lasts.push ( codes [ i ].code );

		}

	}

	stock::list < int32_t > narrow;

	for ( int32_t i = 0; i < starts.count ( ); i++ )
		if ( lasts [ i ] < 0xFFFF )
			narrow.push ( i );

	int32_t segments = narrow.count ( ) + 1;

	builder_u16 ( out, 0 );
	builder_u16 ( out, 2 );
	builder_u16 ( out, 3 );
	builder_u16 ( out, 1 );
	builder_u32 ( out, 20 );
	builder_u16 ( out, 3 );
	builder_u16 ( out, 10 );
	builder_u32 ( out, static_cast < uint32_t > ( 20 + 16 + segments * 8 ) );
	builder_u16 ( out, 4 );
	builder_u16 ( out, static_cast < uint32_t > ( 16 + segments * 8 ) );
	builder_u16 ( out, 0 );
	builder_u16 ( out, static_cast < uint32_t > ( segments * 2 ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_power ( segments ) * 2 ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_log ( segments ) ) );
	builder_u16 ( out, static_cast < uint32_t > ( segments * 2 - builder_power ( segments ) * 2 ) );

	for ( int32_t i : narrow )
		builder_u16 ( out, lasts [ i ] );

	builder_u16 ( out, 0xFFFF );
	builder_u16 ( out, 0 );

	for ( int32_t i : narrow )
		builder_u16 ( out, starts [ i ].code );

	builder_u16 ( out, 0xFFFF );

	for ( int32_t i : narrow )
		builder_u16 ( out, ( starts [ i ].glyph - starts [ i ].code ) & 0xFFFF );

	builder_u16 ( out, 1 );

	for ( int32_t i = 0; i < segments; i++ )
		builder_u16 ( out, 0 );

	builder_u16 ( out, 12 );
	builder_u16 ( out, 0 );
	builder_u32 ( out, static_cast < uint32_t > ( 16 + starts.count ( ) * 12 ) );
	builder_u32 ( out, 0 );
	builder_u32 ( out, static_cast < uint32_t > ( starts.count ( ) ) );

	for ( int32_t i = 0; i < starts.count ( ); i++ ) {

		builder_u32 ( out, starts [ i ].code );
		builder_u32 ( out, lasts [ i ] );
		builder_u32 ( out, starts [ i ].glyph );

	}

}

void fonts::builder_hmtx ( const font_builder& font, stock::list < uint8_t >& out ) {

	for ( int32_t i = 0; i < font.glyphs.count ( ); i++ ) {

		builder_box box = builder_bounds ( font, static_cast < uint32_t > ( i ), 0 );

		builder_u16 ( out, static_cast < uint32_t > ( font.glyphs [ i ].advance ) );
		builder_u16 ( out, static_cast < uint32_t > ( box.x_least ) );

	}

}

void fonts::builder_post ( stock::list < uint8_t >& out ) {

	builder_u32 ( out, 0x00030000u );
	builder_u32 ( out, 0 );
	builder_u16 ( out, static_cast < uint32_t > ( -100 ) );
	builder_u16 ( out, 50 );

	for ( int32_t i = 0; i < 5; i++ )
		builder_u32 ( out, 0 );

}

void fonts::builder_kern_table ( const font_builder& font, stock::list < uint8_t >& out ) {

	stock::list < builder_pair > pairs = font.kerning;
	int32_t count = pairs.count ( );

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t j = i; j > 0 && ( ( pairs [ j ].left << 16 ) | pairs [ j ].right ) < ( ( pairs [ j - 1 ].left << 16 ) | pairs [ j - 1 ].right ); j-- )
			stock::swap ( pairs [ j ], pairs [ j - 1 ] );

	builder_u16 ( out, 0 );
	builder_u16 ( out, 1 );
	builder_u16 ( out, 0 );
	builder_u16 ( out, static_cast < uint32_t > ( 14 + count * 6 ) );
	builder_u16 ( out, 0x0001 );
	builder_u16 ( out, static_cast < uint32_t > ( count ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_power ( count ) * 6 ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_log ( count ) ) );
	builder_u16 ( out, static_cast < uint32_t > ( ( count - builder_power ( count ) ) * 6 ) );

	for ( const builder_pair& each : pairs ) {

		builder_u16 ( out, each.left );
		builder_u16 ( out, each.right );
		builder_u16 ( out, static_cast < uint32_t > ( each.value ) );

	}

}

void fonts::builder_glyf ( const font_builder& font, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca ) {

	stock::list < uint32_t > offsets;

	for ( int32_t g = 0; g < font.glyphs.count ( ); g++ ) {

		const builder_glyph& each = font.glyphs [ g ];
		builder_box box = builder_bounds ( font, static_cast < uint32_t > ( g ), 0 );

		offsets.push ( static_cast < uint32_t > ( glyf.count ( ) ) );

		if ( each.parts.empty ( ) && each.points.empty ( ) )
			continue;

		builder_u16 ( glyf, each.parts.empty ( ) ? static_cast < uint32_t > ( each.ends.count ( ) ) : 0xFFFFu );
		builder_u16 ( glyf, static_cast < uint32_t > ( box.x_least ) );
		builder_u16 ( glyf, static_cast < uint32_t > ( box.y_least ) );
		builder_u16 ( glyf, static_cast < uint32_t > ( box.x_most ) );
		builder_u16 ( glyf, static_cast < uint32_t > ( box.y_most ) );

		if ( each.parts.empty ( ) ) {

			for ( int32_t end : each.ends )
				builder_u16 ( glyf, static_cast < uint32_t > ( end ) );

			builder_u16 ( glyf, 0 );

			for ( const builder_point& point : each.points )
				builder_u8 ( glyf, point.on ? GLYF_ON_CURVE : 0 );

			int32_t last = 0;

			for ( const builder_point& point : each.points ) {

				builder_u16 ( glyf, static_cast < uint32_t > ( point.x - last ) );
				last = point.x;

			}

			last = 0;

			for ( const builder_point& point : each.points ) {

				builder_u16 ( glyf, static_cast < uint32_t > ( point.y - last ) );
				last = point.y;

			}

		} else {

			for ( int32_t i = 0; i < each.parts.count ( ); i++ ) {

				const builder_part& part = each.parts [ i ];
				uint32_t flags = GLYF_ARGS_WORDS | GLYF_ARGS_XY;

				flags |= i + 1 < each.parts.count ( ) ? GLYF_MORE_PARTS : 0;
				flags |= part.scale != 1.0f ? GLYF_HAS_SCALE : 0;
				builder_u16 ( glyf, flags );
				builder_u16 ( glyf, part.glyph );
				builder_u16 ( glyf, static_cast < uint32_t > ( part.dx ) );
				builder_u16 ( glyf, static_cast < uint32_t > ( part.dy ) );

				if ( part.scale != 1.0f )
					builder_u16 ( glyf, static_cast < uint32_t > ( stock::round_to_int32 ( part.scale * 16384.0f ) ) );

			}

		}

		builder_pad ( glyf, 4 );

	}

	offsets.push ( static_cast < uint32_t > ( glyf.count ( ) ) );

	for ( uint32_t offset : offsets ) {

		if ( font.long_offsets )
			builder_u32 ( loca, offset );
		else
			builder_u16 ( loca, offset / 2 );

	}

}

void fonts::builder_cff_number ( stock::list < uint8_t >& out, float value ) {

	int32_t whole = stock::to_int32 ( value );

	if ( static_cast < float > ( whole ) != value || whole < -32768 || whole > 32767 ) {

		builder_u8 ( out, 255 );
		builder_u32 ( out, static_cast < uint32_t > ( stock::round_to_int32 ( value * 65536.0f ) ) );

	} else if ( whole >= -107 && whole <= 107 ) {

		builder_u8 ( out, static_cast < uint32_t > ( whole + 139 ) );

	} else if ( whole >= 108 && whole <= 1131 ) {

		builder_u8 ( out, static_cast < uint32_t > ( 247 + ( ( whole - 108 ) >> 8 ) ) );
		builder_u8 ( out, static_cast < uint32_t > ( ( whole - 108 ) & 255 ) );

	} else if ( whole >= -1131 && whole <= -108 ) {

		builder_u8 ( out, static_cast < uint32_t > ( 251 + ( ( -whole - 108 ) >> 8 ) ) );
		builder_u8 ( out, static_cast < uint32_t > ( ( -whole - 108 ) & 255 ) );

	} else {

		builder_u8 ( out, 28 );
		builder_u16 ( out, static_cast < uint32_t > ( whole ) );

	}

}

void fonts::builder_cff_index ( stock::list < uint8_t >& out, const stock::list < stock::list < uint8_t > >& items ) {

	builder_u16 ( out, static_cast < uint32_t > ( items.count ( ) ) );

	if ( items.empty ( ) )
		return;

	uint32_t offset = 1;

	builder_u8 ( out, 4 );
	builder_u32 ( out, offset );

	for ( const stock::list < uint8_t >& each : items ) {

		offset += static_cast < uint32_t > ( each.count ( ) );
		builder_u32 ( out, offset );

	}

	for ( const stock::list < uint8_t >& each : items )
		out.add ( each.data ( ), each.count ( ) );

}

void fonts::builder_cff_char_string ( const outline& shape, int32_t advance, stock::list < uint8_t >& code, stock::list < stock::list < uint8_t > >& subrs ) {

	float x = 0.0f;
	float y = 0.0f;
	int32_t at = 0;
	bool first = true;
	stock::list < uint8_t >* body = nullptr;

	auto finish = [ & ] ( ) {

		if ( !body )
			return;

		builder_u8 ( *body, 11 );
		builder_cff_number ( code, static_cast < float > ( subrs.count ( ) - 1 - 107 ) );
		builder_u8 ( code, 10 );
		body = nullptr;

	};

	for ( outline_step step : shape.steps ) {

		const point* given = shape.points.data ( ) + at;
		int32_t count = outline_step_points ( step );

		at += count;

		if ( step == outline_step::MOVE ) {

			finish ( );

			if ( first )
				builder_cff_number ( code, static_cast < float > ( advance ) );

			first = false;
			builder_cff_number ( code, given [ 0 ].x - x );
			builder_cff_number ( code, given [ 0 ].y - y );
			builder_u8 ( code, 21 );
			x = given [ 0 ].x;
			y = given [ 0 ].y;
			body = &subrs.emplace ( );

			continue;

		}

		if ( !body )
			continue;

		if ( step == outline_step::LINE ) {

			builder_cff_number ( *body, given [ 0 ].x - x );
			builder_cff_number ( *body, given [ 0 ].y - y );
			builder_u8 ( *body, 5 );

		} else {

			point c1 = given [ 0 ];
			point c2 = given [ 1 ];

			if ( step == outline_step::QUAD ) {

				c1 = point { x + ( given [ 0 ].x - x ) * 2.0f / 3.0f, y + ( given [ 0 ].y - y ) * 2.0f / 3.0f };
				c2 = point { given [ 1 ].x + ( given [ 0 ].x - given [ 1 ].x ) * 2.0f / 3.0f, given [ 1 ].y + ( given [ 0 ].y - given [ 1 ].y ) * 2.0f / 3.0f };

			}

			point end = given [ count - 1 ];

			builder_cff_number ( *body, c1.x - x );
			builder_cff_number ( *body, c1.y - y );
			builder_cff_number ( *body, c2.x - c1.x );
			builder_cff_number ( *body, c2.y - c1.y );
			builder_cff_number ( *body, end.x - c2.x );
			builder_cff_number ( *body, end.y - c2.y );
			builder_u8 ( *body, 8 );

		}

		x = given [ count - 1 ].x;
		y = given [ count - 1 ].y;

	}

	finish ( );

	if ( first )
		builder_cff_number ( code, static_cast < float > ( advance ) );

	builder_cff_number ( code, -107.0f );
	builder_u8 ( code, 29 );

}

bool fonts::builder_cff_table ( const font_builder& font, stock::list < uint8_t >& out ) {

	stock::list < stock::list < uint8_t > > names;
	stock::list < stock::list < uint8_t > > tops;
	stock::list < stock::list < uint8_t > > globals;
	stock::list < stock::list < uint8_t > > strings;
	stock::list < stock::list < uint8_t > > codes;
	stock::list < stock::list < uint8_t > > subrs;
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;

	names.emplace ( ).add ( reinterpret_cast < const uint8_t* > ( "LatheTest" ), 9 );
	builder_u8 ( globals.emplace ( ), 14 );

	for ( int32_t g = 0; g < font.glyphs.count ( ); g++ ) {

		outline shape;

		if ( !builder_outline ( font, static_cast < uint32_t > ( g ), 0, 1.0f, 0.0f, 0.0f, shape ) )
			return false;

		builder_cff_char_string ( shape, font.glyphs [ g ].advance, codes.emplace ( ), subrs );

	}

	if ( subrs.count ( ) >= 1240 )
		return false;

	stock::list < uint8_t >& top = tops.emplace ( );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		stock::list < uint8_t > index;
		stock::list < uint8_t > global_index;
		stock::list < uint8_t > string_index;
		stock::list < uint8_t > code_index;

		builder_cff_index ( index, names );
		builder_cff_index ( string_index, strings );
		builder_cff_index ( global_index, globals );
		builder_cff_index ( code_index, codes );

		int32_t top_size = 17;
		int32_t top_index_size = 2 + 1 + 8 + top_size;
		int32_t char_strings_at = 4 + index.count ( ) + top_index_size + string_index.count ( ) + global_index.count ( );
		int32_t private_at = char_strings_at + code_index.count ( );

		top.clear ( );
		builder_u8 ( top, 29 );
		builder_u32 ( top, static_cast < uint32_t > ( char_strings_at ) );
		builder_u8 ( top, CFF_CHAR_STRINGS );
		builder_u8 ( top, 29 );
		builder_u32 ( top, 6 );
		builder_u8 ( top, 29 );
		builder_u32 ( top, static_cast < uint32_t > ( private_at ) );
		builder_u8 ( top, CFF_PRIVATE );

		if ( pass == 0 )
			continue;

		out.clear ( );
		builder_u8 ( out, 1 );
		builder_u8 ( out, 0 );
		builder_u8 ( out, 4 );
		builder_u8 ( out, 4 );
		out.add ( index.data ( ), index.count ( ) );
		builder_cff_index ( out, tops );
		out.add ( string_index.data ( ), string_index.count ( ) );
		out.add ( global_index.data ( ), global_index.count ( ) );
		out.add ( code_index.data ( ), code_index.count ( ) );
		builder_u8 ( out, 29 );
		builder_u32 ( out, 6 );
		builder_u8 ( out, CFF_SUBRS );
		builder_cff_index ( out, subrs );

	}

	return true;

}

uint32_t fonts::builder_sum ( const stock::list < uint8_t >& bytes, int32_t from, int32_t amount ) {

	uint32_t sum = 0;

	for ( int32_t i = 0; i < amount; i += 4 ) {

		uint32_t word = 0;

		for ( int32_t j = 0; j < 4; j++ )
			word = ( word << 8 ) | ( i + j < amount ? bytes [ from + i + j ] : 0u );

		sum += word;

	}

	return sum;

}

bool fonts::builder_write ( const font_builder& font, stock::list < uint8_t >& out ) {

	stock::list < builder_table > tables;
	builder_box all;

	out.clear ( );

	if ( font.glyphs.empty ( ) || font.glyphs.count ( ) > 65535 )
		return false;

	for ( int32_t g = 0; g < font.glyphs.count ( ); g++ ) {

		builder_box box = builder_bounds ( font, static_cast < uint32_t > ( g ), 0 );

		if ( !box.any )
			continue;

		all.x_least = all.any ? stock::min ( all.x_least, box.x_least ) : box.x_least;
		all.y_least = all.any ? stock::min ( all.y_least, box.y_least ) : box.y_least;
		all.x_most = all.any ? stock::max ( all.x_most, box.x_most ) : box.x_most;
		all.y_most = all.any ? stock::max ( all.y_most, box.y_most ) : box.y_most;
		all.any = true;

	}

	auto table = [ & ] ( const char* name ) -> stock::list < uint8_t >& {

		builder_table& made = tables.emplace ( );

		made.name = tag ( name );

		return made.bytes;

	};

	builder_head ( font, all, table ( "head" ) );
	builder_hhea ( font, all, table ( "hhea" ) );
	builder_maxp ( font, table ( "maxp" ) );
	builder_os2 ( font, table ( "OS/2" ) );
	builder_name ( font, table ( "name" ) );
	builder_cmap ( font, table ( "cmap" ) );
	builder_hmtx ( font, table ( "hmtx" ) );
	builder_post ( table ( "post" ) );

	if ( !font.kerning.empty ( ) )
		builder_kern_table ( font, table ( "kern" ) );

	if ( font.cff ) {

		if ( !builder_cff_table ( font, table ( "CFF" ) ) )
			return false;

	} else {

		stock::list < uint8_t > glyf;
		stock::list < uint8_t > loca;

		builder_glyf ( font, glyf, loca );

		if ( !font.long_offsets && glyf.count ( ) > 0x1FFFE )
			return false;

		table ( "glyf" ) = stock::move ( glyf );
		table ( "loca" ) = stock::move ( loca );

	}

	for ( const builder_table& each : font.extra ) {

		builder_table& made = tables.emplace ( );

		made.name = each.name;
		made.bytes = each.bytes;

	}

	builder_file ( tables, font.cff, out );

	return true;

}

void fonts::builder_file ( stock::list < builder_table >& tables, bool cff, stock::list < uint8_t >& out ) {

	out.clear ( );

	for ( int32_t i = 1; i < tables.count ( ); i++ )
		for ( int32_t j = i; j > 0 && tables [ j ].name < tables [ j - 1 ].name; j-- )
			stock::swap ( tables [ j ], tables [ j - 1 ] );

	int32_t count = tables.count ( );
	int32_t offset = 12 + count * 16;
	int32_t head_at = -1;

	builder_u32 ( out, cff ? tag ( "OTTO" ) : 0x00010000u );
	builder_u16 ( out, static_cast < uint32_t > ( count ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_power ( count ) * 16 ) );
	builder_u16 ( out, static_cast < uint32_t > ( builder_log ( count ) ) );
	builder_u16 ( out, static_cast < uint32_t > ( count * 16 - builder_power ( count ) * 16 ) );

	for ( const builder_table& each : tables ) {

		builder_u32 ( out, each.name );
		builder_u32 ( out, builder_sum ( each.bytes, 0, each.bytes.count ( ) ) );
		builder_u32 ( out, static_cast < uint32_t > ( offset ) );
		builder_u32 ( out, static_cast < uint32_t > ( each.bytes.count ( ) ) );
		offset += ( each.bytes.count ( ) + 3 ) & ~3;

	}

	for ( const builder_table& each : tables ) {

		if ( each.name == tag ( "head" ) )
			head_at = out.count ( );

		out.add ( each.bytes.data ( ), each.bytes.count ( ) );
		builder_pad ( out, 4 );

	}

	if ( head_at >= 0 )
		builder_set_u32 ( out, head_at + 8, 0xB1B0AFBAu - builder_sum ( out, 0, out.count ( ) ) );

}

bool fonts::builder_collection ( const stock::list < stock::list < uint8_t > >& fonts, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( fonts.empty ( ) )
		return false;

	builder_u32 ( out, tag ( "ttcf" ) );
	builder_u32 ( out, 0x00010000u );
	builder_u32 ( out, static_cast < uint32_t > ( fonts.count ( ) ) );

	int32_t offset = 12 + fonts.count ( ) * 4;

	for ( const stock::list < uint8_t >& each : fonts ) {

		builder_u32 ( out, static_cast < uint32_t > ( offset ) );
		offset += ( each.count ( ) + 3 ) & ~3;

	}

	for ( const stock::list < uint8_t >& each : fonts ) {

		view given { each.data ( ), each.count ( ) };
		int32_t base = out.count ( );
		int32_t count = given.u16 ( 4 );

		if ( !given.holds ( 12, count * 16 ) )
			return false;

		out.add ( each.data ( ), each.count ( ) );
		builder_pad ( out, 4 );

		for ( int32_t i = 0; i < count; i++ )
			builder_set_u32 ( out, base + 12 + i * 16 + 8, given.u32 ( 12 + i * 16 + 8 ) + static_cast < uint32_t > ( base ) );

	}

	return true;

}