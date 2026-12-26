#include "fonts/writing/styling/styling.h"
#include "fonts/writing/curves/curves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

int64_t fonts::styling_directory ( const view& file, int32_t index ) {

	return file.u32 ( 0 ) == tag ( "ttcf" ) ? file.u32 ( 12 + static_cast < int64_t > ( index ) * 4 ) : 0;

}

fonts::view fonts::styling_table ( const styling& made, const char* name ) {

	return face_table ( made.file, made.directory, tag ( name ) );

}

void fonts::styling_axes ( styling& made ) {

	view table = styling_table ( made, "fvar" );
	int64_t first = table.u16 ( 4 );
	int64_t count = table.u16 ( 8 );
	int64_t size = table.u16 ( 10 );

	made.axes.clear ( );

	if ( count > STYLING_AXES_MOST || size < 20 || !table.holds ( first, count * size ) )
		return;

	for ( int64_t i = 0; i < count; i++ ) {

		int64_t at = first + i * size;
		styling_axis one;

		one.name = table.u32 ( at );
		one.normal = table.i32 ( at + 8 ) / 65536.0;
		one.least = stock::min ( table.i32 ( at + 4 ) / 65536.0, one.normal );
		one.most = stock::max ( table.i32 ( at + 12 ) / 65536.0, one.normal );
		one.value = one.normal;
		made.axes.push ( one );

	}

}

stock::text fonts::styling_plain ( const stock::text& name ) {

	stock::writer out;

	for ( int32_t i = 0; i < name.size ( ); i++ )
		if ( name [ i ] != ' ' && name [ i ] != '-' && name [ i ] != '_' )
			out.letter ( name [ i ] );

	return out.take ( );

}

bool fonts::styling_same ( const stock::text& a, const stock::text& b ) {

	return !a.empty ( ) && stock::equal_folded ( styling_plain ( a ).get ( ), styling_plain ( b ).get ( ) );

}

bool fonts::styling_named ( styling& made, const stock::text& name ) {

	view table = styling_table ( made, "fvar" );
	int64_t axes = table.u16 ( 8 );
	int64_t count = table.u16 ( 12 );
	int64_t size = table.u16 ( 14 );
	int64_t first = table.u16 ( 4 ) + axes * table.u16 ( 10 );

	for ( int64_t i = 0; i < count && axes == made.axes.count ( ) && axes > 0 && size >= 4 + axes * 4; i++ ) {

		int64_t at = first + i * size;

		if ( !table.holds ( at, size ) || !styling_same ( face_name ( made.from, table.u16 ( at ) ), name ) )
			continue;

		for ( int32_t a = 0; a < made.axes.count ( ); a++ )
			made.axes [ a ].value = stock::clamp ( table.i32 ( at + 4 + a * 4 ) / 65536.0, made.axes [ a ].least, made.axes [ a ].most );

		return true;

	}

	return false;

}

bool fonts::styling_set ( styling& made, const stock::text& word ) {

	int32_t split = word.find ( "=" );
	double value = 0.0;

	if ( split < 1 || split > 4 )
		return false;

	stock::scanned read = stock::scan_real ( word.get ( ) + split + 1, word.size ( ) - split - 1, value );

	if ( !read.fine || read.used != word.size ( ) - split - 1 || !( value > -1.0e6 && value < 1.0e6 ) )
		return false;

	stock::text name = word.part ( 0, split );

	for ( styling_axis& one : made.axes ) {

		if ( one.name != tag ( name.get ( ) ) )
			continue;

		one.value = stock::clamp ( value, one.least, one.most );

		return true;

	}

	return false;

}

void fonts::styling_names ( const view& file, stock::list < stock::text >& out ) {

	int32_t faces = stock::min ( face_count ( file ), STYLING_FACES_MOST );

	for ( int32_t index = 0; index < faces && out.count ( ) < STYLING_NAMES_MOST; index++ ) {

		styling made;

		made.file = file;
		made.directory = styling_directory ( file, index );

		if ( !face_open ( file, index, made.from ) )
			continue;

		styling_axes ( made );

		view table = styling_table ( made, "fvar" );
		int64_t axes = table.u16 ( 8 );
		int64_t size = table.u16 ( 14 );

		if ( faces > 1 )
			out.push ( stock::writer ( ).add ( face_family ( made.from ) ).letter ( ' ' ).add ( face_style ( made.from ) ).take ( ) );

		for ( int64_t i = 0; i < table.u16 ( 12 ) && !made.axes.empty ( ) && out.count ( ) < STYLING_NAMES_MOST; i++ ) {

			stock::text name = face_name ( made.from, table.u16 ( table.u16 ( 4 ) + axes * table.u16 ( 10 ) + i * size ) );

			if ( !name.empty ( ) && out.find ( name ) < 0 )
				out.push ( name );

		}

		for ( const styling_axis& one : made.axes ) {

			stock::writer told;

			for ( int32_t k = 0; k < 4; k++ )
				if ( ( one.name >> ( 24 - k * 8 ) & 0xFF ) > ' ' && ( one.name >> ( 24 - k * 8 ) & 0xFF ) < 127 )
					told.letter ( static_cast < char > ( one.name >> ( 24 - k * 8 ) & 0xFF ) );

			told.letter ( '=' ).number ( stock::round_to_int32 ( one.least ) ).add ( " to " ).number ( stock::round_to_int32 ( one.most ) );

			if ( out.count ( ) < STYLING_NAMES_MOST )
				out.push ( told.take ( ) );

		}

	}

}

bool fonts::styling_find ( const view& file, const stock::text& style, styling& made, stock::text& why ) {

	stock::list < stock::text > sets;
	stock::list < stock::text > names;
	stock::writer name;
	stock::text unknown;
	int32_t faces = stock::min ( face_count ( file ), STYLING_FACES_MOST );

	for ( int32_t at = 0; at < style.size ( ); ) {

		int32_t end = at;

		while ( end < style.size ( ) && style [ end ] != ' ' && style [ end ] != ',' )
			end++;

		stock::text word = style.part ( at, end - at );

		at = end + 1;

		if ( word.empty ( ) )
			continue;

		if ( word.find ( "=" ) >= 0 )
			sets.push ( word );
		else
			name.add ( name.size ( ) > 0 ? " " : "" ).add ( word );

	}

	stock::text wanted = name.take ( );
	bool found = false;

	for ( int32_t index = 0; index < faces && !found; index++ ) {

		made = styling ( );
		made.file = file;
		made.index = index;
		made.directory = styling_directory ( file, index );

		if ( !face_open ( file, index, made.from ) )
			continue;

		stock::text whole = stock::writer ( ).add ( face_family ( made.from ) ).add ( face_style ( made.from ) ).take ( );

		styling_axes ( made );
		found = wanted.empty ( ) || styling_named ( made, wanted ) || styling_same ( face_name ( made.from, FACE_NAME_FULL ), wanted ) || styling_same ( whole, wanted ) || styling_same ( face_style ( made.from ), wanted );

	}

	for ( int32_t i = 0; found && i < sets.count ( ); i++ ) {

		if ( styling_set ( made, sets [ i ] ) )
			continue;

		unknown = sets [ i ];
		found = false;

	}

	if ( found )
		return true;

	stock::writer told;

	told.add ( "the font has no style " ).add ( unknown.empty ( ) ? wanted : unknown );
	styling_names ( file, names );

	for ( int32_t i = 0; i < names.count ( ); i++ )
		told.add ( i > 0 ? ", " : "; it has " ).add ( names [ i ] );

	why = told.take ( );

	return false;

}

void fonts::styling_settle ( styling& made ) {

	view table = styling_table ( made, "avar" );
	bool bends = table.u16 ( 0 ) == 1 && table.u16 ( 6 ) == made.axes.count ( );
	int64_t at = 8;

	for ( styling_axis& one : made.axes ) {

		double span = one.value < one.normal ? one.normal - one.least : one.most - one.normal;
		int32_t count = bends ? table.u16 ( at ) : 0;

		one.at = span > 0.0 ? ( one.value - one.normal ) / span : 0.0;

		for ( int32_t i = 1; i < count; i++ ) {

			double from = table.f2dot14 ( at + 2 + ( i - 1 ) * 4 );
			double to = table.f2dot14 ( at + 2 + i * 4 );
			double low = table.f2dot14 ( at + 4 + ( i - 1 ) * 4 );
			double high = table.f2dot14 ( at + 4 + i * 4 );

			if ( one.at < from || one.at > to || to <= from )
				continue;

			one.at = low + ( high - low ) * ( one.at - from ) / ( to - from );

			break;

		}

		one.at = stock::clamp ( stock::floor ( one.at * 16384.0 + 0.5 ) / 16384.0, -1.0, 1.0 );
		at += 2 + static_cast < int64_t > ( count ) * 4;

	}

}

bool fonts::styling_moved ( const styling& made ) {

	for ( const styling_axis& one : made.axes )
		if ( one.at != 0.0 )
			return true;

	return false;

}

double fonts::styling_share ( const styling& made, const view& peak, const view& low, const view& high ) {

	double share = 1.0;

	for ( int32_t i = 0; i < made.axes.count ( ); i++ ) {

		double at = made.axes [ i ].at;
		double top = peak.f2dot14 ( i * 2 );
		double from = low.empty ( ) ? stock::min ( top, 0.0 ) : static_cast < double > ( low.f2dot14 ( i * 2 ) );
		double to = high.empty ( ) ? stock::max ( top, 0.0 ) : static_cast < double > ( high.f2dot14 ( i * 2 ) );

		if ( top == 0.0 || at == top || from > top || top > to || ( from < 0.0 && to > 0.0 ) )
			continue;

		if ( at <= from || at >= to )
			return 0.0;

		share *= at < top ? ( at - from ) / ( top - from ) : ( to - at ) / ( to - top );

	}

	return share;

}

bool fonts::styling_points ( const view& from, int64_t& at, int32_t count, stock::list < int32_t >& out, bool& all ) {

	int32_t told = from.u8 ( at++ );
	int32_t last = 0;

	out.clear ( );

	if ( told & 0x80 )
		told = ( told & 0x7F ) << 8 | from.u8 ( at++ );

	all = told == 0;

	while ( out.count ( ) < told ) {

		int32_t head = from.u8 ( at );
		bool wide = ( head & 0x80 ) != 0;
		int32_t run = ( head & 0x7F ) + 1;

		if ( !from.holds ( at++, 1 ) )
			return false;

		for ( int32_t i = 0; i < run && out.count ( ) < told; i++ ) {

			last += wide ? from.u16 ( at ) : from.u8 ( at );
			at += wide ? 2 : 1;

			if ( last >= count )
				return false;

			out.push ( last );

		}

	}

	return true;

}

bool fonts::styling_steps ( const view& from, int64_t& at, int32_t count, stock::list < int32_t >& out ) {

	out.clear ( );

	while ( out.count ( ) < count ) {

		int32_t head = from.u8 ( at );
		int32_t run = ( head & 0x3F ) + 1;

		if ( !from.holds ( at++, 1 ) )
			return false;

		for ( int32_t i = 0; i < run && out.count ( ) < count; i++ ) {

			out.push ( head & 0x80 ? 0 : head & 0x40 ? from.i16 ( at ) : from.i8 ( at ) );
			at += head & 0x80 ? 0 : head & 0x40 ? 2 : 1;

		}

	}

	return true;

}

double fonts::styling_between ( double at, double from_a, double from_b, double step_a, double step_b ) {

	if ( from_a == from_b )
		return step_a == step_b ? step_a : 0.0;

	if ( from_a > from_b ) {

		stock::swap ( from_a, from_b );
		stock::swap ( step_a, step_b );

	}

	if ( at <= from_a )
		return step_a;

	if ( at >= from_b )
		return step_b;

	return step_a + ( step_b - step_a ) * ( at - from_a ) / ( from_b - from_a );

}

void fonts::styling_fill ( const stock::list < styling_point >& points, const stock::list < int32_t >& ends, const stock::list < uint8_t >& told, stock::list < styling_point >& moves ) {

	int32_t begin = 0;

	for ( int32_t end : ends ) {

		int32_t first = begin;

		while ( first <= end && !told [ first ] )
			first++;

		int32_t before = first;

		for ( int32_t i = first + 1; first <= end && i <= end + 1 + first - begin; i++ ) {

			int32_t here = i <= end ? i : i - end - 1 + begin;

			if ( !told [ here ] )
				continue;

			for ( int32_t k = before == end ? begin : before + 1; k != here; k = k == end ? begin : k + 1 ) {

				moves [ k ].x = styling_between ( points [ k ].x, points [ before ].x, points [ here ].x, moves [ before ].x, moves [ here ].x );
				moves [ k ].y = styling_between ( points [ k ].y, points [ before ].y, points [ here ].y, moves [ before ].y, moves [ here ].y );

			}

			before = here;

		}

		begin = end + 1;

	}

}

bool fonts::styling_moves ( styling& made, uint32_t glyph, const stock::list < styling_point >& points, const stock::list < int32_t >& ends, stock::list < styling_point >& moves ) {

	view table = styling_table ( made, "gvar" );
	int32_t axes = made.axes.count ( );
	int32_t count = points.count ( );
	bool wide = ( table.u16 ( 14 ) & 1 ) != 0;
	int64_t slot = 20 + static_cast < int64_t > ( glyph ) * ( wide ? 4 : 2 );
	int64_t from = wide ? table.u32 ( slot ) : table.u16 ( slot ) * 2;
	int64_t to = wide ? table.u32 ( slot + 4 ) : table.u16 ( slot + 2 ) * 2;
	stock::list < int32_t > shared;
	bool shared_all = true;

	moves.fill ( count, styling_point ( ) );

	if ( table.u16 ( 4 ) != axes || glyph >= table.u16 ( 12 ) || to <= from )
		return true;

	view data = table.part ( table.u32 ( 16 ) + from, to - from );
	int32_t tuples = data.u16 ( 0 );
	int64_t at = data.u16 ( 2 );
	int64_t head = 4;

	if ( data.empty ( ) || ( ( tuples & STYLING_SHARED_POINTS ) && !styling_points ( data, at, count, shared, shared_all ) ) )
		return false;

	for ( int32_t t = 0; t < ( tuples & STYLING_TUPLE_COUNT ); t++ ) {

		int32_t size = data.u16 ( head );
		int32_t flags = data.u16 ( head + 2 );
		view peak = table.part ( table.u32 ( 8 ) + static_cast < int64_t > ( flags & STYLING_TUPLE_COUNT ) * axes * 2, axes * 2 );
		view low;
		view high;

		head += 4;

		if ( flags & STYLING_OWN_PEAK ) {

			peak = data.part ( head, axes * 2 );
			head += axes * 2;

		}

		if ( flags & STYLING_BETWEEN ) {

			low = data.part ( head, axes * 2 );
			high = data.part ( head + axes * 2, axes * 2 );
			head += axes * 4;

		}

		int64_t read = at;
		double share = styling_share ( made, peak, low, high );

		at += size;

		if ( peak.empty ( ) || !data.holds ( read, size ) || ( made.steps += count + 1 ) > STYLING_STEPS_MOST )
			return false;

		if ( share == 0.0 )
			continue;

		stock::list < int32_t > own;
		stock::list < int32_t > across;
		stock::list < int32_t > up;
		stock::list < styling_point > steps;
		stock::list < uint8_t > told;
		bool all = shared_all;

		if ( ( flags & STYLING_OWN_POINTS ) && !styling_points ( data, read, count, own, all ) )
			return false;

		const stock::list < int32_t >& which = flags & STYLING_OWN_POINTS ? own : shared;
		int32_t moved = all ? count : which.count ( );

		if ( !styling_steps ( data, read, moved, across ) || !styling_steps ( data, read, moved, up ) )
			return false;

		steps.fill ( count, styling_point ( ) );
		told.fill ( count, 0 );

		for ( int32_t i = 0; i < moved; i++ ) {

			int32_t point = all ? i : which [ i ];

			steps [ point ] = { static_cast < double > ( across [ i ] ), static_cast < double > ( up [ i ] ) };
			told [ point ] = 1;

		}

		if ( !all )
			styling_fill ( points, ends, told, steps );

		for ( int32_t i = 0; i < count; i++ ) {

			moves [ i ].x += steps [ i ].x * share;
			moves [ i ].y += steps [ i ].y * share;

		}

	}

	return true;

}

void fonts::styling_corner ( stock::list < uint8_t >& flags, stock::list < uint8_t >& out, int32_t step, uint32_t brief, uint32_t same ) {

	uint8_t& flag = flags.back ( );

	if ( step == 0 ) {

		flag = static_cast < uint8_t > ( flag | same );

	} else if ( step > -256 && step < 256 ) {

		flag = static_cast < uint8_t > ( flag | brief | ( step > 0 ? same : 0u ) );
		builder_u8 ( out, static_cast < uint32_t > ( stock::abs ( step ) ) );

	} else {

		builder_u16 ( out, static_cast < uint32_t > ( step ) );

	}

}

void fonts::styling_simple ( const glyf_shape& shape, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > flags;
	stock::list < uint8_t > across;
	stock::list < uint8_t > up;
	int32_t box [ 4 ] = { 32767, 32767, -32768, -32768 };
	int32_t last [ 2 ] = { 0, 0 };

	for ( const glyf_point& point : shape.points ) {

		int32_t x = static_cast < int32_t > ( point.x );
		int32_t y = static_cast < int32_t > ( point.y );

		flags.push ( point.on ? GLYF_ON_CURVE : 0 );
		styling_corner ( flags, across, x - last [ 0 ], GLYF_X_SHORT, GLYF_X_SAME );
		styling_corner ( flags, up, y - last [ 1 ], GLYF_Y_SHORT, GLYF_Y_SAME );
		last [ 0 ] = x;
		last [ 1 ] = y;
		box [ 0 ] = stock::min ( box [ 0 ], x );
		box [ 1 ] = stock::min ( box [ 1 ], y );
		box [ 2 ] = stock::max ( box [ 2 ], x );
		box [ 3 ] = stock::max ( box [ 3 ], y );

	}

	builder_u16 ( out, static_cast < uint32_t > ( shape.ends.count ( ) ) );

	for ( int32_t side : box )
		builder_u16 ( out, static_cast < uint32_t > ( side ) );

	for ( int32_t end : shape.ends )
		builder_u16 ( out, static_cast < uint32_t > ( end ) );

	builder_u16 ( out, 0 );

	for ( int32_t i = 0; i < flags.count ( ); ) {

		int32_t run = 1;

		while ( i + run < flags.count ( ) && run < 256 && flags [ i + run ] == flags [ i ] )
			run++;

		builder_u8 ( out, flags [ i ] | ( run > 1 ? GLYF_REPEAT : 0u ) );

		if ( run > 1 )
			builder_u8 ( out, static_cast < uint32_t > ( run - 1 ) );

		i += run;

	}

	out.add ( across.data ( ), across.count ( ) );
	out.add ( up.data ( ), up.count ( ) );

}

bool fonts::styling_glyph ( styling& made, uint32_t glyph, stock::list < uint8_t >& out ) {

	view data;
	glyf_shape shape;
	stock::list < styling_point > points;
	stock::list < styling_point > moves;
	stock::list < int64_t > parts;
	glyph_metrics metrics = face_glyph_metrics ( made.from, glyph );
	int32_t sides = 0;

	if ( !glyf_range ( made.from.glyphs, glyph, data ) )
		return false;

	sides = data.i16 ( 0 );

	if ( sides > 0 ) {

		if ( !glyf_simple ( data, shape ) )
			return false;

		for ( const glyf_point& point : shape.points )
			points.push ( { static_cast < double > ( point.x ), static_cast < double > ( point.y ) } );

	}

	uint32_t flags = sides < 0 ? GLYF_MORE_PARTS : 0;

	for ( int64_t at = 10; flags & GLYF_MORE_PARTS; ) {

		if ( !data.holds ( at, 6 ) )
			return false;

		flags = data.u16 ( at );
		parts.push ( at );

		bool words = ( flags & GLYF_ARGS_WORDS ) != 0;
		styling_point aside;

		if ( flags & GLYF_ARGS_XY )
			aside = { static_cast < double > ( words ? data.i16 ( at + 4 ) : data.i8 ( at + 4 ) ), static_cast < double > ( words ? data.i16 ( at + 6 ) : data.i8 ( at + 5 ) ) };

		points.push ( aside );
		at += ( words ? 8 : 6 ) + ( flags & GLYF_HAS_SCALE ? 2 : flags & GLYF_HAS_XY_SCALE ? 4 : flags & GLYF_HAS_MATRIX ? 8 : 0 );

	}

	int32_t count = points.count ( );
	double left = data.i16 ( 2 ) - metrics.left_bearing;

	points.push ( { left, 0.0 } );
	points.push ( { left + metrics.advance, 0.0 } );
	points.push ( styling_point ( ) );
	points.push ( styling_point ( ) );

	if ( !styling_moves ( made, glyph, points, shape.ends, moves ) )
		return false;

	int32_t from = stock::round_to_int32 ( stock::floor ( left + moves [ count ].x + 0.5 ) );
	int32_t to = stock::round_to_int32 ( stock::floor ( left + metrics.advance + moves [ count + 1 ].x + 0.5 ) );

	made.advances.push ( stock::clamp ( to - from, 0, 65535 ) );
	made.bearings.push ( from );

	if ( sides > 0 ) {

		for ( int32_t i = 0; i < count; i++ ) {

			shape.points [ i ].x = static_cast < float > ( stock::clamp ( stock::floor ( points [ i ].x + moves [ i ].x + 0.5 ), -16384.0, 16383.0 ) );
			shape.points [ i ].y = static_cast < float > ( stock::clamp ( stock::floor ( points [ i ].y + moves [ i ].y + 0.5 ), -16384.0, 16383.0 ) );

		}

		styling_simple ( shape, out );

	}

	if ( parts.empty ( ) )
		return true;

	out.add ( data.bytes, 10 );

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		int64_t at = parts [ i ];
		uint32_t part = data.u16 ( at );
		bool words = ( part & GLYF_ARGS_WORDS ) != 0;
		int64_t after = at + ( words ? 8 : 6 );
		int32_t scales = part & GLYF_HAS_SCALE ? 2 : part & GLYF_HAS_XY_SCALE ? 4 : part & GLYF_HAS_MATRIX ? 8 : 0;
		int32_t across = words ? data.u16 ( at + 4 ) : data.u8 ( at + 4 );
		int32_t up = words ? data.u16 ( at + 6 ) : data.u8 ( at + 5 );

		if ( !data.holds ( after, scales ) )
			return false;

		if ( part & GLYF_ARGS_XY ) {

			across = stock::round_to_int32 ( stock::clamp ( stock::floor ( points [ i ].x + moves [ i ].x + 0.5 ), -32768.0, 32767.0 ) );
			up = stock::round_to_int32 ( stock::clamp ( stock::floor ( points [ i ].y + moves [ i ].y + 0.5 ), -32768.0, 32767.0 ) );

		}

		builder_u16 ( out, ( part | GLYF_ARGS_WORDS ) & ~static_cast < uint32_t > ( STYLING_PART_TAUGHT ) );
		builder_u16 ( out, data.u16 ( at + 2 ) );
		builder_u16 ( out, static_cast < uint32_t > ( across ) );
		builder_u16 ( out, static_cast < uint32_t > ( up ) );
		out.add ( data.bytes + after, scales );

	}

	return true;

}

bool fonts::styling_glyphs ( styling& made, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca ) {

	stock::list < int32_t > places;

	for ( int32_t glyph = 0; glyph < made.from.glyph_count; glyph++ ) {

		stock::list < uint8_t > one;

		if ( !styling_glyph ( made, static_cast < uint32_t > ( glyph ), one ) || glyf.count ( ) > STYLING_BYTES_MOST )
			return false;

		places.push ( glyf.count ( ) );
		builder_u32 ( loca, static_cast < uint32_t > ( glyf.count ( ) ) );
		glyf.add ( one.data ( ), one.count ( ) );
		builder_pad ( glyf, 4 );

	}

	builder_u32 ( loca, static_cast < uint32_t > ( glyf.count ( ) ) );

	glyf_source whole = made.from.glyphs;

	whole.glyf = view { glyf.data ( ), glyf.count ( ) };
	whole.loca = view { loca.data ( ), loca.count ( ) };
	whole.long_offsets = true;

	for ( int32_t glyph = 0; glyph < places.count ( ); glyph++ ) {

		view data;
		outline drawn;

		if ( !glyf_range ( whole, static_cast < uint32_t > ( glyph ), data ) || data.empty ( ) ) {

			made.bearings [ glyph ] = 0;

			continue;

		}

		if ( data.i16 ( 0 ) < 0 && glyf_outline ( whole, static_cast < uint32_t > ( glyph ), drawn ) ) {

			extent box = outline_extent ( drawn );
			const float sides [ 4 ] = { box.x_least, box.y_least, box.x_most, box.y_most };

			for ( int32_t i = 0; i < 4; i++ )
				builder_set_u16 ( glyf, places [ glyph ] + 2 + i * 2, static_cast < uint32_t > ( stock::round_to_int32 ( stock::clamp ( static_cast < double > ( sides [ i ] ), -32768.0, 32767.0 ) ) ) );

		}

		made.bearings [ glyph ] = data.i16 ( 2 ) - made.bearings [ glyph ];

	}

	return true;

}

double fonts::styling_region ( const styling& made, const view& regions, int64_t region ) {

	double share = 1.0;

	for ( int32_t a = 0; a < made.axes.count ( ); a++ ) {

		double from = regions.f2dot14 ( region + a * 6 );
		double top = regions.f2dot14 ( region + a * 6 + 2 );
		double to = regions.f2dot14 ( region + a * 6 + 4 );
		double here = made.axes [ a ].at;

		if ( top == 0.0 || here == top || from > top || top > to || ( from < 0.0 && to > 0.0 ) )
			continue;

		share *= here <= from || here >= to ? 0.0 : here < top ? ( here - from ) / ( top - from ) : ( to - here ) / ( to - top );

	}

	return share;

}

double fonts::styling_stored ( const styling& made, const view& store, uint32_t outer, uint32_t inner ) {

	view regions = store.rest ( store.u32 ( 2 ) );
	view group = store.rest ( store.u32 ( 8 + static_cast < int64_t > ( outer ) * 4 ) );
	int32_t axes = regions.u16 ( 0 );
	int32_t count = group.u16 ( 4 );
	int32_t words = group.u16 ( 2 );
	bool wide = ( words & 0x8000 ) != 0;
	double total = 0.0;

	words &= 0x7FFF;

	if ( store.u16 ( 0 ) != 1 || outer >= store.u16 ( 6 ) || inner >= group.u16 ( 0 ) || axes != made.axes.count ( ) )
		return 0.0;

	int64_t row = ( static_cast < int64_t > ( words ) + count ) * ( wide ? 2 : 1 );
	int64_t at = 6 + static_cast < int64_t > ( count ) * 2 + row * inner;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t region = 4 + static_cast < int64_t > ( group.u16 ( 6 + i * 2 ) ) * axes * 6;
		bool large = i < words;
		double step = large ? ( wide ? group.i32 ( at ) : group.i16 ( at ) ) : ( wide ? group.i16 ( at ) : group.i8 ( at ) );

		at += large ? ( wide ? 4 : 2 ) : ( wide ? 2 : 1 );
		total += step * styling_region ( made, regions, region );

	}

	return total;

}

void fonts::styling_add ( stock::list < uint8_t >& bytes, int32_t at, double amount ) {

	if ( at < 0 || at + 2 > bytes.count ( ) )
		return;

	int32_t before = view { bytes.data ( ), bytes.count ( ) }.i16 ( at );

	builder_set_u16 ( bytes, at, static_cast < uint32_t > ( stock::round_to_int32 ( stock::clamp ( stock::floor ( before + amount + 0.5 ), -32768.0, 32767.0 ) ) ) );

}

void fonts::styling_measures ( const styling& made, uint32_t name, stock::list < uint8_t >& bytes ) {

	const styling_measure known [ STYLING_MEASURES ] = {

		{ "hasc", "OS/2", 68 }, { "hdsc", "OS/2", 70 }, { "hlgp", "OS/2", 72 }, { "xhgt", "OS/2", 86 }, { "cpht", "OS/2", 88 },
		{ "hasc", "hhea", 4 }, { "hdsc", "hhea", 6 }, { "hlgp", "hhea", 8 }, { "undo", "post", 8 }, { "unds", "post", 10 }

	};

	view table = styling_table ( made, "MVAR" );
	int32_t size = table.u16 ( 6 );

	for ( int32_t i = 0; i < table.u16 ( 8 ) && size >= 8; i++ ) {

		int64_t at = 12 + static_cast < int64_t > ( i ) * size;

		for ( const styling_measure& one : known )
			if ( tag ( one.table ) == name && tag ( one.measure ) == table.u32 ( at ) )
				styling_add ( bytes, one.at, styling_stored ( made, table.rest ( table.u16 ( 10 ) ), table.u16 ( at + 4 ), table.u16 ( at + 6 ) ) );

	}

	if ( name != tag ( "OS/2" ) || bytes.count ( ) < 6 )
		return;

	for ( const styling_axis& one : made.axes )
		if ( one.name == tag ( "wght" ) )
			builder_set_u16 ( bytes, 4, static_cast < uint32_t > ( stock::clamp ( stock::round_to_int32 ( one.value ), 1, 1000 ) ) );

}

void fonts::styling_value ( const styling& made, const view& store, uint32_t form, int64_t base, int64_t at, stock::list < uint8_t >& bytes ) {

	view table { bytes.data ( ), bytes.count ( ) };
	int32_t values [ 4 ] = { -1, -1, -1, -1 };

	for ( int32_t bit = 0; bit < 8; bit++ ) {

		if ( !( form >> bit & 1 ) )
			continue;

		if ( bit < 4 )
			values [ bit ] = static_cast < int32_t > ( at );

		int64_t device = bit >= 4 ? table.u16 ( at ) : 0;

		if ( device != 0 && table.u16 ( base + device + 4 ) == STYLING_VARIES ) {

			if ( values [ bit - 4 ] >= 0 )
				styling_add ( bytes, values [ bit - 4 ], styling_stored ( made, store, table.u16 ( base + device ), table.u16 ( base + device + 2 ) ) );

			builder_set_u16 ( bytes, static_cast < int32_t > ( at ), 0 );

		}

		at += 2;

		if ( !table.holds ( at, 0 ) )
			return;

	}

}

bool fonts::styling_kerning ( styling& made, stock::list < uint8_t >& bytes ) {

	view table { bytes.data ( ), bytes.count ( ) };
	view gdef = styling_table ( made, "GDEF" );
	view store = gdef.u16 ( 2 ) >= 3 && gdef.u32 ( 14 ) != 0 ? gdef.rest ( gdef.u32 ( 14 ) ) : view ( );
	int64_t lookups = table.u16 ( 8 );

	if ( store.empty ( ) || lookups == 0 )
		return true;

	for ( int32_t i = 0; i < table.u16 ( lookups ); i++ ) {

		int64_t lookup = lookups + table.u16 ( lookups + 2 + i * 2 );

		for ( int32_t k = 0; k < table.u16 ( lookup + 4 ); k++ ) {

			int32_t kind = table.u16 ( lookup );
			int64_t at = lookup + table.u16 ( lookup + 6 + k * 2 );

			if ( kind == 9 ) {

				kind = table.u16 ( at + 2 );
				at += table.u32 ( at + 4 );

			}

			int32_t form = table.u16 ( at );
			uint32_t first = table.u16 ( at + 4 );
			uint32_t second = kind == 2 ? table.u16 ( at + 6 ) : 0;
			int64_t wide = static_cast < int64_t > ( stock::bit_count ( first & 0xFF ) ) * 2;
			int64_t high = static_cast < int64_t > ( stock::bit_count ( second & 0xFF ) ) * 2;

			if ( ( made.steps += 1 ) > STYLING_STEPS_MOST )
				return false;

			if ( !( ( first | second ) & 0xF0 ) )
				continue;

			if ( kind == 1 ) {

				int32_t count = form == 1 ? 1 : table.u16 ( at + 6 );

				for ( int32_t v = 0; v < count && table.holds ( at + 6, 2 ); v++ )
					styling_value ( made, store, first, at, at + ( form == 1 ? 6 : 8 ) + v * wide, bytes );

				made.steps += count;

			} else if ( kind == 2 && form == 1 ) {

				for ( int32_t s = 0; s < table.u16 ( at + 8 ); s++ ) {

					int64_t set = at + table.u16 ( at + 10 + s * 2 );
					int32_t count = table.u16 ( set );

					if ( ( made.steps += count ) > STYLING_STEPS_MOST )
						return false;

					for ( int32_t v = 0; v < count; v++ ) {

						int64_t record = set + 2 + v * ( 2 + wide + high );

						if ( !table.holds ( record, 2 + wide + high ) )
							break;

						styling_value ( made, store, first, set, record + 2, bytes );
						styling_value ( made, store, second, set, record + 2 + wide, bytes );

					}

				}

			} else if ( kind == 2 && form == 2 ) {

				int64_t count = static_cast < int64_t > ( table.u16 ( at + 12 ) ) * table.u16 ( at + 14 );

				if ( !table.holds ( at + 16, count * ( wide + high ) ) || ( made.steps += count ) > STYLING_STEPS_MOST )
					continue;

				for ( int64_t v = 0; v < count; v++ ) {

					styling_value ( made, store, first, at, at + 16 + v * ( wide + high ), bytes );
					styling_value ( made, store, second, at, at + 16 + v * ( wide + high ) + wide, bytes );

				}

			}

		}

	}

	return true;

}

bool fonts::styling_dropped ( uint32_t name ) {

	const char* dropped [ ] = { "fvar", "gvar", "avar", "cvar", "HVAR", "VVAR", "MVAR", "STAT", "DSIG", "fpgm", "prep", "cvt", "gasp", "hdmx", "LTSH", "VDMX" };

	for ( const char* one : dropped )
		if ( name == tag ( one ) )
			return true;

	return false;

}

bool fonts::styling_write ( const view& file, const stock::text& style, stock::list < uint8_t >& out, stock::text& why ) {

	styling made;
	stock::list < builder_table > tables;
	stock::list < uint8_t > glyf;
	stock::list < uint8_t > loca;
	const char* problem = face_problem ( file );

	out.clear ( );

	if ( problem ) {

		why = stock::text ( problem );

		return false;

	}

	if ( !styling_find ( file, style, made, why ) )
		return false;

	styling_settle ( made );

	stock::list < uint8_t > curves;
	bool newer = made.from.has_cff && made.from.charstrings.newer;
	bool moved = styling_moved ( made ) && ( newer || ( made.from.glyphs.glyph_count > 0 && !styling_table ( made, "gvar" ).empty ( ) ) );

	if ( ( newer && !curves_write ( made, curves ) ) || ( moved && !newer && !styling_glyphs ( made, glyf, loca ) ) ) {

		why = stock::text ( "the font's variations are damaged" );

		return false;

	}

	for ( int32_t i = 0; i < made.file.u16 ( made.directory + 4 ); i++ ) {

		int64_t at = made.directory + 12 + static_cast < int64_t > ( i ) * 16;
		uint32_t name = file.u32 ( at );
		view given = file.part ( file.u32 ( at + 8 ), file.u32 ( at + 12 ) );
		bool twice = false;

		for ( const builder_table& other : tables )
			twice = twice || other.name == name;

		if ( twice || given.empty ( ) || styling_dropped ( name ) )
			continue;

		builder_table& one = tables.emplace ( );

		one.name = name;

		if ( newer && name == tag ( "CFF2" ) ) {

			one.name = tag ( "CFF" );
			one.bytes = stock::move ( curves );

			continue;

		}

		if ( moved && name == tag ( "glyf" ) ) {

			one.bytes = stock::move ( glyf );

			continue;

		}

		if ( moved && name == tag ( "loca" ) ) {

			one.bytes = stock::move ( loca );

			continue;

		}

		if ( moved && name == tag ( "hmtx" ) ) {

			for ( int32_t g = 0; g < made.advances.count ( ); g++ ) {

				builder_u16 ( one.bytes, static_cast < uint32_t > ( made.advances [ g ] ) );
				builder_u16 ( one.bytes, static_cast < uint32_t > ( made.bearings [ g ] ) );

			}

			continue;

		}

		one.bytes.add ( given.bytes, static_cast < int32_t > ( given.size ) );

		if ( !moved )
			continue;

		styling_measures ( made, name, one.bytes );

		if ( name == tag ( "head" ) )
			builder_set_u16 ( one.bytes, 50, 1 );

		if ( name == tag ( "hhea" ) )
			builder_set_u16 ( one.bytes, 34, static_cast < uint32_t > ( made.advances.count ( ) ) );

		if ( name == tag ( "GPOS" ) && !styling_kerning ( made, one.bytes ) ) {

			why = stock::text ( "the font's kerning is damaged" );

			return false;

		}

	}

	for ( builder_table& one : tables )
		if ( one.name == tag ( "head" ) )
			builder_set_u32 ( one.bytes, 8, 0 );

	builder_file ( tables, made.from.has_cff, out );

	return true;

}