#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/convert/convert.h"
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

code::operand code::expressions_parse ( translation& t ) {

	operand left = expressions_assignment ( t );

	while ( read_mark ( t, "," ) && !t.in_angle ) {

		t.at++;
		left = expressions_assignment ( t );

	}

	return left;

}

bool code::expressions_constant ( translation& t, operand& out ) {

	int32_t place = t.at;
	bool discard = t.discard;

	t.evaluated_why = stock::text ( );
	t.discard = true;
	out = expressions_conditional ( t );
	t.discard = discard;

	if ( out.kind == operand_kind::CONSTANT && out.global < 0 && ( types_is_integer ( t.types, out.type ) || types_kind ( t.types, out.type ) == type_kind::ENUM ) )
		return true;

	if ( !expressions_is_bad ( out ) ) {

		stock::writer message;

		message.add ( "expected an integer constant" );

		if ( !t.evaluated_why.empty ( ) )
			message.add ( "; evaluating the call " ).add ( t.evaluated_why );

		read_problem ( t, place, message );

	}

	return false;

}

code::operand code::expressions_assignment ( translation& t ) {

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return expressions_bad ( );

	}

	if ( read_is ( t, KEYWORD_THROW ) ) {

		read_problem ( t, t.at, "exceptions are not supported: errors are return values" );
		read_skip_statement ( t );
		read_leave ( t );

		return expressions_bad ( );

	}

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

			if ( read_mark ( t, "{" ) && piece_mark ( one, "=" ) ) {

				right = expressions_temporary ( t, types_unqualified ( t.types, left.type ), place );

				init_place at;

				at.address = right.value;
				initialize_braced ( t, at, right.type, place );

			} else {

				right = expressions_assignment ( t );

			}

			operand made = expressions_assign ( t, one.mark, left, right, place );

			read_leave ( t );

			return made;

		}

	}

	read_leave ( t );

	return left;

}

code::operand code::expressions_conditional ( translation& t ) {

	operand condition = expressions_binary ( t, 3 );

	if ( !read_mark ( t, "?" ) )
		return condition;

	int32_t place = t.at;

	t.at++;

	int32_t value = -1;
	int32_t known = -1;

	if ( !convert_condition ( t, condition, place, value, known ) )
		return expressions_bad ( );

	if ( known >= 0 ) {

		bool discard = t.discard;
		bool angle = t.in_angle;

		t.discard = discard || known == 0;
		t.in_angle = false;

		operand yes = expressions_parse ( t );

		t.in_angle = angle;
		t.discard = discard;
		read_expect ( t, ":" );
		t.discard = discard || known == 1;

		operand no = expressions_assignment ( t );

		t.discard = discard;

		operand chosen = known ? yes : no;
		operand other = known ? no : yes;

		if ( types_is_arithmetic ( t.types, yes.type ) && types_is_arithmetic ( t.types, no.type ) && !convert_same_unqualified ( t, yes.type, no.type ) )
			return convert_arithmetic ( t, convert_value ( t, chosen ), convert_common ( t, yes.type, no.type ) );

		( void ) other;

		return chosen;

	}

	int32_t yes_block = lower_block ( t );
	int32_t no_block = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, value, yes_block, no_block );
	lower_enter ( t, yes_block );

	bool angle = t.in_angle;

	t.in_angle = false;

	operand yes = expressions_parse ( t );

	t.in_angle = angle;

	int32_t yes_end = lower_here ( t );

	read_expect ( t, ":" );
	lower_enter ( t, no_block );

	operand no = expressions_assignment ( t );

	if ( expressions_is_bad ( yes ) || expressions_is_bad ( no ) )
		return expressions_bad ( );

	bool both_lvalues = yes.lvalue && no.lvalue && yes.kind == operand_kind::ADDRESS && no.kind == operand_kind::ADDRESS && yes.type == no.type;
	bool records = types_is_record ( t.types, yes.type ) && types_is_record ( t.types, no.type );
	int32_t result_type = 0;

	if ( both_lvalues || records ) {

		if ( !convert_same_unqualified ( t, yes.type, no.type ) ) {

			read_problem ( t, place, "the two sides of ?: have different types" );

			return expressions_bad ( );

		}

		int32_t no_address = convert_address ( t, no ).value;
		int32_t no_end = lower_here ( t );

		lower_jump ( t, done );
		lower_enter ( t, yes_end );

		int32_t yes_address = convert_address ( t, yes ).value;

		yes_end = lower_here ( t );
		lower_jump ( t, done );
		lower_enter ( t, done );

		operand made;

		made.kind = operand_kind::ADDRESS;
		made.type = yes.type;
		made.lvalue = both_lvalues;
		made.value = lower_phi ( t, ir_type::I64 );
		lower_phi_add ( t, made.value, yes_end, yes_address );
		lower_phi_add ( t, made.value, no_end, no_address );

		return made;

	}

	operand no_value = convert_value ( t, no );
	int32_t no_here = lower_here ( t );

	lower_enter ( t, yes_end );

	operand yes_value = convert_value ( t, yes );

	yes_end = lower_here ( t );
	lower_enter ( t, no_here );

	if ( types_is_arithmetic ( t.types, yes_value.type ) && types_is_arithmetic ( t.types, no_value.type ) )
		result_type = convert_common ( t, yes_value.type, no_value.type );
	else if ( types_is_pointer ( t.types, yes_value.type ) && ( convert_same_unqualified ( t, yes_value.type, no_value.type ) || convert_is_null ( t, no_value ) ) )
		result_type = types_unqualified ( t.types, yes_value.type );
	else if ( types_is_pointer ( t.types, no_value.type ) && convert_is_null ( t, yes_value ) )
		result_type = types_unqualified ( t.types, no_value.type );
	else if ( convert_same_unqualified ( t, yes_value.type, no_value.type ) )
		result_type = types_unqualified ( t.types, yes_value.type );
	else {

		read_problem ( t, place, "the two sides of ?: have types that do not mix" );

		return expressions_bad ( );

	}

	if ( types_kind ( t.types, result_type ) == type_kind::VOID ) {

		lower_jump ( t, done );
		lower_enter ( t, yes_end );
		lower_jump ( t, done );
		lower_enter ( t, done );

		operand made;

		made.type = result_type;

		return made;

	}

	int32_t no_converted = convert_materialize ( t, convert_to ( t, no_value, result_type, place, false ) );
	int32_t no_end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, yes_end );

	int32_t yes_converted = convert_materialize ( t, convert_to ( t, yes_value, result_type, place, false ) );

	yes_end = lower_here ( t );
	lower_jump ( t, done );
	lower_enter ( t, done );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = result_type;
	made.value = lower_phi ( t, lower_type ( t, result_type ) );
	lower_phi_add ( t, made.value, yes_end, yes_converted );
	lower_phi_add ( t, made.value, no_end, no_converted );

	return made;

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

			left = expressions_logical ( t, mark == mark_of ( "&&" ), left, level + 1, place );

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

code::operand code::expressions_combine ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	if ( expressions_is_bad ( given_left ) || expressions_is_bad ( given_right ) )
		return expressions_bad ( );

	operand pair [ 2 ] = { given_left, given_right };
	bool found = false;
	operand overloaded = expressions_overloaded ( t, mark, pair, 2, place, found );

	if ( found )
		return overloaded;

	const char* assignments [ 11 ] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=" };

	for ( const char* one : assignments )
		if ( mark == mark_of ( one ) )
			return expressions_assign ( t, mark, given_left, given_right, place );

	operand left = expressions_converted ( t, given_left, place );
	operand right = expressions_converted ( t, given_right, place );

	if ( mark == mark_of ( "<=>" ) ) {

		operand greater = expressions_compare ( t, mark_of ( ">" ), left, right, place );
		operand less = expressions_compare ( t, mark_of ( "<" ), left, right, place );

		if ( expressions_is_bad ( greater ) || expressions_is_bad ( less ) )
			return expressions_bad ( );

		return expressions_arithmetic ( t, mark_of ( "-" ), greater, less, place );

	}

	bool compare = mark == mark_of ( "==" ) || mark == mark_of ( "!=" ) || mark == mark_of ( "<" ) || mark == mark_of ( ">" ) || mark == mark_of ( "<=" ) || mark == mark_of ( ">=" );

	return compare ? expressions_compare ( t, mark, left, right, place ) : expressions_arithmetic ( t, mark, left, right, place );

}

bool code::expressions_arguments ( translation& t, stock::list < operand >& out ) {

	bool angle = t.in_angle;

	t.in_angle = false;
	t.at++;

	if ( read_take_mark ( t, ")" ) ) {

		t.in_angle = angle;

		return true;

	}

	for ( ;; ) {

		if ( read_mark ( t, "{" ) ) {

			operand braced;

			braced.kind = operand_kind::BRACED;
			braced.type = types_builtin ( type_kind::VOID );
			braced.number = t.at;
			braced.place = t.at;
			read_skip_balanced ( t );
			out.push ( braced );

			if ( read_take_mark ( t, "," ) )
				continue;

			bool fine = read_expect ( t, ")" );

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

			bool fine = read_expect ( t, ")" );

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

		bool fine = read_expect ( t, ")" );

		t.in_angle = angle;

		return fine;

	}

}