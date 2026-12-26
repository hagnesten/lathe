#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/middle/sequence/sequence.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/coroutines/waiting/waiting.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

code::operand code::expressions_bad ( ) {

	return operand ( );

}

bool code::expressions_is_bad ( const operand& value ) {

	return value.kind == operand_kind::NONE && value.type == 0;

}

void code::expressions_mark_text ( uint32_t mark, stock::writer& out ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		char letter = static_cast < char > ( ( mark >> ( i * 8 ) ) & 0xFF );

		if ( letter == 0 )
			break;

		out.letter ( letter );

	}

}

code::operand code::expressions_comma ( translation& t, const operand& left, const operand& right, int32_t place ) {

	bool nothing = types_kind ( t.types, left.type ) == type_kind::VOID || types_kind ( t.types, right.type ) == type_kind::VOID;

	if ( nothing || expressions_is_bad ( left ) || expressions_is_bad ( right ) || names_find ( t.names, "operator,", 9 ) < 0 )
		return right;

	operand pair [ 2 ] = { left, right };
	bool found = false;
	operand made = expressions_overloaded ( t, mark_of ( "," ), pair, 2, place, found );

	return found ? made : right;

}

code::operand code::expressions_parse ( translation& t ) {

	operand left = expressions_assignment ( t );

	while ( read_mark ( t, "," ) && !t.in_angle ) {

		int32_t place = t.at;

		expressions_unused ( t, left );
		t.at++;
		left = expressions_comma ( t, left, expressions_assignment ( t ), place );

	}

	return left;

}

void code::expressions_unused ( translation& t, const operand& value ) {

	if ( value.kind == operand_kind::ADDRESS && value.lvalue && !value.acted && ( types_qualifiers ( t.types, value.type ) & TYPES_VOLATILE ) )
		convert_value ( t, value );

}

bool code::expressions_constant ( translation& t, operand& out ) {

	int32_t place = t.at;
	bool discard = t.discard;

	t.evaluated_why = stock::text ( );
	t.discard = true;
	out = expressions_conditional ( t );
	t.discard = discard;

	bool whole = types_is_integer ( t.types, out.type ) || types_kind ( t.types, out.type ) == type_kind::ENUM;

	if ( out.kind != operand_kind::CONSTANT && whole && !t.pattern ) {

		int32_t end = t.at;

		constants_value ( t, place, false, out );
		t.at = end;

	}

	if ( out.kind == operand_kind::CONSTANT && out.global < 0 && whole )
		return true;

	if ( !expressions_is_bad ( out ) )
		expressions_not_constant ( t, place );

	return false;

}

bool code::expressions_truth ( translation& t, bool& holds ) {

	int32_t place = t.at;
	bool discard = t.discard;
	int32_t value = -1;
	int32_t known = -1;

	t.evaluated_why = stock::text ( );
	t.discard = true;

	operand given = expressions_conditional ( t );
	int32_t end = t.at;
	bool fine = !expressions_is_bad ( given ) && convert_condition ( t, given, place, value, known );

	t.discard = discard;

	if ( fine && known < 0 && !t.pattern )
		constants_condition ( t, place, false, known );

	t.at = end;
	holds = known > 0;

	if ( fine && known < 0 )
		expressions_not_constant ( t, place );

	return fine && known >= 0;

}

void code::expressions_not_constant ( translation& t, int32_t place ) {

	stock::writer message;

	message.add ( "expected an integer constant" );

	if ( !t.evaluated_why.empty ( ) )
		message.add ( "; evaluating the call " ).add ( t.evaluated_why );

	read_problem ( t, place, message );

}

code::operand code::expressions_assignment ( translation& t ) {

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return expressions_bad ( );

	}

	if ( read_is ( t, KEYWORD_THROW ) || read_is ( t, KEYWORD_CO_YIELD ) ) {

		operand made = read_is ( t, KEYWORD_THROW ) ? tries_throw ( t ) : waiting_yield ( t );

		read_leave ( t );

		return made;

	}

	ir_function* into = lower_function ( t );
	sequence_mark order;

	if ( into )
		sequence_begin ( *into, order );

	operand left = expressions_conditional ( t );
	const piece& one = read_peek ( t );

	if ( one.kind == token_kind::MARK ) {

		const char* marks [ 11 ] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=" };

		for ( const char* mark : marks ) {

			if ( !piece_mark ( one, mark ) )
				continue;

			int32_t place = t.at;

			t.at++;

			operand right;

			if ( into )
				sequence_split ( *lower_function ( t ), order );

			int32_t list = lists_choose_operator ( t, one.mark, left.type );

			if ( list != 0 ) {

				right = lists_operand ( t, list, false, place );

			} else if ( read_mark ( t, "{" ) && piece_mark ( one, "=" ) ) {

				right = expressions_temporary ( t, types_unqualified ( t.types, left.type ), place );

				init_place at;

				at.address = right.value;
				aggregates_braced ( t, at, right.type, place );
				cleanup_temporary ( t, right.value, right.type );

			} else {

				right = expressions_assignment ( t );

			}

			if ( into )
				sequence_swap ( *lower_function ( t ), order );

			operand made = expressions_assign ( t, one.mark, left, right, place );

			made.acted = true;

			read_leave ( t );

			return made;

		}

	}

	read_leave ( t );

	return left;

}

int32_t code::expressions_precedence ( const translation& t, uint32_t& mark ) {

	const piece& one = read_peek ( t );

	if ( one.kind != token_kind::MARK )
		return -1;

	mark = one.mark;

	if ( t.in_angle && ( piece_mark ( one, ">" ) || piece_mark ( one, ">>" ) ) )
		return -1;

	if ( piece_mark ( one, "||" ) ) return 3;
	if ( piece_mark ( one, "&&" ) ) return 4;
	if ( piece_mark ( one, "|" ) ) return 5;
	if ( piece_mark ( one, "^" ) ) return 6;
	if ( piece_mark ( one, "&" ) ) return 7;
	if ( piece_mark ( one, "==" ) || piece_mark ( one, "!=" ) ) return 8;
	if ( piece_mark ( one, "<" ) || piece_mark ( one, ">" ) || piece_mark ( one, "<=" ) || piece_mark ( one, ">=" ) ) return 9;
	if ( piece_mark ( one, "<=>" ) ) return 10;
	if ( piece_mark ( one, "<<" ) || piece_mark ( one, ">>" ) ) return 11;
	if ( piece_mark ( one, "+" ) || piece_mark ( one, "-" ) ) return 12;
	if ( piece_mark ( one, "*" ) || piece_mark ( one, "/" ) || piece_mark ( one, "%" ) ) return 13;
	if ( piece_mark ( one, ".*" ) || piece_mark ( one, "->*" ) ) return 14;

	return -1;

}

code::operand code::expressions_binary ( translation& t, int32_t least ) {

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return expressions_bad ( );

	}

	operand left = expressions_unary ( t );

	for ( ;; ) {

		uint32_t mark = 0;
		int32_t level = expressions_precedence ( t, mark );

		if ( level < least || expressions_is_bad ( left ) )
			break;

		int32_t place = t.at;

		t.at++;

		if ( mark == mark_of ( "&&" ) || mark == mark_of ( "||" ) ) {

			operand overloaded;

			if ( expressions_logical_overload ( t, mark, left, level + 1, place, overloaded ) ) {

				left = overloaded;
				continue;

			}

			left = convert_answer ( t, expressions_logical ( t, mark == mark_of ( "&&" ), left, level + 1, place ) );

			continue;

		}

		operand right = expressions_binary ( t, level + 1 );

		if ( expressions_is_bad ( right ) ) {

			left = right;

			break;

		}

		left = expressions_combine ( t, mark, left, right, place );

	}

	read_leave ( t );

	return left;

}

bool code::expressions_logical_overload ( translation& t, uint32_t mark, const operand& left, int32_t least, int32_t place, operand& out ) {

	if ( t.c_year > 0 || types_is_dependent ( t.types, left.type ) || names_find ( t.names, mark == mark_of ( "&&" ) ? "operator&&" : "operator||", 10 ) < 0 )
		return false;

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;
	bool previewing = t.previewing;
	bool found = false;
	operand pair [ 2 ] = { left, operand ( ) };

	t.quiet++;
	t.discard = true;
	t.previewing = true;
	pair [ 1 ] = expressions_binary ( t, least );

	if ( !expressions_is_bad ( pair [ 1 ] ) )
		expressions_overloaded ( t, mark, pair, 2, place, found );

	t.quiet--;
	t.discard = discard;
	t.previewing = previewing;
	t.quiet_failures = failures;
	t.at = start;

	if ( !found )
		return false;

	pair [ 1 ] = expressions_binary ( t, least );
	out = expressions_is_bad ( pair [ 1 ] ) ? pair [ 1 ] : expressions_overloaded ( t, mark, pair, 2, place, found );

	return true;

}

code::operand code::expressions_combine ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	if ( expressions_is_bad ( given_left ) || expressions_is_bad ( given_right ) )
		return expressions_bad ( );

	operand pair [ 2 ] = { given_left, given_right };
	bool found = false;
	operand overloaded = expressions_overloaded ( t, mark, pair, 2, place, found );

	if ( found )
		return overloaded;

	if ( mark == mark_of ( ".*" ) || mark == mark_of ( "->*" ) )
		return member_pointers_apply ( t, given_left, given_right, mark == mark_of ( "->*" ), place );

	const char* assignments [ 11 ] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=" };

	for ( const char* one : assignments )
		if ( mark == mark_of ( one ) )
			return expressions_assign ( t, mark, given_left, given_right, place );

	operand left = expressions_converted ( t, given_left, place );
	operand right = expressions_converted ( t, given_right, place );

	if ( mark == mark_of ( "<=>" ) )
		return comparisons_order ( t, left, right, place );

	bool compare = mark == mark_of ( "==" ) || mark == mark_of ( "!=" ) || mark == mark_of ( "<" ) || mark == mark_of ( ">" ) || mark == mark_of ( "<=" ) || mark == mark_of ( ">=" );

	return compare ? convert_answer ( t, expressions_compare ( t, mark, left, right, place ) ) : expressions_arithmetic ( t, mark, left, right, place );

}

code::braced_view::braced_view ( translation& of, const operand& given ) : t ( of ), at ( of.at ), packs ( of.packs ) {

	t.at = static_cast < int32_t > ( given.number );

	if ( given.turn >= 0 )
		t.packs = t.turns [ given.turn ];

}

code::braced_view::~braced_view ( ) {

	t.at = at;
	t.packs = stock::move ( packs );

}

code::operand code::expressions_braced ( translation& t ) {

	operand made;

	made.kind = operand_kind::BRACED;
	made.type = types_builtin ( type_kind::VOID );
	made.number = t.at;
	made.place = t.at;
	read_skip_balanced ( t );

	if ( !t.packs.empty ( ) ) {

		made.turn = t.turns.count ( );
		t.turns.push ( t.packs );

	}

	return made;

}

bool code::expressions_arguments ( translation& t, stock::list < operand >& out ) {

	bool angle = t.in_angle;
	const char* close = read_mark ( t, "[" ) ? "]" : ")";

	t.in_angle = false;
	t.at++;

	if ( read_take_mark ( t, close ) ) {

		t.in_angle = angle;

		return true;

	}

	for ( ;; ) {

		if ( read_mark ( t, "{" ) && !read_mark ( t, "...", read_close_of ( t, t.at ) + 1 - t.at ) ) {

			out.push ( expressions_braced ( t ) );

			if ( read_take_mark ( t, "," ) )
				continue;

			bool fine = read_expect ( t, close );

			t.in_angle = angle;

			return fine;

		}

		int32_t start = t.at;
		int32_t end = read_element_end ( t, start, false );

		if ( end > start + 1 && piece_mark ( t.tokens [ end - 1 ], "..." ) ) {

			if ( !expressions_expand ( t, start, end, out ) ) {

				t.in_angle = angle;

				return false;

			}

			t.at = end;

			if ( read_take_mark ( t, "," ) )
				continue;

			bool fine = read_expect ( t, close );

			t.in_angle = angle;

			return fine;

		}

		operand one = expressions_assignment ( t );

		if ( expressions_is_bad ( one ) ) {

			t.in_angle = angle;

			return false;

		}

		out.push ( one );

		if ( read_take_mark ( t, "," ) )
			continue;

		bool fine = read_expect ( t, close );

		t.in_angle = angle;

		return fine;

	}

}