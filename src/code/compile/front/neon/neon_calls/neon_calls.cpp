#include "code/compile/front/neon/neon_calls/neon_calls.h"
#include "code/compile/back/listing/listing.h"
#include "code/compile/front/arm_vectors/arm_vectors.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/neon/neon_memory/neon_memory.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

char code::neon_kind ( const char* letters, int32_t size ) {

	const char* names [ 13 ] = { "s8", "u8", "s16", "u16", "s32", "u32", "s64", "u64", "f32", "f64", "p8", "p16", "p64" };
	const char* kinds = "cChHiIlLfdpqk";

	for ( int32_t i = 0; i < 13; i++ )
		if ( stock::text ( names [ i ] ) == stock::text ( letters, size ) )
			return kinds [ i ];

	return 0;

}

int32_t code::neon_kind_size ( char kind ) {

	switch ( kind ) {

		case 'c': case 'C': case 'p': return 1;
		case 'h': case 'H': case 'q': return 2;
		case 'i': case 'I': case 'f': return 4;
		default: return 8;

	}

}

char code::neon_kind_wide ( char kind ) {

	switch ( kind ) {

		case 'c': return 'h';
		case 'C': return 'H';
		case 'h': return 'i';
		case 'H': return 'I';
		case 'i': return 'l';
		case 'I': return 'L';
		case 'p': return 'q';
		case 'f': return 'd';
		default: return kind;

	}

}

char code::neon_kind_narrow ( char kind ) {

	switch ( kind ) {

		case 'h': return 'c';
		case 'H': return 'C';
		case 'i': return 'h';
		case 'I': return 'H';
		case 'l': return 'i';
		case 'L': return 'I';
		case 'd': return 'f';
		default: return kind;

	}

}

char code::neon_kind_signed ( char kind ) {

	const char* kinds = "chil";
	int32_t size = neon_kind_size ( kind );

	return kinds [ size == 8 ? 3 : size / 2 ];

}

char code::neon_kind_unsigned ( char kind ) {

	const char* kinds = "CHIL";
	int32_t size = neon_kind_size ( kind );

	return kinds [ size == 8 ? 3 : size / 2 ];

}

char code::neon_kind_real ( char kind ) {

	return neon_kind_size ( kind ) == 8 ? 'd' : 'f';

}

bool code::neon_kind_is_signed ( char kind ) {

	return kind >= 'a' && kind != 'p' && kind != 'q' && kind != 'k';

}

int32_t code::neon_type ( translation& t, const neon_value& one ) {

	bool linux = t.module.system == os::system_kind::LINUX;
	int32_t element = 0;

	switch ( one.kind ) {

		case 'c': element = types_builtin ( type_kind::SCHAR ); break;
		case 'C': case 'p': element = types_builtin ( type_kind::UCHAR ); break;
		case 'h': element = types_builtin ( type_kind::SHORT ); break;
		case 'H': case 'q': element = types_builtin ( type_kind::USHORT ); break;
		case 'i': element = types_builtin ( type_kind::INT ); break;
		case 'I': element = types_builtin ( type_kind::UINT ); break;
		case 'l': element = types_builtin ( linux ? type_kind::LONG : type_kind::LLONG ); break;
		case 'f': element = types_builtin ( type_kind::FLOAT ); break;
		case 'd': element = types_builtin ( type_kind::DOUBLE ); break;
		default: element = types_builtin ( linux ? type_kind::ULONG : type_kind::ULLONG ); break;

	}

	if ( one.form == neon_form::POINTER )
		return types_pointer ( t.types, types_qualified ( t.types, element, TYPES_CONST ) );

	return one.form == neon_form::LANES ? vectors_of ( t, element, one.bytes, t.at ) : element;

}

code::ir_type code::neon_width ( const neon_value& one ) {

	if ( one.form == neon_form::LANES )
		return one.bytes == NEON_WHOLE ? ir_type::V128 : ir_type::F64;

	int32_t size = neon_kind_size ( one.kind );

	if ( one.form == neon_form::HELD || one.kind == 'f' || one.kind == 'd' )
		return size == 8 ? ir_type::F64 : ir_type::F32;

	return size == 8 ? ir_type::I64 : ir_type::I32;

}

bool code::neon_fits ( const char* pattern, const char* name, int32_t size, neon_match& out ) {

	const char* digits = size == 8 ? "64" : size == 4 ? "32" : size == 2 ? "16" : "8";

	out.whole = *pattern == '!';
	out.way = 0;
	pattern += out.whole ? 1 : 0;

	for ( ; *pattern; pattern++ ) {

		if ( *pattern == '*' ) {

			out.whole = *name == 'q';
			name += out.whole ? 1 : 0;

		} else if ( *pattern == '#' ) {

			if ( *name++ != ( size == 8 ? 'd' : size == 4 ? 's' : size == 2 ? 'h' : 'b' ) )
				return false;

		} else if ( *pattern == '$' ) {

			for ( const char* digit = digits; *digit; digit++ )
				if ( *name++ != *digit )
					return false;

		} else if ( *pattern == '+' ) {

			stock::text rest ( name );

			if ( rest.starts ( "_laneq" ) )
				out.way = 'q';
			else if ( rest.starts ( "_lane" ) )
				out.way = 'l';
			else if ( rest.starts ( "_n" ) )
				out.way = 'n';
			else
				return false;

			name += out.way == 'q' ? 6 : out.way == 'l' ? 5 : 2;

		} else if ( *pattern != *name++ ) {

			return false;

		}

	}

	return *name == 0;

}

bool code::neon_find ( const stock::text& name, neon_match& out ) {

	int32_t cut = name.size ( ) - 1;

	while ( cut > 0 && name [ cut ] != '_' )
		cut--;

	if ( cut <= 0 || name [ 0 ] != 'v' )
		return false;

	stock::text start = name.part ( 0, cut );

	out.kind = neon_kind ( name.get ( ) + cut + 1, name.size ( ) - cut - 1 );

	for ( int32_t i = 0; i < NEON_ROWS_COUNT && out.kind != 0; i++ ) {

		const neon_row& one = neon_rows [ i ];
		bool takes = false;

		for ( const char* kind = one.kinds; *kind; kind++ )
			takes = takes || *kind == out.kind;

		if ( !takes || !neon_fits ( one.name, start.get ( ), neon_kind_size ( out.kind ), out ) )
			continue;

		out.row = &one;

		return true;

	}

	return false;

}

bool code::neon_known ( const translation& t, int32_t name ) {

	const char* letters = names_letters ( t.names, name );
	int32_t ready = names_find ( t.names, NEON_READY, sizeof ( NEON_READY ) - 1 );

	return letters [ 0 ] == 'v' && ready >= 0 && t.module.processor == os::processor_kind::ARM64 && scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, ready ) >= 0;

}

code::neon_value code::neon_shape ( const neon_match& found, char letter ) {

	char kind = found.kind;
	neon_value made;

	made.form = neon_form::LANES;
	made.kind = kind;
	made.bytes = found.whole ? NEON_WHOLE : NEON_HALF;

	switch ( letter ) {

		case 't': made.bytes = NEON_HALF; break;
		case 'Q': made.bytes = NEON_WHOLE; break;
		case 'U': made.kind = neon_kind_unsigned ( kind ); break;
		case 'S': made.kind = neon_kind_signed ( kind ); break;
		case 'F': made.kind = neon_kind_real ( kind ); break;
		case 'L': made.kind = neon_kind_wide ( kind ); break;
		case 'b': made.kind = neon_kind_is_signed ( kind ) ? 'c' : 'C'; break;

		case 'W':

			made.kind = neon_kind_wide ( kind );
			made.bytes = NEON_WHOLE;

			break;

		case 'N':
		case 'O':
		case 'M':
		case 'Y':

			made.kind = neon_kind_narrow ( kind );
			made.kind = letter == 'M' || letter == 'Y' ? neon_kind_unsigned ( made.kind ) : made.kind;
			made.bytes = letter == 'O' || letter == 'Y' ? NEON_WHOLE : NEON_HALF;

			break;

		case 'e':
		case 'u':
		case 's':
		case 'f':
		case 'g':
		case 'n':
		case 'm':

			made.form = neon_form::HELD;
			made.bytes = 0;
			made.kind = letter == 'u' ? neon_kind_unsigned ( kind ) : letter == 's' ? neon_kind_signed ( kind ) : letter == 'f' ? neon_kind_real ( kind ) : letter == 'g' ? neon_kind_wide ( kind ) : letter == 'e' ? kind : neon_kind_narrow ( kind );
			made.kind = letter == 'm' ? neon_kind_unsigned ( made.kind ) : made.kind;

			break;

		case 'E': made.form = neon_form::PLAIN; made.bytes = 0; break;
		case 'I': made.form = neon_form::NUMBER; made.bytes = 0; made.kind = 'i'; break;
		default: break;

	}

	return made;

}

void code::neon_write_operand ( const neon_value& one, int32_t number, char modifier, const neon_value& base, stock::writer& out ) {

	int32_t size = neon_kind_size ( one.kind );
	char letter = size == 8 ? 'd' : size == 4 ? 's' : size == 2 ? 'h' : 'b';
	int32_t bytes = one.bytes;

	if ( one.form == neon_form::NUMBER ) {

		out.letter ( '#' ).number ( one.number );

		return;

	}

	if ( modifier == 't' ) {

		bytes = base.bytes;
		size = neon_kind_size ( base.kind );
		letter = size == 8 ? 'd' : size == 4 ? 's' : size == 2 ? 'h' : 'b';

	}

	if ( modifier == 0 && one.form == neon_form::PLAIN && one.kind != 'f' && one.kind != 'd' ) {

		out.letter ( size == 8 ? 'x' : 'w' ).number ( number );

		return;

	}

	switch ( modifier ) {

		case 'v': out.letter ( 'v' ).number ( number ); return;
		case 'q': out.letter ( 'q' ).number ( number ); return;
		case 'd': out.letter ( 'd' ).number ( number ); return;
		case 'e': out.letter ( 'v' ).number ( number ).letter ( '.' ).letter ( letter ); return;
		case 'b': out.letter ( 'v' ).number ( number ).add ( bytes == NEON_WHOLE ? ".16b" : ".8b" ); return;
		case 'h': bytes = NEON_HALF; break;
		default: break;

	}

	if ( bytes == 0 || bytes == size )
		out.letter ( letter ).number ( number );
	else
		out.letter ( 'v' ).number ( number ).letter ( '.' ).number ( bytes / size ).letter ( letter );

}

int32_t code::neon_emit ( translation& t, const char* text, const char* end, const stock::list < neon_value >& values, const neon_value& base, bool is_signed, int32_t place ) {

	stock::list < listing_binding > bindings;
	stock::writer spelled;
	stock::writer why;
	encode_output encoded;
	int32_t from [ 2 ] = { -1, -1 };
	int32_t used = 0;
	uint32_t word = 0;
	bool keeps = *text == '=';
	bool lists = false;

	text += keeps ? 1 : 0;

	for ( const char* at = text; at < end; at++ )
		lists = lists || *at == '%';

	for ( const char* at = text; at < end; at++ ) {

		if ( *at == '?' ) {

			spelled.letter ( is_signed ? 's' : 'u' );

		} else if ( *at != '%' ) {

			spelled.letter ( *at );

		} else {

			char modifier = at [ 1 ] >= 'a' ? *++at : static_cast < char > ( 0 );
			int32_t index = *++at - '0';
			const neon_value& one = values [ index == NEON_LAST ? values.count ( ) - 1 : index ];

			if ( one.form == neon_form::NUMBER && at [ 1 ] == ']' )
				spelled.number ( one.number );
			else
				neon_write_operand ( one, 0, modifier, base, spelled );

			if ( index != 0 && one.form != neon_form::NUMBER && used < 2 )
				from [ used++ ] = one.value;

		}

	}

	for ( int32_t i = 0; i < values.count ( ) && !lists; i++ ) {

		if ( i == 1 && keeps )
			continue;

		neon_write_operand ( values [ i ], 0, 0, base, spelled.add ( i == 0 ? " " : "," ) );

		if ( i > 0 && values [ i ].form != neon_form::NUMBER && used < 2 )
			from [ used++ ] = values [ i ].value;

	}

	if ( !lower_live ( t ) )
		return -1;

	if ( !listing_assemble ( t.module, spelled.take ( ), bindings, false, encoded, why ) || encoded.bytes.count ( ) != 4 ) {

		read_problem ( t, place, why );

		return -1;

	}

	stock::bytes_copy ( &word, encoded.bytes.data ( ), 4 );

	int32_t made = lower_add ( t, ir_op::LANES, neon_width ( values [ 0 ] ), from [ 0 ], from [ 1 ], keeps ? values [ 1 ].value : -1 );

	if ( made >= 0 )
		lower_function ( t )->values [ made ].number = ( keeps ? IR_LANES_KEPT : IR_LANES_DIRECT ) | static_cast < int64_t > ( word );

	return made;

}

int32_t code::neon_hold ( translation& t, ir_type part, int32_t value ) {

	if ( ir_is_float ( part ) || part == ir_type::V128 )
		return value;

	if ( part == ir_type::I64 )
		return lower_add ( t, ir_op::BITS, ir_type::F64, value );

	return lower_add ( t, ir_op::BITS, ir_type::F32, part == ir_type::I32 ? value : lower_add ( t, ir_op::EXTEND_U, ir_type::I32, value ) );

}

code::neon_value code::neon_take ( translation& t, const operand& given, const neon_value& wanted, int32_t place ) {

	neon_value made = wanted;
	operand value = convert_to ( t, given, neon_type ( t, wanted ), place, wanted.form == neon_form::LANES && vectors_is ( t, given.type ) );

	if ( expressions_is_bad ( value ) ) {

		made.form = neon_form::NOTHING;

		return made;

	}

	if ( wanted.form == neon_form::NUMBER ) {

		if ( value.kind != operand_kind::CONSTANT ) {

			read_problem ( t, place, "this NEON function needs a constant here" );
			made.form = neon_form::NOTHING;

		}

		made.number = value.number;

		return made;

	}

	ir_type part = lower_type ( t, value.type );

	made.value = convert_materialize ( t, value );

	if ( wanted.form == neon_form::HELD )
		made.value = neon_hold ( t, part, made.value );

	return made;

}

int32_t code::neon_lane ( translation& t, const neon_value& from, const neon_value& to, int64_t lane, int32_t place ) {

	int32_t size = neon_kind_size ( from.kind );
	bool grouped = neon_kind_size ( to.kind ) == 1 && to.form == neon_form::LANES && size == 4;
	stock::list < neon_value > values;
	neon_value number;
	neon_value made = to;

	if ( lane < 0 || lane >= from.bytes / size ) {

		read_problem ( t, place, "this vector has no such lane" );

		return -1;

	}

	number.form = neon_form::NUMBER;
	number.number = lane;
	made.kind = grouped ? from.kind : to.kind;
	values.push ( made );
	values.push ( from );
	values.push ( number );

	if ( from.bytes == size && made.bytes <= size )
		return from.value;

	stock::text spelled = stock::writer ( ).add ( "dup %0,%e1[" ).number ( lane ).letter ( ']' ).take ( );

	return neon_emit ( t, spelled.get ( ), spelled.get ( ) + spelled.size ( ), values, made, false, place );

}

code::operand code::neon_give ( translation& t, const neon_value& one ) {

	int32_t type = neon_type ( t, one );
	int32_t value = one.value;
	ir_type wanted = lower_type ( t, type );

	if ( one.form == neon_form::HELD && !ir_is_float ( wanted ) )
		value = lower_add ( t, ir_op::BITS, wanted == ir_type::I64 ? ir_type::I64 : ir_type::I32, value );

	if ( one.form != neon_form::LANES && ( wanted == ir_type::I8 || wanted == ir_type::I16 ) )
		value = lower_add ( t, ir_op::TRUNCATE, wanted, value );

	return vectors_made ( type, value );

}

code::operand code::neon_wrong ( translation& t, const stock::text& name, int32_t place ) {

	stock::writer message;

	message.add ( name ).add ( " takes other arguments" );
	read_problem ( t, place, message );

	return expressions_bad ( );

}

code::operand code::neon_run ( translation& t, const neon_match& found, const stock::list < operand >& given, int32_t place ) {

	const char* shape = found.row->shape;
	const neon_value base = neon_shape ( found, 'T' );
	stock::list < neon_value > values;
	int32_t next = 0;

	values.push ( neon_shape ( found, shape [ 0 ] ) );

	for ( const char* letter = shape + 1; *letter; letter++ ) {

		bool lane = *letter == 'x' || *letter == 'X' || *letter == 'y';

		if ( next >= given.count ( ) )
			return neon_wrong ( t, stock::text ( found.row->name ), place );

		if ( !lane ) {

			values.push ( neon_take ( t, given [ next++ ], neon_shape ( found, *letter ), place ) );

		} else {

			neon_value made = neon_shape ( found, *letter == 'x' ? 'T' : *letter == 'X' ? 'e' : 'b' );
			neon_value from = neon_shape ( found, found.way == 'q' ? 'Q' : found.way == 'l' ? 't' : *letter == 'X' ? 'e' : 'E' );
			neon_value one = neon_take ( t, given [ next++ ], from, place );

			made.value = one.value;

			if ( found.way == 'n' ) {

				if ( *letter == 'x' )
					made.value = arm_vectors_spread ( t, neon_type ( t, made ), lower_type ( t, neon_type ( t, from ) ), one.value );

			} else {

				if ( next >= given.count ( ) )
					return neon_wrong ( t, stock::text ( found.row->name ), place );

				neon_value lane_number = neon_take ( t, given [ next++ ], neon_shape ( found, 'I' ), place );

				if ( lane_number.form == neon_form::NOTHING )
					return expressions_bad ( );

				made.value = neon_lane ( t, one, made, lane_number.number, place );

			}

			made.form = one.form == neon_form::NOTHING ? neon_form::NOTHING : made.form;
			values.push ( made );

		}

		if ( values.back ( ).form == neon_form::NOTHING )
			return expressions_bad ( );

	}

	if ( next != given.count ( ) )
		return neon_wrong ( t, stock::text ( found.row->name ), place );

	const char* at = found.row->text;

	if ( *at == 0 )
		values [ 0 ].value = values [ 1 ].value;

	while ( *at ) {

		const char* end = at;
		neon_value held = values [ 0 ];

		while ( *end && *end != ';' )
			end++;

		if ( *end )
			values [ 0 ] = base;

		int32_t made = neon_emit ( t, at, end, values, base, neon_kind_is_signed ( found.kind ), place );

		at = *end ? end + 1 : end;

		if ( *at ) {

			neon_value step = base;

			step.value = made;
			values.push ( step );
			values [ 0 ] = held;

		} else {

			values [ 0 ].value = made;

		}

	}

	return neon_give ( t, values [ 0 ] );

}

code::operand code::neon_renamed ( translation& t, const stock::text& name, const stock::list < operand >& given, int32_t place ) {

	neon_value made;
	neon_value from;
	int32_t cut = name.find ( "_", 0 );
	int32_t second = name.find ( "_", cut + 1 );

	made.form = from.form = neon_form::LANES;
	made.kind = neon_kind ( name.get ( ) + cut + 1, second - cut - 1 );
	from.kind = neon_kind ( name.get ( ) + second + 1, name.size ( ) - second - 1 );
	made.bytes = from.bytes = name [ cut - 1 ] == 'q' ? NEON_WHOLE : NEON_HALF;

	if ( second < 0 || made.kind == 0 || from.kind == 0 || given.count ( ) != 1 )
		return neon_wrong ( t, name, place );

	from = neon_take ( t, given [ 0 ], from, place );
	made.value = from.value;

	return from.form == neon_form::NOTHING ? expressions_bad ( ) : neon_give ( t, made );

}

code::operand code::neon_special ( translation& t, const stock::text& name, const neon_match& found, const stock::list < operand >& given, int32_t place ) {

	const char wanted [ 4 ] [ 4 ] = { { 'T', 'I', 0, 0 }, { 'E', 'T', 'I', 0 }, { 'T', 'T', 'I', 0 }, { 0, 0, 0, 0 } };
	int32_t way = name.starts ( "vget" ) ? 0 : name.starts ( "vset" ) ? 1 : name.starts ( "vext" ) ? 2 : 3;
	bool real = found.kind == 'f' || found.kind == 'd';
	stock::list < neon_value > values;
	stock::writer spelled;

	values.push ( neon_shape ( found, way == 0 ? real ? 'e' : 'E' : 'T' ) );

	if ( way == 3 ) {

		neon_match bits = found;

		bits.kind = 'L';

		if ( given.count ( ) != 1 )
			return neon_wrong ( t, name, place );

		values [ 0 ].bytes = NEON_HALF;
		values [ 0 ].value = neon_take ( t, given [ 0 ], neon_shape ( bits, 'e' ), place ).value;

		return neon_give ( t, values [ 0 ] );

	}

	for ( int32_t i = 0; wanted [ way ] [ i ] != 0; i++ ) {

		if ( i >= given.count ( ) )
			return neon_wrong ( t, name, place );

		values.push ( neon_take ( t, given [ i ], neon_shape ( found, wanted [ way ] [ i ] ), place ) );

		if ( values.back ( ).form == neon_form::NOTHING )
			return expressions_bad ( );

	}

	const neon_value base = neon_shape ( found, 'T' );
	int32_t size = neon_kind_size ( found.kind );
	int64_t lane = values.back ( ).number;

	if ( lane < 0 || lane >= base.bytes / size ) {

		read_problem ( t, place, "this vector has no such lane" );

		return expressions_bad ( );

	}

	if ( way == 0 && base.bytes == size ) {

		values [ 0 ].form = neon_form::HELD;
		values [ 0 ].value = values [ 1 ].value;

		return neon_give ( t, values [ 0 ] );

	}

	if ( way == 1 ) {

		neon_value kept = values [ 1 ];

		values [ 1 ] = values [ 2 ];
		values [ 2 ] = kept;

	}

	if ( way == 0 )
		spelled.add ( real ? "dup %0,%e1[" : "umov %0,%e1[" ).number ( lane ).letter ( ']' );
	else if ( way == 1 )
		spelled.add ( "=ins %e0[" ).number ( lane ).add ( real ? "],%e2[0]" : "],%2" );
	else
		spelled.add ( "ext %b0,%b1,%b2,#" ).number ( lane * size );

	stock::text letters = spelled.take ( );

	values [ 0 ].value = neon_emit ( t, letters.get ( ), letters.get ( ) + letters.size ( ), values, base, false, place );

	return neon_give ( t, values [ 0 ] );

}

code::operand code::neon_call ( translation& t, int32_t name_index, int32_t place ) {

	const stock::text name ( names_letters ( t.names, name_index ) );
	stock::list < operand > given;
	neon_match found;
	bool angle = t.in_angle;

	t.in_angle = false;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	while ( !read_mark ( t, ")" ) ) {

		operand one = convert_value ( t, expressions_assignment ( t ) );

		if ( expressions_is_bad ( one ) ) {

			read_skip_to ( t, ")" );
			read_take_mark ( t, ")" );
			t.in_angle = angle;

			return one;

		}

		given.push ( one );

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	if ( name.starts ( "vreinterpret" ) )
		return neon_renamed ( t, name, given, place );

	if ( neon_find ( name, found ) )
		return neon_run ( t, found, given, place );

	const char* const specials [ 4 ] = { "vget*_lane", "vset*_lane", "vext*", "vcreate" };
	int32_t cut = name.size ( ) - 1;

	while ( cut > 0 && name [ cut ] != '_' )
		cut--;

	stock::text start = name.part ( 0, cut );

	found.kind = neon_kind ( name.get ( ) + cut + 1, name.size ( ) - cut - 1 );

	for ( const char* special : specials )
		if ( found.kind != 0 && neon_fits ( special, start.get ( ), 1, found ) )
			return neon_special ( t, name, found, given, place );

	return neon_memory ( t, name, given, place );

}