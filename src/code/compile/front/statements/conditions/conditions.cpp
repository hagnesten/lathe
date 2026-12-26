#include "code/compile/front/statements/conditions/conditions.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/statements/blocks/blocks.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/statements/nesting/nesting.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::statements_condition_start ( translation& t ) {

	int32_t close = read_close_of ( t, t.at - 1 );

	for ( int32_t k = t.at; k < close; k++ ) {

		const piece& one = t.tokens [ k ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) ) {

			k = read_close_of ( t, k );

			continue;

		}

		if ( !piece_mark ( one, ";" ) )
			continue;

		t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );
		statements_one ( t );

		return true;

	}

	return false;

}

code::operand code::statements_condition_bound ( translation& t, int32_t type, bool tests ) {

	int32_t place = t.at;
	int32_t value = -1;
	int32_t known = -1;
	bound_names names;
	operand whole;

	if ( !statements_bound_value ( t, type, nullptr, place, names, whole ) || ( tests && !convert_condition ( t, whole, place, value, known ) ) )
		return expressions_bad ( );

	statements_bind_all ( t, names, whole, place );

	if ( !tests )
		return whole;

	operand made = convert_constant ( types_builtin ( type_kind::BOOL ), known );

	if ( known < 0 ) {

		made.kind = operand_kind::VALUE;
		made.value = value;

	}

	return made;

}

code::operand code::statements_condition_value ( translation& t, bool init, bool tests ) {

	bool opened = init && statements_condition_start ( t );

	const piece& after = t.tokens [ read_mark ( t, "(", 1 ) ? read_close_of ( t, t.at + 1 ) + 1 : t.at ];
	bool converts = read_mark ( t, "(", 1 ) && !piece_mark ( after, "=" ) && !piece_mark ( after, "{" );

	if ( converts || !statements_starts_declaration ( t ) )
		return expressions_parse ( t );

	if ( !opened )
		t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	specifiers given;
	declarator named;
	int32_t place = t.at;
	int32_t made = -1;

	if ( !declarations_specifiers ( t, given ) )
		return expressions_bad ( );

	if ( statements_binds_next ( t, given.type ) )
		return statements_condition_bound ( t, given.type, tests );

	if ( !declarations_declarator ( t, given.type, named, false ) )
		return expressions_bad ( );

	if ( !read_mark ( t, "=" ) && !read_mark ( t, "{" ) ) {

		read_problem ( t, named.place, "a declaration in a condition needs a value" );

		return expressions_bad ( );

	}

	if ( !statements_variable ( t, named, made, given.is_constexpr ) || made < 0 )
		return expressions_bad ( );

	return expressions_variable ( t, made, place );

}

bool code::statements_condition ( translation& t, int32_t& value, int32_t& known ) {

	int32_t place = t.at;

	if ( !read_expect ( t, "(" ) )
		return false;

	int32_t mark = cleanup_mark ( t );
	operand condition = statements_condition_value ( t, true, true );

	if ( !read_expect ( t, ")" ) || expressions_is_bad ( condition ) )
		return false;

	bool fine = convert_condition ( t, condition, place, value, known );

	cleanup_flush ( t, mark, place );

	return fine;

}

bool code::statements_fixed_condition ( translation& t, int32_t& known ) {

	int32_t place = t.at;
	int32_t value = -1;

	if ( !read_expect ( t, "(" ) )
		return false;

	bool opened = statements_condition_start ( t );
	bool discard = t.discard;
	int32_t start = t.at;
	bool declares = statements_starts_declaration ( t );

	if ( declares && !opened )
		t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	t.discard = discard || !declares;

	operand condition = statements_condition_value ( t, false, true );
	int32_t end = t.at;
	bool fine = !expressions_is_bad ( condition ) && convert_condition ( t, condition, place, value, known );

	t.discard = discard;

	if ( fine && known < 0 && !declares )
		constants_condition ( t, start, true, known );

	if ( fine && known < 0 )
		read_problem ( t, place, "if constexpr needs a constant condition" );

	t.at = end;

	return read_expect ( t, ")" ) && fine && known >= 0;

}

bool code::statements_templated ( const translation& t ) {

	for ( int32_t walk = t.current; walk >= 0; walk = t.scopes [ walk ].parent )
		if ( t.scopes [ walk ].kind == scope_kind::BINDINGS )
			return true;

	return false;

}

void code::statements_pass ( translation& t ) {

	bool loops = read_is ( t, KEYWORD_FOR ) || read_is ( t, KEYWORD_WHILE ) || read_is ( t, KEYWORD_SWITCH );

	if ( read_mark ( t, "{" ) ) {

		read_skip_balanced ( t );

	} else if ( loops || read_is ( t, KEYWORD_IF ) ) {

		read_skip_to ( t, "(" );
		read_skip_balanced ( t );
		statements_pass ( t );

		if ( !loops && read_take ( t, KEYWORD_ELSE ) )
			statements_pass ( t );

	} else if ( read_take ( t, KEYWORD_DO ) ) {

		statements_pass ( t );
		read_skip_statement ( t );

	} else {

		read_skip_statement ( t );

	}

}

bool code::statements_entered ( translation& t ) {

	int32_t place = t.at;

	statements_pass ( t );

	if ( read_take ( t, KEYWORD_ELSE ) )
		statements_pass ( t );

	int32_t count = t.at - place;
	bool starts = true;

	t.at = place;

	for ( int32_t i = 0; i < count; i++ ) {

		const piece one = read_peek ( t, i );
		bool name = one.kind == token_kind::NAME;

		if ( name && ( one.name == KEYWORD_CASE || one.name == KEYWORD_DEFAULT || ( starts && read_mark ( t, ":", i + 1 ) ) ) )
			return true;

		starts = name ? one.name == KEYWORD_ELSE || one.name == KEYWORD_DO : piece_mark ( one, "{" ) || piece_mark ( one, "}" ) || piece_mark ( one, ";" ) || piece_mark ( one, ")" ) || piece_mark ( one, ":" );

	}

	return false;

}

void code::statements_unchosen ( translation& t ) {

	if ( statements_templated ( t ) ) {

		statements_pass ( t );

		return;

	}

	int32_t index = t.emit;

	t.emissions [ index ].unchosen++;
	statements_one ( t );
	t.emissions [ index ].unchosen--;

}

void code::statements_if ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	bool constant = read_take ( t, KEYWORD_CONSTEXPR );
	int32_t value = -1;
	int32_t known = -1;
	int32_t saved = t.current;
	bool inverted = !constant && read_take_mark ( t, "!" );
	bool asks = !constant && read_take ( t, KEYWORD_CONSTEVAL );

	if ( asks )
		value = lower_add ( t, ir_op::EVALUATING, ir_type::B );
	else if ( inverted )
		read_problem ( t, t.at, "expected consteval after if !" );
	else if ( constant ? !statements_fixed_condition ( t, known ) : !statements_condition ( t, value, known ) ) {

		statements_one ( t );

		if ( read_take ( t, KEYWORD_ELSE ) )
			statements_one ( t );

		t.current = saved;

		return;

	}

	if ( known >= 0 && !constant && !t.discard && statements_entered ( t ) ) {

		value = lower_constant ( t, ir_type::B, known );
		known = -1;

	}

	if ( known >= 0 ) {

		bool discard = t.discard;

		if ( constant && statements_templated ( t ) )
			nesting_choose ( t, t.emissions [ t.emit ].function, place, known == 1 );

		for ( bool chosen = known == 1; ; chosen = !chosen ) {

			t.discard = discard || !chosen;

			if ( constant && !chosen )
				statements_unchosen ( t );
			else
				statements_one ( t );

			t.discard = discard;

			if ( chosen != ( known == 1 ) || !read_take ( t, KEYWORD_ELSE ) )
				break;

		}

		if ( t.current != saved )
			cleanup_leave_scope ( t, t.current, true, t.at );

		t.current = saved;

		return;

	}

	int32_t yes = lower_block ( t );
	int32_t no = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, value, inverted ? no : yes, inverted ? yes : no );
	lower_enter ( t, yes );

	bool compiling = t.compiling_only;

	t.compiling_only = compiling || ( asks && !inverted );
	statements_one ( t );
	lower_jump ( t, done );
	lower_enter ( t, no );
	t.compiling_only = compiling || ( asks && inverted );

	if ( read_take ( t, KEYWORD_ELSE ) )
		statements_one ( t );

	t.compiling_only = compiling;
	lower_jump ( t, done );
	lower_enter ( t, done );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

void code::statements_switch ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) ) {

		read_skip_statement ( t );

		return;

	}

	int32_t saved = t.current;
	int32_t mark = cleanup_mark ( t );
	operand given = statements_condition_value ( t, true, false );

	given = convert_value ( t, types_is_record ( t.types, given.type ) ? conversions_counted ( t, given, place ) : given );
	cleanup_flush ( t, mark, place );
	read_expect ( t, ")" );

	if ( expressions_is_bad ( given ) || !( types_is_integer ( t.types, given.type ) || types_kind ( t.types, given.type ) == type_kind::ENUM ) ) {

		if ( !expressions_is_bad ( given ) )
			read_problem ( t, place, "switch needs an integer or an enum" );

		statements_one ( t );
		t.current = saved;

		return;

	}

	int32_t type = convert_promote ( t, given.type );
	operand value = convert_arithmetic ( t, given, type );
	int32_t dispatch = lower_block ( t );
	int32_t exit = lower_block ( t );
	switch_state& state = t.switches.emplace ( );

	state.type = type;
	state.emission = t.emit;
	lower_jump ( t, dispatch );
	lower_enter ( t, lower_block ( t ) );

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].breaks.push ( exit );
		t.emissions [ t.emit ].break_depths.push ( cleanup_depth ( t ) );

	}

	statements_one ( t );

	if ( t.emit >= 0 ) {

		t.emissions [ t.emit ].breaks.pop ( );
		t.emissions [ t.emit ].break_depths.pop ( );

	}

	lower_jump ( t, exit );
	lower_enter ( t, dispatch );

	switch_state done = stock::move ( t.switches.back ( ) );

	t.switches.pop ( );

	int32_t fallback = done.fallback >= 0 ? done.fallback : exit;

	if ( value.kind == operand_kind::CONSTANT ) {

		int32_t target = fallback;

		for ( int32_t i = 0; i < done.values.count ( ); i++ )
			if ( !statements_less ( t, type, value.number, done.values [ i ] ) && !statements_less ( t, type, done.lasts [ i ], value.number ) )
				target = done.blocks [ i ];

		lower_jump ( t, target );

	} else {

		ir_type ir = lower_type ( t, type );

		for ( int32_t i = 0; i < done.values.count ( ); i++ ) {

			int32_t next = lower_block ( t );

			int32_t first = lower_constant ( t, ir, done.values [ i ] );
			int32_t inside = -1;

			if ( done.values [ i ] == done.lasts [ i ] )
				inside = lower_add ( t, ir_op::EQ, ir_type::B, value.value, first );
			else
				inside = lower_add ( t, ir_op::LE_U, ir_type::B, lower_add ( t, ir_op::SUB, ir, value.value, first ), lower_constant ( t, ir, done.lasts [ i ] - done.values [ i ] ) );

			lower_branch ( t, inside, done.blocks [ i ], next );
			lower_enter ( t, next );

		}

		lower_jump ( t, fallback );

	}

	lower_enter ( t, exit );

	if ( t.current != saved )
		cleanup_leave_scope ( t, t.current, true, t.at );

	t.current = saved;

}

bool code::statements_less ( const translation& t, int32_t type, int64_t a, int64_t b ) {

	return types_is_signed ( t.types, type ) ? a < b : static_cast < uint64_t > ( a ) < static_cast < uint64_t > ( b );

}

void code::statements_case ( translation& t ) {

	int32_t place = t.at;
	bool is_default = read_is ( t, KEYWORD_DEFAULT );

	t.at++;

	if ( t.switches.empty ( ) || t.switches.back ( ).emission != t.emit ) {

		read_problem ( t, place, is_default ? "default is not inside a switch" : "case is not inside a switch" );
		read_skip_to ( t, ":" );
		read_take_mark ( t, ":" );

		return;

	}

	int64_t number = 0;
	int64_t last = 0;

	if ( !is_default ) {

		operand value;

		if ( !expressions_constant ( t, value ) ) {

			read_skip_to ( t, ":" );
			read_take_mark ( t, ":" );

			return;

		}

		number = convert_arithmetic ( t, value, t.switches.back ( ).type ).number;
		last = number;

		if ( read_take_mark ( t, "..." ) && expressions_constant ( t, value ) )
			last = convert_arithmetic ( t, value, t.switches.back ( ).type ).number;

	}

	read_expect ( t, ":" );

	int32_t block = lower_block ( t );

	lower_jump ( t, block );
	lower_enter ( t, block );

	switch_state& state = t.switches.back ( );

	if ( is_default ) {

		if ( state.fallback >= 0 && block >= 0 )
			read_problem ( t, place, "a switch has two defaults" );

		state.fallback = block;

		return;

	}

	if ( statements_less ( t, state.type, last, number ) )
		read_problem ( t, place, "this case range ends before it starts" );

	for ( int32_t i = 0; i < state.values.count ( ) && block >= 0; i++ ) {

		if ( statements_less ( t, state.type, last, state.values [ i ] ) || statements_less ( t, state.type, state.lasts [ i ], number ) )
			continue;

		read_problem ( t, place, "this case value is used twice" );

		break;

	}

	state.values.push ( number );
	state.lasts.push ( last );
	state.blocks.push ( block );

}