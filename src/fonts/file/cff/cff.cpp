#include "fonts/file/cff/cff.h"
#include "stock/math/scalar/scalar.h"

uint32_t fonts::cff_offset ( const view& bytes, int64_t at, int32_t size ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < size; i++ )
		value = ( value << 8 ) | bytes.u8 ( at + i );

	return value;

}

bool fonts::cff_index_read ( const view& table, int64_t at, cff_index& out, bool newer ) {

	int32_t head = newer ? 4 : 2;

	out = cff_index ( );

	if ( !table.holds ( at, head ) || ( newer && table.u32 ( at ) > 65535 ) )
		return false;

	int32_t count = newer ? static_cast < int32_t > ( table.u32 ( at ) ) : table.u16 ( at );

	if ( count == 0 ) {

		out.whole = table.part ( at, head );
		out.head = head;
		out.size = head;

		return true;

	}

	int32_t offset_size = table.u8 ( at + head );

	if ( offset_size < 1 || offset_size > 4 )
		return false;

	int64_t offsets = static_cast < int64_t > ( count + 1 ) * offset_size;

	if ( !table.holds ( at, head + 1 + offsets ) )
		return false;

	int64_t data_at = head + offsets;
	int64_t last = cff_offset ( table, at + head + 1 + static_cast < int64_t > ( count ) * offset_size, offset_size );

	if ( cff_offset ( table, at + head + 1, offset_size ) != 1 || last < 1 || !table.holds ( at, data_at + last ) )
		return false;

	out.whole = table.part ( at, data_at + last );
	out.count = count;
	out.head = head;
	out.offset_size = offset_size;
	out.data_at = data_at;
	out.size = data_at + last;

	return true;

}

fonts::view fonts::cff_index_item ( const cff_index& index, int32_t item ) {

	if ( item < 0 || item >= index.count )
		return view ( );

	int64_t from = cff_offset ( index.whole, index.head + 1 + static_cast < int64_t > ( item ) * index.offset_size, index.offset_size );
	int64_t to = cff_offset ( index.whole, index.head + 1 + static_cast < int64_t > ( item + 1 ) * index.offset_size, index.offset_size );

	if ( from < 1 || to < from )
		return view ( );

	return index.whole.part ( index.data_at + from, to - from );

}

double fonts::cff_real ( const view& bytes, int64_t& at ) {

	double whole = 0.0;
	int32_t exponent = 0;
	int32_t decimals = 0;
	bool negative = false;
	bool point = false;
	bool raised = false;
	bool lowered = false;
	bool done = false;

	while ( !done && at < bytes.size ) {

		uint8_t both = bytes.u8 ( at++ );

		for ( int32_t half = 0; half < 2 && !done; half++ ) {

			int32_t nibble = half == 0 ? both >> 4 : both & 15;

			if ( nibble <= 9 ) {

				if ( raised ) {

					exponent = stock::min ( exponent * 10 + nibble, 1000 );

				} else {

					whole = whole * 10.0 + nibble;
					decimals += point ? 1 : 0;

				}

			} else if ( nibble == 10 ) {

				point = true;

			} else if ( nibble == 11 || nibble == 12 ) {

				raised = true;
				lowered = nibble == 12;

			} else if ( nibble == 14 ) {

				negative = true;

			} else if ( nibble == 15 ) {

				done = true;

			}

		}

	}

	int32_t power = ( lowered ? -exponent : exponent ) - decimals;

	for ( int32_t i = 0; i < power && i < 400; i++ )
		whole *= 10.0;

	for ( int32_t i = 0; i < -power && i < 400; i++ )
		whole /= 10.0;

	return negative ? -whole : whole;

}

int32_t fonts::cff_dict_find ( const view& dict, int32_t wanted, double* operands ) {

	int64_t at = 0;
	int32_t count = 0;

	while ( at < dict.size ) {

		int32_t first = dict.u8 ( at );
		double value = 0.0;

		if ( first <= CFF_STORE ) {

			int32_t op = first;

			at++;

			if ( first == 12 )
				op = CFF_ESCAPE + dict.u8 ( at++ );

			if ( op == wanted )
				return count;

			count = 0;

			continue;

		}

		if ( first == 28 ) {

			value = dict.i16 ( at + 1 );
			at += 3;

		} else if ( first == 29 ) {

			value = dict.i32 ( at + 1 );
			at += 5;

		} else if ( first == 30 ) {

			at++;
			value = cff_real ( dict, at );

		} else if ( first >= 32 && first <= 246 ) {

			value = first - 139;
			at++;

		} else if ( first >= 247 && first <= 250 ) {

			value = ( first - 247 ) * 256 + dict.u8 ( at + 1 ) + 108;
			at += 2;

		} else if ( first >= 251 && first <= 254 ) {

			value = -( first - 251 ) * 256 - dict.u8 ( at + 1 ) - 108;
			at += 2;

		} else {

			return -1;

		}

		if ( count >= CFF_STACK_MOST )
			return -1;

		operands [ count++ ] = value;

	}

	return -1;

}

bool fonts::cff_private_read ( const view& table, const view& dict, cff_private& out, bool newer ) {

	double given [ CFF_STACK_MOST ];

	out = cff_private ( );

	if ( cff_dict_find ( dict, CFF_PRIVATE, given ) != 2 )
		return false;

	int64_t size = static_cast < int64_t > ( given [ 0 ] );
	int64_t offset = static_cast < int64_t > ( given [ 1 ] );
	view inner = table.part ( offset, size );

	if ( inner.empty ( ) && size != 0 )
		return false;

	if ( cff_dict_find ( inner, CFF_DEFAULT_WIDTH, given ) == 1 )
		out.default_width = static_cast < float > ( given [ 0 ] );

	if ( cff_dict_find ( inner, CFF_NOMINAL_WIDTH, given ) == 1 )
		out.nominal_width = static_cast < float > ( given [ 0 ] );

	if ( cff_dict_find ( inner, CFF_SUBRS, given ) == 1 && given [ 0 ] > 0.0 )
		cff_index_read ( table, offset + static_cast < int64_t > ( given [ 0 ] ), out.subrs, newer );

	if ( newer && cff_dict_find ( inner, CFF_CHOICE, given ) == 1 )
		out.choice = stock::to_int32 ( static_cast < float > ( given [ 0 ] ) );

	return true;

}

bool fonts::cff_open ( const view& table, cff_font& out ) {

	cff_index names;
	cff_index tops;
	cff_index strings;
	double given [ CFF_STACK_MOST ];

	out = cff_font ( );
	out.table = table;

	if ( table.u8 ( 0 ) == CFF_NEWER )
		return cff_open_newer ( table, out );

	if ( table.u8 ( 0 ) != 1 || !table.holds ( 0, 4 ) )
		return false;

	if ( !cff_index_read ( table, table.u8 ( 2 ), names ) || !cff_index_read ( table, table.u8 ( 2 ) + names.size, tops ) )
		return false;

	int64_t after = table.u8 ( 2 ) + names.size + tops.size;

	if ( !cff_index_read ( table, after, strings ) || !cff_index_read ( table, after + strings.size, out.global_subrs ) )
		return false;

	view top = cff_index_item ( tops, 0 );

	if ( top.empty ( ) )
		return false;

	if ( cff_dict_find ( top, CFF_CHAR_STRING_TYPE, given ) == 1 && given [ 0 ] != 2.0 )
		return false;

	if ( cff_dict_find ( top, CFF_CHAR_STRINGS, given ) != 1 || !cff_index_read ( table, static_cast < int64_t > ( given [ 0 ] ), out.char_strings ) )
		return false;

	if ( cff_dict_find ( top, CFF_ROS, given ) >= 0 ) {

		out.cid = true;

		if ( cff_dict_find ( top, CFF_FONT_DICTS, given ) != 1 || !cff_index_read ( table, static_cast < int64_t > ( given [ 0 ] ), out.font_dicts ) )
			return false;

		if ( cff_dict_find ( top, CFF_FONT_SELECT, given ) != 1 )
			return false;

		out.font_select = table.rest ( static_cast < int64_t > ( given [ 0 ] ) );

		return !out.font_select.empty ( ) && out.font_dicts.count > 0;

	}

	if ( cff_dict_find ( top, CFF_PRIVATE, given ) >= 0 && !cff_private_read ( table, top, out.main ) )
		return false;

	return out.char_strings.count > 0;

}

bool fonts::cff_open_newer ( const view& table, cff_font& out ) {

	double given [ CFF_STACK_MOST ];
	int64_t head = table.u8 ( 2 );
	view top = table.part ( head, table.u16 ( 3 ) );

	out.newer = true;
	out.cid = true;

	if ( top.empty ( ) || !cff_index_read ( table, head + top.size, out.global_subrs, true ) )
		return false;

	if ( cff_dict_find ( top, CFF_CHAR_STRINGS, given ) != 1 || !cff_index_read ( table, static_cast < int64_t > ( given [ 0 ] ), out.char_strings, true ) )
		return false;

	if ( cff_dict_find ( top, CFF_FONT_DICTS, given ) != 1 || !cff_index_read ( table, static_cast < int64_t > ( given [ 0 ] ), out.font_dicts, true ) )
		return false;

	if ( cff_dict_find ( top, CFF_FONT_SELECT, given ) == 1 )
		out.font_select = table.rest ( static_cast < int64_t > ( given [ 0 ] ) );

	if ( cff_dict_find ( top, CFF_STORE, given ) == 1 )
		out.store = table.rest ( static_cast < int64_t > ( given [ 0 ] ) + 2 );

	return out.char_strings.count > 0 && out.font_dicts.count > 0;

}

int32_t fonts::cff_bias ( int32_t count ) {

	if ( count < 1240 )
		return 107;

	if ( count < 33900 )
		return 1131;

	return 32768;

}

int32_t fonts::cff_font_dict ( const cff_font& font, uint32_t glyph ) {

	const view& select = font.font_select;
	int32_t format = select.u8 ( 0 );

	if ( select.empty ( ) )
		return 0;

	if ( format == 0 )
		return select.holds ( 1 + static_cast < int64_t > ( glyph ), 1 ) ? select.u8 ( 1 + static_cast < int64_t > ( glyph ) ) : -1;

	if ( format != 3 && !( format == 4 && font.newer ) )
		return -1;

	bool large = format == 4;
	int64_t ranges = large ? select.u32 ( 1 ) : select.u16 ( 1 );
	int64_t first = large ? 5 : 3;
	int64_t size = large ? 6 : 3;

	auto start = [ & ] ( int64_t range ) {

		return large ? select.u32 ( first + range * size ) : static_cast < uint32_t > ( select.u16 ( first + range * size ) );

	};

	if ( ranges == 0 || !select.holds ( first, ranges * size + ( large ? 4 : 2 ) ) || glyph < start ( 0 ) || glyph >= start ( ranges ) )
		return -1;

	int64_t low = 0;
	int64_t high = ranges - 1;

	while ( low < high ) {

		int64_t middle = ( low + high + 1 ) / 2;

		if ( start ( middle ) <= glyph )
			low = middle;
		else
			high = middle - 1;

	}

	return large ? select.u16 ( first + low * size + 4 ) : select.u8 ( first + low * size + 2 );

}

void fonts::cff_take_width ( cff_run& run, bool extra ) {

	if ( run.width_done )
		return;

	run.width_done = true;
	run.width = run.local->default_width;

	if ( !extra || run.depth == 0 )
		return;

	run.width = run.local->nominal_width + run.stack [ 0 ];

	for ( int32_t i = 1; i < run.depth; i++ )
		run.stack [ i - 1 ] = run.stack [ i ];

	run.depth--;

}

void fonts::cff_move ( cff_run& run, float dx, float dy ) {

	run.x += dx;
	run.y += dy;
	run.out->move ( run.x, run.y );
	run.open = true;

}

void fonts::cff_line ( cff_run& run, float dx, float dy ) {

	if ( !run.open )
		cff_move ( run, 0.0f, 0.0f );

	run.x += dx;
	run.y += dy;
	run.out->line ( run.x, run.y );

}

void fonts::cff_curve ( cff_run& run, float dx1, float dy1, float dx2, float dy2, float dx3, float dy3 ) {

	if ( !run.open )
		cff_move ( run, 0.0f, 0.0f );

	float x1 = run.x + dx1;
	float y1 = run.y + dy1;
	float x2 = x1 + dx2;
	float y2 = y1 + dy2;

	run.x = x2 + dx3;
	run.y = y2 + dy3;
	run.out->cubic ( x1, y1, x2, y2, run.x, run.y );

}

bool fonts::cff_curves ( cff_run& run, int32_t op ) {

	const float* s = run.stack;
	int32_t count = run.depth;
	int32_t i = 0;

	if ( op == 8 ) {

		if ( count < 6 || count % 6 != 0 )
			return false;

		for ( ; i + 6 <= count; i += 6 )
			cff_curve ( run, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], s [ i + 4 ], s [ i + 5 ] );

	} else if ( op == 24 ) {

		if ( count < 8 || ( count - 2 ) % 6 != 0 )
			return false;

		for ( ; i + 8 <= count; i += 6 )
			cff_curve ( run, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], s [ i + 4 ], s [ i + 5 ] );

		cff_line ( run, s [ i ], s [ i + 1 ] );

	} else if ( op == 25 ) {

		if ( count < 8 || ( count - 6 ) % 2 != 0 )
			return false;

		for ( ; i + 6 < count; i += 2 )
			cff_line ( run, s [ i ], s [ i + 1 ] );

		cff_curve ( run, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], s [ i + 4 ], s [ i + 5 ] );

	} else if ( op == 26 || op == 27 ) {

		float side = 0.0f;

		if ( count % 4 == 1 )
			side = s [ i++ ];

		if ( count - i < 4 || ( count - i ) % 4 != 0 )
			return false;

		for ( ; i + 4 <= count; i += 4 ) {

			if ( op == 26 )
				cff_curve ( run, side, s [ i ], s [ i + 1 ], s [ i + 2 ], 0.0f, s [ i + 3 ] );
			else
				cff_curve ( run, s [ i ], side, s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], 0.0f );

			side = 0.0f;

		}

	} else {

		bool flat = op == 31;

		if ( count < 4 || ( count % 4 != 0 && count % 4 != 1 ) )
			return false;

		while ( i + 4 <= count ) {

			bool last = count - i == 5;
			float extra = last ? s [ i + 4 ] : 0.0f;

			if ( flat )
				cff_curve ( run, s [ i ], 0.0f, s [ i + 1 ], s [ i + 2 ], extra, s [ i + 3 ] );
			else
				cff_curve ( run, 0.0f, s [ i ], s [ i + 1 ], s [ i + 2 ], s [ i + 3 ], extra );

			i += last ? 5 : 4;
			flat = !flat;

		}

	}

	run.depth = 0;

	return true;

}

bool fonts::cff_flex ( cff_run& run, int32_t op ) {

	const float* s = run.stack;

	if ( op == 34 ) {

		if ( run.depth != 7 )
			return false;

		cff_curve ( run, s [ 0 ], 0.0f, s [ 1 ], s [ 2 ], s [ 3 ], 0.0f );
		cff_curve ( run, s [ 4 ], 0.0f, s [ 5 ], -s [ 2 ], s [ 6 ], 0.0f );

	} else if ( op == 35 ) {

		if ( run.depth != 13 )
			return false;

		cff_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], s [ 5 ] );
		cff_curve ( run, s [ 6 ], s [ 7 ], s [ 8 ], s [ 9 ], s [ 10 ], s [ 11 ] );

	} else if ( op == 36 ) {

		if ( run.depth != 9 )
			return false;

		cff_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], 0.0f );
		cff_curve ( run, s [ 5 ], 0.0f, s [ 6 ], s [ 7 ], s [ 8 ], -( s [ 1 ] + s [ 3 ] + s [ 7 ] ) );

	} else {

		if ( run.depth != 11 )
			return false;

		float dx = s [ 0 ] + s [ 2 ] + s [ 4 ] + s [ 6 ] + s [ 8 ];
		float dy = s [ 1 ] + s [ 3 ] + s [ 5 ] + s [ 7 ] + s [ 9 ];
		bool wide = stock::abs ( dx ) > stock::abs ( dy );

		cff_curve ( run, s [ 0 ], s [ 1 ], s [ 2 ], s [ 3 ], s [ 4 ], s [ 5 ] );
		cff_curve ( run, s [ 6 ], s [ 7 ], s [ 8 ], s [ 9 ], wide ? s [ 10 ] : -dx, wide ? -dy : s [ 10 ] );

	}

	run.depth = 0;

	return true;

}

bool fonts::cff_arithmetic ( cff_run& run, int32_t op ) {

	float* s = run.stack;
	int32_t& d = run.depth;
	int32_t takes = 0;

	if ( op == 5 || op == 9 || op == 14 || op == 18 || op == 21 || op == 26 || op == 27 || op == 29 )
		takes = 1;
	else if ( op == 3 || op == 4 || op == 10 || op == 11 || op == 12 || op == 15 || op == 20 || op == 24 || op == 28 || op == 30 )
		takes = 2;
	else if ( op == 22 )
		takes = 4;
	else if ( op != 23 )
		return false;

	if ( d < takes || d + 1 > CFF_STACK_MOST )
		return false;

	if ( op == 3 ) {

		s [ d - 2 ] = ( s [ d - 2 ] != 0.0f && s [ d - 1 ] != 0.0f ) ? 1.0f : 0.0f;
		d--;

	} else if ( op == 4 ) {

		s [ d - 2 ] = ( s [ d - 2 ] != 0.0f || s [ d - 1 ] != 0.0f ) ? 1.0f : 0.0f;
		d--;

	} else if ( op == 5 ) {

		s [ d - 1 ] = s [ d - 1 ] == 0.0f ? 1.0f : 0.0f;

	} else if ( op == 9 ) {

		s [ d - 1 ] = stock::abs ( s [ d - 1 ] );

	} else if ( op == 10 ) {

		s [ d - 2 ] = s [ d - 2 ] + s [ d - 1 ];
		d--;

	} else if ( op == 11 ) {

		s [ d - 2 ] = s [ d - 2 ] - s [ d - 1 ];
		d--;

	} else if ( op == 12 ) {

		s [ d - 2 ] = s [ d - 1 ] == 0.0f ? 0.0f : s [ d - 2 ] / s [ d - 1 ];
		d--;

	} else if ( op == 14 ) {

		s [ d - 1 ] = -s [ d - 1 ];

	} else if ( op == 15 ) {

		s [ d - 2 ] = s [ d - 2 ] == s [ d - 1 ] ? 1.0f : 0.0f;
		d--;

	} else if ( op == 18 ) {

		d--;

	} else if ( op == 20 ) {

		int32_t slot = stock::to_int32 ( s [ d - 1 ] );

		if ( slot >= 0 && slot < CFF_STORE_SIZE )
			run.store [ slot ] = s [ d - 2 ];

		d -= 2;

	} else if ( op == 21 ) {

		int32_t slot = stock::to_int32 ( s [ d - 1 ] );

		s [ d - 1 ] = slot >= 0 && slot < CFF_STORE_SIZE ? run.store [ slot ] : 0.0f;

	} else if ( op == 22 ) {

		s [ d - 4 ] = s [ d - 2 ] <= s [ d - 1 ] ? s [ d - 4 ] : s [ d - 3 ];
		d -= 3;

	} else if ( op == 23 ) {

		run.seed = run.seed * 1664525u + 1013904223u;
		s [ d++ ] = static_cast < float > ( ( run.seed >> 8 ) + 1 ) / 16777216.0f;

	} else if ( op == 24 ) {

		s [ d - 2 ] = s [ d - 2 ] * s [ d - 1 ];
		d--;

	} else if ( op == 26 ) {

		s [ d - 1 ] = stock::sqrt ( stock::abs ( s [ d - 1 ] ) );

	} else if ( op == 27 ) {

		s [ d ] = s [ d - 1 ];
		d++;

	} else if ( op == 28 ) {

		float held = s [ d - 1 ];

		s [ d - 1 ] = s [ d - 2 ];
		s [ d - 2 ] = held;

	} else if ( op == 29 ) {

		int32_t from = stock::to_int32 ( s [ d - 1 ] );

		if ( from < 0 )
			from = 0;

		if ( from > d - 2 )
			return false;

		s [ d - 1 ] = s [ d - 2 - from ];

	} else {

		int32_t amount = stock::to_int32 ( s [ d - 2 ] );
		int32_t turns = stock::to_int32 ( s [ d - 1 ] );

		d -= 2;

		if ( amount < 0 || amount > d )
			return false;

		if ( amount > 0 ) {

			float held [ CFF_STACK_MOST ];
			int32_t shift = ( ( turns % amount ) + amount ) % amount;

			for ( int32_t i = 0; i < amount; i++ )
				held [ ( i + shift ) % amount ] = s [ d - amount + i ];

			for ( int32_t i = 0; i < amount; i++ )
				s [ d - amount + i ] = held [ i ];

		}

	}

	return true;

}

bool fonts::cff_blend ( cff_run& run ) {

	const view& store = run.font->store;

	if ( run.depth < 1 || run.choice < 0 || run.choice >= store.u16 ( 6 ) )
		return false;

	view group = store.rest ( store.u32 ( 8 + static_cast < int64_t > ( run.choice ) * 4 ) );
	int32_t regions = group.u16 ( 4 );
	int32_t count = stock::to_int32 ( run.stack [ --run.depth ] );

	if ( count < 0 || count > run.depth || regions > CFF_STACK_MOST || count * ( regions + 1 ) > run.depth )
		return false;

	int32_t first = run.depth - count * ( regions + 1 );

	for ( int32_t i = 0; i < count; i++ ) {

		for ( int32_t k = 0; k < regions; k++ ) {

			int32_t region = group.u16 ( 6 + static_cast < int64_t > ( k ) * 2 );

			if ( region < run.font->share_count )
				run.stack [ first + i ] += run.stack [ first + count + i * regions + k ] * run.font->shares [ region ];

		}

	}

	run.depth = first + count;

	return true;

}

bool fonts::cff_execute ( cff_run& run, const view& code, int32_t depth ) {

	if ( depth > CFF_CALLS_DEEPEST )
		return false;

	int64_t at = 0;

	while ( at < code.size ) {

		int32_t first = code.u8 ( at );

		if ( first >= 32 || first == 28 ) {

			float value = 0.0f;

			if ( first == 28 ) {

				value = code.i16 ( at + 1 );
				at += 3;

			} else if ( first <= 246 ) {

				value = static_cast < float > ( first - 139 );
				at++;

			} else if ( first <= 250 ) {

				value = static_cast < float > ( ( first - 247 ) * 256 + code.u8 ( at + 1 ) + 108 );
				at += 2;

			} else if ( first <= 254 ) {

				value = static_cast < float > ( -( first - 251 ) * 256 - code.u8 ( at + 1 ) - 108 );
				at += 2;

			} else {

				value = code.fixed ( at + 1 );
				at += 5;

			}

			if ( at > code.size || run.depth >= CFF_STACK_MOST )
				return false;

			run.stack [ run.depth++ ] = value;

			continue;

		}

		at++;

		if ( first == 1 || first == 3 || first == 18 || first == 23 || first == 19 || first == 20 ) {

			cff_take_width ( run, ( run.depth & 1 ) != 0 );
			run.stems += run.depth / 2;
			run.depth = 0;

			if ( run.stems > CFF_STEMS_MOST )
				return false;

			if ( first == 19 || first == 20 )
				at += ( run.stems + 7 ) / 8;

		} else if ( first == 21 ) {

			cff_take_width ( run, run.depth > 2 );

			if ( run.depth < 2 )
				return false;

			cff_move ( run, run.stack [ run.depth - 2 ], run.stack [ run.depth - 1 ] );
			run.depth = 0;

		} else if ( first == 22 || first == 4 ) {

			cff_take_width ( run, run.depth > 1 );

			if ( run.depth < 1 )
				return false;

			if ( first == 22 )
				cff_move ( run, run.stack [ run.depth - 1 ], 0.0f );
			else
				cff_move ( run, 0.0f, run.stack [ run.depth - 1 ] );

			run.depth = 0;

		} else if ( first == 5 ) {

			if ( run.depth < 2 || ( run.depth & 1 ) != 0 )
				return false;

			for ( int32_t i = 0; i + 1 < run.depth; i += 2 )
				cff_line ( run, run.stack [ i ], run.stack [ i + 1 ] );

			run.depth = 0;

		} else if ( first == 6 || first == 7 ) {

			if ( run.depth < 1 )
				return false;

			for ( int32_t i = 0; i < run.depth; i++ ) {

				bool flat = ( ( i & 1 ) == 0 ) == ( first == 6 );

				cff_line ( run, flat ? run.stack [ i ] : 0.0f, flat ? 0.0f : run.stack [ i ] );

			}

			run.depth = 0;

		} else if ( first == 8 || first == 24 || first == 25 || first == 26 || first == 27 || first == 30 || first == 31 ) {

			if ( !cff_curves ( run, first ) )
				return false;

		} else if ( first == 10 || first == 29 ) {

			const cff_index& subrs = first == 10 ? run.local->subrs : run.font->global_subrs;

			if ( run.depth < 1 )
				return false;

			int32_t item = stock::to_int32 ( run.stack [ --run.depth ] ) + cff_bias ( subrs.count );
			view called = cff_index_item ( subrs, item );

			if ( called.empty ( ) || !cff_execute ( run, called, depth + 1 ) )
				return false;

			if ( run.ended )
				return true;

		} else if ( first == 11 ) {

			return true;

		} else if ( first == 15 && run.font->newer ) {

			if ( run.depth < 1 )
				return false;

			run.choice = stock::to_int32 ( run.stack [ --run.depth ] );

		} else if ( first == 16 && run.font->newer ) {

			if ( !cff_blend ( run ) )
				return false;

		} else if ( first == 14 ) {

			cff_take_width ( run, run.depth == 1 || run.depth == 5 );

			if ( run.depth >= 4 )
				return false;

			run.depth = 0;
			run.ended = true;

			return true;

		} else if ( first == 12 ) {

			int32_t second = code.u8 ( at++ );

			if ( second >= 34 && second <= 37 ) {

				if ( !cff_flex ( run, second ) )
					return false;

			} else if ( second == 0 ) {

				run.depth = 0;

			} else if ( !cff_arithmetic ( run, second ) ) {

				return false;

			}

		} else {

			return false;

		}

	}

	run.ended = run.ended || ( run.font->newer && depth == 0 );

	return depth > 0 || run.font->newer;

}

bool fonts::cff_outline ( const cff_font& font, uint32_t glyph, outline& out, float& width ) {

	cff_private chosen;
	cff_run run;

	out.clear ( );
	width = 0.0f;

	if ( glyph >= static_cast < uint32_t > ( font.char_strings.count ) )
		return false;

	view code = cff_index_item ( font.char_strings, static_cast < int32_t > ( glyph ) );

	if ( code.empty ( ) )
		return font.newer;

	run.local = &font.main;

	if ( font.cid ) {

		int32_t which = cff_font_dict ( font, glyph );

		if ( which < 0 || which >= font.font_dicts.count || !cff_private_read ( font.table, cff_index_item ( font.font_dicts, which ), chosen, font.newer ) )
			return false;

		run.local = &chosen;

	}

	run.font = &font;
	run.out = &out;
	run.choice = run.local->choice;
	run.width_done = font.newer;

	if ( !cff_execute ( run, code, 0 ) || !run.ended ) {

		out.clear ( );

		return false;

	}

	width = run.width_done ? run.width : run.local->default_width;

	return true;

}