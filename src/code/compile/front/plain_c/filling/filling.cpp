#include "code/compile/front/plain_c/filling/filling.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::c_fill ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	int64_t reached = 0;

	if ( at.bits.count == 0 )
		initialize_zero ( t, at, type, scopes_size ( t, type ) );

	return c_fill_braced ( t, at, type, place, reached );

}

int64_t code::c_fill_length ( translation& t, int32_t type ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	int64_t reached = 0;
	bool discard = t.discard;

	t.quiet++;
	t.discard = true;
	c_fill_braced ( t, init_place ( ), type, start, reached );
	t.discard = discard;
	t.quiet--;
	t.quiet_failures = failures;
	t.at = start;

	return reached;

}

bool code::c_fill_braced ( translation& t, const init_place& at, int32_t type, int32_t place, int64_t& reached ) {

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	bool angle = t.in_angle;
	type_kind kind = types_kind ( t.types, type );
	bool fine = true;
	fill_state state;

	t.in_angle = false;
	t.at++;

	bool alone = complex_part ( t, type ) != 0 && piece_mark ( t.tokens [ read_element_end ( t, t.at, false ) ], "}" );

	if ( kind == type_kind::ARRAY && read_peek ( t ).kind == token_kind::STRING && initialize_is_text ( t, types_unqualified ( t.types, type ), 0 ) ) {

		operand text = expressions_assignment ( t );

		reached = types_at ( t.types, text.type ).length;
		initialize_from ( t, at, type, text, place );
		fine = !expressions_is_bad ( text );

	} else if ( kind == type_kind::ARRAY || ( kind == type_kind::RECORD && !alone ) || kind == type_kind::VECTOR ) {

		c_fill_open ( t, state, at, type );
		fine = c_fill_all ( t, state, place );
		reached = state.reached;

	} else if ( read_mark ( t, "{" ) ) {

		fine = c_fill_braced ( t, at, type, place, reached );

	} else {

		operand value = read_mark ( t, "}" ) ? convert_zero ( t, type ) : expressions_assignment ( t );

		initialize_from ( t, at, type, value, place );
		fine = !expressions_is_bad ( value );

	}

	read_take_mark ( t, "," );
	fine = fine && read_expect ( t, "}" );
	t.in_angle = angle;
	read_leave ( t );

	return fine;

}

bool code::c_fill_all ( translation& t, fill_state& state, int32_t place ) {

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		bool labeled = read_peek ( t ).kind == token_kind::NAME && read_mark ( t, ":", 1 );
		bool fine = read_mark ( t, "." ) || read_mark ( t, "[" ) || labeled ? c_fill_designated ( t, state, 1, place ) : c_fill_put ( t, state, place );

		if ( !fine ) {

			read_skip_to ( t, "}" );

			return false;

		}

		state.reached = stock::max ( state.reached, state.path [ 0 ].next );

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	return true;

}

void code::c_fill_open ( translation& t, fill_state& state, const init_place& at, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	fill_level& made = state.path.emplace ( );

	made.at = at;
	made.type = type;

	if ( one.kind == type_kind::RECORD )
		made.limit = t.records [ one.entity ].fields.count ( );
	else
		made.limit = one.length <= 0 ? UNIT_MOST_OBJECT : one.length;

}

code::fill_level code::c_fill_next ( translation& t, fill_state& state ) {

	fill_level& level = state.path.back ( );
	const type_entry one = types_at ( t.types, types_unqualified ( t.types, level.type ) );
	fill_level made;

	if ( one.kind == type_kind::RECORD ) {

		const field& member = t.fields [ t.records [ one.entity ].fields [ static_cast < int32_t > ( level.next ) ] ];

		made.at = initialize_field ( level.at, member );
		made.type = member.type;
		level.next = t.records [ one.entity ].is_union ? level.limit : level.next + 1;

	} else {

		made.at = initialize_at ( level.at, level.next * scopes_size ( t, one.base ) );
		made.type = one.base;
		level.next++;

	}

	return made;

}

bool code::c_fill_put ( translation& t, fill_state& state, int32_t place ) {

	operand value;
	int32_t start = t.at;
	bool braced = read_mark ( t, "{" );

	if ( !braced )
		value = expressions_assignment ( t );

	if ( expressions_is_bad ( value ) && !braced )
		return false;

	for ( ;; ) {

		while ( state.path.count ( ) > 1 && state.path.back ( ).next >= state.path.back ( ).limit )
			state.path.remove ( state.path.count ( ) - 1 );

		if ( state.path.back ( ).next >= state.path.back ( ).limit ) {

			read_problem ( t, start, types_is_record ( t.types, state.path [ 0 ].type ) ? "too many initializers for this struct" : "too many initializers for this array" );

			return false;

		}

		fill_level target = c_fill_next ( t, state );
		type_kind kind = types_kind ( t.types, target.type );
		bool text = !braced && kind == type_kind::ARRAY && value.global >= 0 && initialize_is_text ( t, types_unqualified ( t.types, target.type ), value.type );
		bool whole = braced || text || ( kind != type_kind::ARRAY && kind != type_kind::RECORD ) || ( kind == type_kind::RECORD && ( complex_part ( t, target.type ) != 0 || convert_same_unqualified ( t, value.type, target.type ) ) );

		if ( !whole ) {

			c_fill_open ( t, state, target.at, target.type );

			if ( kind == type_kind::ARRAY && scopes_size ( t, target.type ) == 0 )
				state.path.back ( ).limit = 0;

			continue;

		}

		if ( kind == type_kind::ARRAY && types_at ( t.types, types_unqualified ( t.types, target.type ) ).length <= 0 ) {

			target.type = types_array ( t.types, types_at ( t.types, target.type ).base, text ? types_at ( t.types, value.type ).length : c_fill_length ( t, target.type ) );

			if ( target.at.address >= 0 && scopes_size ( t, target.type ) > 0 ) {

				read_problem ( t, start, "only a global can fill the open array at the end of a struct" );

				return false;

			}

		}

		c_fill_make_room ( t, target.at, scopes_size ( t, target.type ) );

		if ( state.repeats )
			c_fill_clear ( t, target.at, target.type );

		int64_t reached = 0;

		if ( braced )
			return c_fill_braced ( t, target.at, target.type, place, reached );

		initialize_from ( t, target.at, target.type, value, place );

		return true;

	}

}

bool code::c_fill_designated ( translation& t, fill_state& state, int32_t depth, int32_t place ) {

	while ( state.path.count ( ) > depth )
		state.path.remove ( state.path.count ( ) - 1 );

	type_kind kind = types_kind ( t.types, state.path.back ( ).type );

	if ( read_mark ( t, "[" ) ? kind != type_kind::ARRAY : kind != type_kind::RECORD ) {

		read_problem ( t, t.at, read_mark ( t, "[" ) ? "only an array has numbered elements to initialize" : "only a struct or union has named members to initialize" );

		return false;

	}

	return read_mark ( t, "[" ) ? c_fill_elements ( t, state, place ) : c_fill_member ( t, state, place );

}

bool code::c_fill_member ( translation& t, fill_state& state, int32_t place ) {

	bool dotted = read_take_mark ( t, "." );
	int32_t name_place = t.at;
	int32_t name = read_name ( t );

	if ( !dotted )
		t.at++;

	for ( ;; ) {

		int32_t record_index = types_at ( t.types, types_unqualified ( t.types, state.path.back ( ).type ) ).entity;
		int32_t found = name >= 0 ? scopes_field ( t, record_index, name ) : -1;

		if ( found < 0 ) {

			stock::writer message;

			scopes_write_type ( t, t.records [ record_index ].type, message );
			message.add ( " has no member named " ).add ( names_letters ( t.names, name ) );
			read_problem ( t, name_place, message );

			return false;

		}

		int32_t holder = t.fields [ found ].holder;

		state.path.back ( ).next = t.records [ record_index ].fields.find ( holder >= 0 ? holder : found );

		if ( holder < 0 )
			return c_fill_after ( t, state, place );

		fill_level inner = c_fill_next ( t, state );

		c_fill_open ( t, state, inner.at, inner.type );

	}

}

bool code::c_fill_elements ( translation& t, fill_state& state, int32_t place ) {

	int32_t depth = state.path.count ( );
	int32_t start = t.at++;
	operand first;
	operand last;

	if ( !expressions_constant ( t, first ) )
		return false;

	last = first;

	if ( read_take_mark ( t, "..." ) && !expressions_constant ( t, last ) )
		return false;

	if ( !read_expect ( t, "]" ) )
		return false;

	if ( first.number < 0 || last.number < first.number || last.number >= state.path.back ( ).limit ) {

		read_problem ( t, start, "this element is outside the array" );

		return false;

	}

	int32_t after = t.at;

	for ( int64_t i = first.number; i <= last.number; i++ ) {

		while ( state.path.count ( ) > depth )
			state.path.remove ( state.path.count ( ) - 1 );

		t.at = after;
		state.path.back ( ).next = i;

		if ( !c_fill_after ( t, state, place ) )
			return false;

	}

	return true;

}

bool code::c_fill_after ( translation& t, fill_state& state, int32_t place ) {

	state.repeats = state.repeats || state.path [ 0 ].next < state.reached;

	if ( read_mark ( t, "." ) || read_mark ( t, "[" ) ) {

		fill_level inner = c_fill_next ( t, state );

		c_fill_open ( t, state, inner.at, inner.type );

		return c_fill_designated ( t, state, state.path.count ( ), place );

	}

	read_take_mark ( t, "=" );

	return c_fill_put ( t, state, place );

}

void code::c_fill_make_room ( translation& t, const init_place& at, int64_t size ) {

	if ( at.symbol < 0 || at.bits.count > 0 )
		return;

	ir_symbol& data = t.module.symbols [ at.symbol ];

	while ( data.bytes.count ( ) < at.offset + size )
		data.bytes.push ( 0 );

	data.size = stock::max ( data.size, static_cast < int64_t > ( data.bytes.count ( ) ) );

}

void code::c_fill_clear ( translation& t, const init_place& at, int32_t type ) {

	int64_t size = scopes_size ( t, type );

	if ( at.bits.count > 0 || size <= 0 )
		return;

	if ( at.symbol < 0 ) {

		if ( types_is_record ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ARRAY )
			initialize_zero ( t, at, type, size );

		return;

	}

	ir_symbol& data = t.module.symbols [ at.symbol ];

	stock::bytes_zero ( data.bytes.data ( ) + at.offset, size );

	for ( int32_t i = data.relocations.count ( ) - 1; i >= 0; i-- )
		if ( data.relocations [ i ].offset >= at.offset && data.relocations [ i ].offset < at.offset + size )
			data.relocations.remove ( i );

}