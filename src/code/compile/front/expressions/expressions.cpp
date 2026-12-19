#include "code/compile/front/expressions/expressions.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarations.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/statements/statements.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/rtti/rtti.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"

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

bool code::expressions_fold_operator ( const translation& t, int32_t at ) {

	if ( at < 0 || at >= t.token_count || t.tokens [ at ].kind != token_kind::MARK )
		return false;

	const char* marks [ 32 ] = { "+", "-", "*", "/", "%", "^", "&", "|", "=", "<", ">", "<<", ">>", "+=", "-=", "*=", "/=", "%=", "^=", "&=", "|=", "<<=", ">>=", "==", "!=", "<=", ">=", "&&", "||", ",", ".*", "->*" };

	for ( const char* one : marks )
		if ( piece_mark ( t.tokens [ at ], one ) )
			return true;

	return false;

}

code::operand code::expressions_fold_operand ( translation& t, int32_t first, int32_t end, int32_t pack, int32_t index ) {

	if ( index >= 0 ) {

		pack_index made;

		made.symbol = pack;
		made.index = index;
		t.packs.push ( made );

	}

	t.at = first;

	operand value = expressions_unary ( t );

	if ( index >= 0 )
		t.packs.pop ( );

	if ( !expressions_is_bad ( value ) && t.at != end ) {

		read_problem ( t, t.at, "a fold expression's operand must end at its operator; put ( ) around it" );

		return expressions_bad ( );

	}

	return value;

}

code::operand code::expressions_fold ( translation& t, int32_t open, int32_t dots, int32_t close ) {

	int32_t pattern_first = 0;
	int32_t pattern_end = 0;
	int32_t init_first = -1;
	int32_t init_end = -1;
	int32_t pack = -1;
	int32_t length = 0;
	bool from_left = false;
	uint32_t mark = 0;

	if ( dots == open + 1 ) {

		from_left = true;
		mark = t.tokens [ dots + 1 ].mark;
		pattern_first = dots + 2;
		pattern_end = close;

	} else if ( dots + 1 == close ) {

		mark = t.tokens [ dots - 1 ].mark;
		pattern_first = open + 1;
		pattern_end = dots - 1;

	} else {

		mark = t.tokens [ dots - 1 ].mark;

		if ( !expressions_fold_operator ( t, dots + 1 ) || t.tokens [ dots + 1 ].mark != mark ) {

			read_problem ( t, dots + 1, "both operators of a fold expression must be the same" );
			t.at = close + 1;

			return expressions_bad ( );

		}

		if ( templates_expansion ( t, open + 1, dots, pack, length ) ) {

			pattern_first = open + 1;
			pattern_end = dots - 1;
			init_first = dots + 2;
			init_end = close;

		} else {

			from_left = true;
			pattern_first = dots + 2;
			pattern_end = close;
			init_first = open + 1;
			init_end = dots - 1;

		}

	}

	if ( mark == mark_of ( ".*" ) || mark == mark_of ( "->*" ) ) {

		read_problem ( t, dots, "folds over .* and ->* are not supported yet" );
		t.at = close + 1;

		return expressions_bad ( );

	}

	if ( !templates_expansion ( t, pattern_first, pattern_end + 1, pack, length ) ) {

		read_problem ( t, pattern_first, "a fold expression needs a parameter pack in its pattern" );
		t.at = close + 1;

		return expressions_bad ( );

	}

	stock::list < int32_t > firsts;
	stock::list < int32_t > ends;
	stock::list < int32_t > indexes;

	if ( init_first >= 0 && from_left ) {

		firsts.push ( init_first );
		ends.push ( init_end );
		indexes.push ( -1 );

	}

	for ( int32_t k = 0; k < length; k++ ) {

		firsts.push ( pattern_first );
		ends.push ( pattern_end );
		indexes.push ( k );

	}

	if ( init_first >= 0 && !from_left ) {

		firsts.push ( init_first );
		ends.push ( init_end );
		indexes.push ( -1 );

	}

	bool angle = t.in_angle;
	operand result;

	t.in_angle = false;

	if ( firsts.empty ( ) ) {

		if ( mark == mark_of ( "&&" ) || mark == mark_of ( "||" ) )
			result = convert_bool ( mark == mark_of ( "&&" ) );
		else if ( mark == mark_of ( "," ) )
			result.type = types_builtin ( type_kind::VOID );
		else
			read_problem ( t, dots, "a fold over an empty pack needs a value: write ( pack op ... op value )" );

	} else if ( mark == mark_of ( "&&" ) || mark == mark_of ( "||" ) ) {

		result = expressions_fold_logical ( t, mark == mark_of ( "&&" ), firsts, ends, indexes, pack, dots );

	} else if ( mark == mark_of ( "," ) ) {

		for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

			result = expressions_fold_operand ( t, firsts [ k ], ends [ k ], pack, indexes [ k ] );

			if ( expressions_is_bad ( result ) )
				break;

		}

	} else {

		stock::list < operand > values;

		for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

			operand one = expressions_fold_operand ( t, firsts [ k ], ends [ k ], pack, indexes [ k ] );

			if ( expressions_is_bad ( one ) ) {

				values.clear ( );

				break;

			}

			values.push ( one );

		}

		if ( !values.empty ( ) ) {

			if ( from_left ) {

				result = values [ 0 ];

				for ( int32_t k = 1; k < values.count ( ) && !expressions_is_bad ( result ); k++ )
					result = expressions_combine ( t, mark, result, values [ k ], dots );

			} else {

				result = values.back ( );

				for ( int32_t k = values.count ( ) - 2; k >= 0 && !expressions_is_bad ( result ); k-- )
					result = expressions_combine ( t, mark, values [ k ], result, dots );

			}

		}

	}

	t.in_angle = angle;
	t.at = close + 1;

	return result;

}

code::operand code::expressions_fold_logical ( translation& t, bool is_and, const stock::list < int32_t >& firsts, const stock::list < int32_t >& ends, const stock::list < int32_t >& indexes, int32_t pack, int32_t place ) {

	stock::list < int32_t > blocks;
	stock::list < int32_t > values;
	bool live = lower_live ( t );
	int32_t done = live ? lower_block ( t ) : -1;
	int32_t decided = -1;

	for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

		operand one = expressions_fold_operand ( t, firsts [ k ], ends [ k ], pack, indexes [ k ] );
		int32_t value = -1;
		int32_t known = -1;

		if ( expressions_is_bad ( one ) || !convert_condition ( t, one, place, value, known ) )
			return expressions_bad ( );

		bool last = k + 1 == firsts.count ( );

		if ( known >= 0 && ( last || ( is_and ? known == 0 : known != 0 ) ) ) {

			decided = known;

			break;

		}

		if ( known >= 0 )
			continue;

		if ( !live )
			continue;

		if ( last ) {

			blocks.push ( lower_here ( t ) );
			values.push ( value );

			break;

		}

		int32_t next = lower_block ( t );

		blocks.push ( lower_here ( t ) );
		values.push ( lower_constant ( t, ir_type::B, is_and ? 0 : 1 ) );

		if ( is_and )
			lower_branch ( t, value, next, done );
		else
			lower_branch ( t, value, done, next );

		lower_enter ( t, next );

	}

	if ( !live ) {

		if ( decided >= 0 )
			return convert_bool ( decided != 0 );

		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );

		return made;

	}

	if ( decided >= 0 ) {

		blocks.push ( lower_here ( t ) );
		values.push ( lower_constant ( t, ir_type::B, decided ) );

	}

	if ( blocks.empty ( ) )
		return convert_bool ( decided != 0 );

	lower_jump ( t, done );
	lower_enter ( t, done );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;
	made.value = lower_phi ( t, ir_type::B );

	for ( int32_t k = 0; k < blocks.count ( ); k++ )
		lower_phi_add ( t, made.value, blocks [ k ], values [ k ] );

	return made;

}

code::operand code::expressions_logical ( translation& t, bool is_and, const operand& left, int32_t least, int32_t place ) {

	int32_t value = -1;
	int32_t known = -1;

	if ( !convert_condition ( t, left, place, value, known ) )
		return expressions_bad ( );

	if ( known >= 0 ) {

		bool decided = is_and ? known == 0 : known == 1;
		bool discard = t.discard;

		t.discard = discard || decided;

		operand right = expressions_binary ( t, least );

		t.discard = discard;

		if ( decided )
			return convert_bool ( known == 1 );

		int32_t right_value = -1;
		int32_t right_known = -1;

		if ( !convert_condition ( t, right, place, right_value, right_known ) )
			return expressions_bad ( );

		if ( right_known >= 0 )
			return convert_bool ( right_known == 1 );

		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );
		made.value = right_value;
		made.condition = true;

		return made;

	}

	int32_t left_end = lower_here ( t );
	int32_t more = lower_block ( t );
	int32_t done = lower_block ( t );

	if ( is_and )
		lower_branch ( t, value, more, done );
	else
		lower_branch ( t, value, done, more );

	lower_enter ( t, more );

	operand right = expressions_binary ( t, least );
	int32_t right_value = -1;
	int32_t right_known = -1;

	if ( !convert_condition ( t, right, place, right_value, right_known ) )
		return expressions_bad ( );

	if ( right_known >= 0 )
		right_value = lower_constant ( t, ir_type::B, right_known );

	int32_t right_end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, done );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;
	made.value = lower_phi ( t, ir_type::B );
	lower_phi_add ( t, made.value, left_end, lower_constant ( t, ir_type::B, is_and ? 0 : 1 ) );
	lower_phi_add ( t, made.value, right_end, right_value );

	return made;

}

int64_t code::expressions_fold ( translation& t, ir_op op, int64_t a, int64_t b, int32_t type, int32_t place ) {

	bool wide = types_builtin_size ( types_kind ( t.types, type ) ) == 8;
	uint64_t ua = static_cast < uint64_t > ( a );
	uint64_t ub = static_cast < uint64_t > ( b );
	int32_t bits = wide ? 64 : 32;
	int64_t result = 0;

	if ( !wide ) {

		ua = static_cast < uint32_t > ( ua );
		ub = static_cast < uint32_t > ( ub );

	}

	switch ( op ) {

		case ir_op::ADD: result = static_cast < int64_t > ( ua + ub ); break;
		case ir_op::SUB: result = static_cast < int64_t > ( ua - ub ); break;
		case ir_op::MUL: result = static_cast < int64_t > ( ua * ub ); break;
		case ir_op::AND: result = static_cast < int64_t > ( ua & ub ); break;
		case ir_op::OR: result = static_cast < int64_t > ( ua | ub ); break;
		case ir_op::XOR: result = static_cast < int64_t > ( ua ^ ub ); break;
		case ir_op::SHL: result = static_cast < int64_t > ( ua << ( ub & static_cast < uint64_t > ( bits - 1 ) ) ); break;
		case ir_op::SHR_U: result = static_cast < int64_t > ( ua >> ( ub & static_cast < uint64_t > ( bits - 1 ) ) ); break;
		case ir_op::SHR_S: result = wide ? a >> ( ub & 63 ) : static_cast < int64_t > ( static_cast < int32_t > ( a ) >> ( ub & 31 ) ); break;

		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U:

			if ( ub == 0 ) {

				read_problem ( t, place, "division by zero" );

				return 0;

			}

			if ( op == ir_op::DIV_U )
				result = static_cast < int64_t > ( ua / ub );
			else if ( op == ir_op::REM_U )
				result = static_cast < int64_t > ( ua % ub );
			else if ( wide ? ( a == LATHE_INT64_LEAST && b == -1 ) : ( static_cast < int32_t > ( a ) == LATHE_INT32_LEAST && static_cast < int32_t > ( b ) == -1 ) )
				result = op == ir_op::DIV_S ? a : 0;
			else if ( op == ir_op::DIV_S )
				result = wide ? a / b : static_cast < int64_t > ( static_cast < int32_t > ( a ) / static_cast < int32_t > ( b ) );
			else
				result = wide ? a % b : static_cast < int64_t > ( static_cast < int32_t > ( a ) % static_cast < int32_t > ( b ) );

			break;

		default: break;

	}

	return convert_wrap ( t, result, type );

}

double code::expressions_fold_real ( ir_op op, double a, double b, bool single ) {

	if ( single ) {

		float x = static_cast < float > ( a );
		float y = static_cast < float > ( b );
		float r = 0.0f;

		switch ( op ) {

			case ir_op::FADD: r = x + y; break;
			case ir_op::FSUB: r = x - y; break;
			case ir_op::FMUL: r = x * y; break;
			case ir_op::FDIV: r = x / y; break;
			default: break;

		}

		return static_cast < double > ( r );

	}

	switch ( op ) {

		case ir_op::FADD: return a + b;
		case ir_op::FSUB: return a - b;
		case ir_op::FMUL: return a * b;
		case ir_op::FDIV: return a / b;
		default: return 0.0;

	}

}

code::operand code::expressions_arithmetic ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	operand left = convert_value ( t, given_left );
	operand right = convert_value ( t, given_right );
	bool left_pointer = types_is_pointer ( t.types, left.type );
	bool right_pointer = types_is_pointer ( t.types, right.type );
	bool plus = mark == mark_of ( "+" );
	bool minus = mark == mark_of ( "-" );

	if ( ( left_pointer || right_pointer ) && ( plus || minus ) ) {

		if ( left_pointer && right_pointer ) {

			if ( !minus || !convert_same_unqualified ( t, types_at ( t.types, left.type ).base, types_at ( t.types, right.type ).base ) ) {

				read_problem ( t, place, "two pointers can only be subtracted, and only with the same type" );

				return expressions_bad ( );

			}

			int64_t size = scopes_size ( t, types_at ( t.types, left.type ).base );
			int32_t difference = lower_add ( t, ir_op::SUB, ir_type::I64, convert_materialize ( t, left ), convert_materialize ( t, right ) );
			operand made;

			made.kind = operand_kind::VALUE;
			made.type = types_builtin ( type_kind::LLONG );
			made.value = size > 1 ? lower_add ( t, ir_op::DIV_S, ir_type::I64, difference, lower_constant ( t, ir_type::I64, size ) ) : difference;

			return made;

		}

		operand pointer = left_pointer ? left : right;
		operand offset = left_pointer ? right : left;

		if ( !types_is_integer ( t.types, offset.type ) && types_kind ( t.types, offset.type ) != type_kind::ENUM ) {

			read_problem ( t, place, "a pointer moves only by an integer" );

			return expressions_bad ( );

		}

		if ( minus && !left_pointer ) {

			read_problem ( t, place, "an integer minus a pointer has no meaning" );

			return expressions_bad ( );

		}

		int32_t pointee = types_at ( t.types, pointer.type ).base;
		int64_t size = scopes_size ( t, pointee );

		if ( size <= 0 ) {

			read_problem ( t, place, "this pointer's type has no size to step by" );

			return expressions_bad ( );

		}

		operand wide = convert_arithmetic ( t, offset, types_builtin ( type_kind::LLONG ) );

		if ( pointer.kind == operand_kind::CONSTANT && wide.kind == operand_kind::CONSTANT ) {

			operand made = pointer;

			made.number = pointer.number + ( minus ? -wide.number : wide.number ) * size;
			made.lvalue = false;

			return made;

		}

		int32_t step = wide.kind == operand_kind::CONSTANT ? lower_constant ( t, ir_type::I64, wide.number * size ) : size == 1 ? wide.value : lower_add ( t, ir_op::MUL, ir_type::I64, wide.value, lower_constant ( t, ir_type::I64, size ) );
		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_unqualified ( t.types, pointer.type );
		made.value = lower_add ( t, minus ? ir_op::SUB : ir_op::ADD, ir_type::I64, convert_materialize ( t, pointer ), step );

		return made;

	}

	bool left_ok = types_is_arithmetic ( t.types, left.type ) || ( types_kind ( t.types, left.type ) == type_kind::ENUM && !t.enums [ types_at ( t.types, left.type ).entity ].scoped );
	bool right_ok = types_is_arithmetic ( t.types, right.type ) || ( types_kind ( t.types, right.type ) == type_kind::ENUM && !t.enums [ types_at ( t.types, right.type ).entity ].scoped );

	if ( !left_ok || !right_ok ) {

		stock::writer message;

		message.add ( "the operator " );
		expressions_mark_text ( mark, message );
		message.add ( " does not take " );
		scopes_write_type ( t, left_ok ? right.type : left.type, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	bool shift = mark == mark_of ( "<<" ) || mark == mark_of ( ">>" );
	int32_t common = shift ? convert_promote ( t, left.type ) : convert_common ( t, left.type, right.type );
	bool floating = types_is_floating ( t.types, common );
	bool is_signed = types_is_signed ( t.types, common );
	ir_op op = ir_op::NOP;

	if ( plus ) op = floating ? ir_op::FADD : ir_op::ADD;
	else if ( minus ) op = floating ? ir_op::FSUB : ir_op::SUB;
	else if ( mark == mark_of ( "*" ) ) op = floating ? ir_op::FMUL : ir_op::MUL;
	else if ( mark == mark_of ( "/" ) ) op = floating ? ir_op::FDIV : is_signed ? ir_op::DIV_S : ir_op::DIV_U;
	else if ( mark == mark_of ( "%" ) ) op = is_signed ? ir_op::REM_S : ir_op::REM_U;
	else if ( mark == mark_of ( "&" ) ) op = ir_op::AND;
	else if ( mark == mark_of ( "|" ) ) op = ir_op::OR;
	else if ( mark == mark_of ( "^" ) ) op = ir_op::XOR;
	else if ( mark == mark_of ( "<<" ) ) op = ir_op::SHL;
	else if ( mark == mark_of ( ">>" ) ) op = is_signed ? ir_op::SHR_S : ir_op::SHR_U;

	if ( floating && ( op == ir_op::REM_S || op == ir_op::REM_U || op == ir_op::AND || op == ir_op::OR || op == ir_op::XOR || op == ir_op::SHL || op == ir_op::SHR_S || op == ir_op::SHR_U ) ) {

		read_problem ( t, place, "this operator needs integers, not floating numbers" );

		return expressions_bad ( );

	}

	operand a = convert_arithmetic ( t, left, common );
	operand b = convert_arithmetic ( t, right, shift ? convert_promote ( t, right.type ) : common );

	if ( shift && b.kind != operand_kind::CONSTANT && lower_type ( t, b.type ) != lower_type ( t, common ) )
		b = convert_arithmetic ( t, b, common );

	if ( a.kind == operand_kind::CONSTANT && b.kind == operand_kind::CONSTANT ) {

		if ( floating )
			return convert_real ( common, expressions_fold_real ( op, a.real, b.real, types_kind ( t.types, common ) == type_kind::FLOAT ) );

		return convert_constant ( common, expressions_fold ( t, op, a.number, b.number, common, place ) );

	}

	if ( !floating && ( op == ir_op::DIV_S || op == ir_op::DIV_U || op == ir_op::REM_S || op == ir_op::REM_U ) && b.kind == operand_kind::CONSTANT && b.number == 0 )
		read_problem ( t, place, "division by zero" );

	operand made;
	ir_type type = lower_type ( t, common );

	made.kind = operand_kind::VALUE;
	made.type = common;
	made.value = lower_add ( t, op, type, convert_materialize ( t, a ), shift ? convert_materialize ( t, convert_arithmetic ( t, b, common ) ) : convert_materialize ( t, b ) );

	return made;

}

code::operand code::expressions_compare ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	operand left = convert_value ( t, given_left );
	operand right = convert_value ( t, given_right );
	bool left_pointer = types_is_pointer ( t.types, left.type ) || types_kind ( t.types, left.type ) == type_kind::NULLPTR;
	bool right_pointer = types_is_pointer ( t.types, right.type ) || types_kind ( t.types, right.type ) == type_kind::NULLPTR;
	int32_t common = 0;
	bool floating = false;
	bool is_signed = false;

	if ( left_pointer || right_pointer ) {

		if ( !( left_pointer || convert_is_null ( t, left ) ) || !( right_pointer || convert_is_null ( t, right ) ) ) {

			read_problem ( t, place, "a pointer compares only with a pointer or null" );

			return expressions_bad ( );

		}

		common = types_builtin ( type_kind::ULLONG );

	} else {

		bool left_ok = types_is_arithmetic ( t.types, left.type ) || types_kind ( t.types, left.type ) == type_kind::ENUM;
		bool right_ok = types_is_arithmetic ( t.types, right.type ) || types_kind ( t.types, right.type ) == type_kind::ENUM;

		if ( !left_ok || !right_ok ) {

			stock::writer message;

			message.add ( "cannot compare " );
			scopes_write_type ( t, left.type, message );
			message.add ( " with " );
			scopes_write_type ( t, right.type, message );
			read_problem ( t, place, message );

			return expressions_bad ( );

		}

		if ( types_kind ( t.types, left.type ) == type_kind::ENUM && types_kind ( t.types, right.type ) == type_kind::ENUM && convert_same_unqualified ( t, left.type, right.type ) ) {

			const type_entry& one = types_at ( t.types, left.type );

			common = convert_promote ( t, t.enums [ one.entity ].underlying );

		} else {

			common = convert_common ( t, left.type, right.type );

		}

		floating = types_is_floating ( t.types, common );
		is_signed = types_is_signed ( t.types, common );

	}

	ir_op op = ir_op::NOP;

	if ( mark == mark_of ( "==" ) ) op = floating ? ir_op::FEQ : ir_op::EQ;
	else if ( mark == mark_of ( "!=" ) ) op = floating ? ir_op::FNE : ir_op::NE;
	else if ( mark == mark_of ( "<" ) ) op = floating ? ir_op::FLT : is_signed ? ir_op::LT_S : ir_op::LT_U;
	else if ( mark == mark_of ( "<=" ) ) op = floating ? ir_op::FLE : is_signed ? ir_op::LE_S : ir_op::LE_U;
	else if ( mark == mark_of ( ">" ) ) op = floating ? ir_op::FGT : is_signed ? ir_op::GT_S : ir_op::GT_U;
	else if ( mark == mark_of ( ">=" ) ) op = floating ? ir_op::FGE : is_signed ? ir_op::GE_S : ir_op::GE_U;

	operand a = left;
	operand b = right;

	if ( !left_pointer && !right_pointer ) {

		a = convert_arithmetic ( t, left, common );
		b = convert_arithmetic ( t, right, common );

	}

	if ( a.kind == operand_kind::CONSTANT && b.kind == operand_kind::CONSTANT && a.global < 0 && b.global < 0 ) {

		bool truth = false;

		if ( floating ) {

			double x = a.real;
			double y = b.real;

			switch ( op ) {

				case ir_op::FEQ: truth = x == y; break;
				case ir_op::FNE: truth = x != y; break;
				case ir_op::FLT: truth = x < y; break;
				case ir_op::FLE: truth = x <= y; break;
				case ir_op::FGT: truth = x > y; break;
				default: truth = x >= y; break;

			}

		} else {

			int64_t x = a.number;
			int64_t y = b.number;
			uint64_t ux = static_cast < uint64_t > ( x );
			uint64_t uy = static_cast < uint64_t > ( y );

			if ( types_builtin_size ( types_kind ( t.types, common ) ) == 4 && !is_signed ) {

				ux = static_cast < uint32_t > ( ux );
				uy = static_cast < uint32_t > ( uy );

			}

			switch ( op ) {

				case ir_op::EQ: truth = ux == uy; break;
				case ir_op::NE: truth = ux != uy; break;
				case ir_op::LT_S: truth = x < y; break;
				case ir_op::LE_S: truth = x <= y; break;
				case ir_op::GT_S: truth = x > y; break;
				case ir_op::GE_S: truth = x >= y; break;
				case ir_op::LT_U: truth = ux < uy; break;
				case ir_op::LE_U: truth = ux <= uy; break;
				case ir_op::GT_U: truth = ux > uy; break;
				default: truth = ux >= uy; break;

			}

		}

		return convert_bool ( truth );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;

	int32_t x = convert_materialize ( t, a );
	int32_t y = convert_materialize ( t, b );

	if ( left_pointer || right_pointer ) {

		if ( a.kind == operand_kind::CONSTANT && a.global < 0 )
			x = lower_constant ( t, ir_type::I64, a.number );

		if ( b.kind == operand_kind::CONSTANT && b.global < 0 )
			y = lower_constant ( t, ir_type::I64, b.number );

	}

	made.value = lower_add ( t, op, ir_type::B, x, y );

	return made;

}

bool code::expressions_store ( translation& t, int32_t address, int32_t type, const operand& value, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );

	if ( types_is_record ( t.types, plain ) || types_kind ( t.types, plain ) == type_kind::ARRAY ) {

		if ( !convert_same_unqualified ( t, value.type, plain ) ) {

			stock::writer message;

			message.add ( "cannot copy " );
			scopes_write_type ( t, value.type, message );
			message.add ( " into " );
			scopes_write_type ( t, plain, message );
			read_problem ( t, place, message );

			return false;

		}

		lower_copy ( t, address, convert_address ( t, value ).value, scopes_size ( t, plain ) );

		return true;

	}

	operand converted = convert_to ( t, value, plain, place, false );

	if ( expressions_is_bad ( converted ) )
		return false;

	lower_store ( t, address, convert_materialize ( t, converted ) );

	return true;

}

code::operand code::expressions_assign ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place ) {

	if ( expressions_is_bad ( left ) || expressions_is_bad ( right ) )
		return expressions_bad ( );

	if ( types_is_record ( t.types, left.type ) && mark != mark_of ( "=" ) ) {

		operand pair [ 2 ] = { left, right };
		bool found = false;
		operand overloaded = expressions_overloaded ( t, mark, pair, 2, place, found );

		if ( found )
			return overloaded;

	}

	if ( left.kind != operand_kind::ADDRESS || !left.lvalue ) {

		read_problem ( t, place, "the left side cannot be assigned to" );

		return expressions_bad ( );

	}

	if ( types_is_const ( t.types, left.type ) ) {

		read_problem ( t, place, "cannot assign to a const value" );

		return expressions_bad ( );

	}

	if ( mark == mark_of ( "=" ) ) {

		if ( types_is_record ( t.types, left.type ) && convert_same_unqualified ( t, left.type, right.type ) && initialize_assign_nontrivial ( t, left.type ) )
			initialize_assign ( t, left, right, left.type, place );
		else
			expressions_store ( t, left.value, left.type, right, place );

		return left;

	}

	uint32_t base = mark & 0x0000FFFFu;

	if ( mark == mark_of ( "<<=" ) )
		base = mark_of ( "<<" );
	else if ( mark == mark_of ( ">>=" ) )
		base = mark_of ( ">>" );
	else
		base = mark & 0xFFu;

	operand current = convert_value ( t, left );
	operand result = expressions_arithmetic ( t, base, current, right, place );

	if ( expressions_is_bad ( result ) )
		return result;

	operand converted = convert_to ( t, result, types_unqualified ( t.types, left.type ), place, true );

	lower_store ( t, left.value, convert_materialize ( t, converted ) );

	return left;

}

code::operand code::expressions_increment ( translation& t, const operand& target, bool up, bool post, int32_t place ) {

	if ( types_is_record ( t.types, target.type ) ) {

		if ( post ) {

			int32_t record_index = types_at ( t.types, types_unqualified ( t.types, target.type ) ).entity;
			int32_t name = names_intern ( t.names, up ? "operator++" : "operator--" );
			int32_t member = scopes_find_here ( t, t.records [ record_index ].members, name );
			int32_t free = scopes_find ( t, t.current, name );
			bool postfix = free >= 0;

			for ( int32_t walk = member; walk >= 0 && !postfix; walk = t.symbols [ walk ].next )
				if ( t.symbols [ walk ].name == name && ( t.symbols [ walk ].kind == symbol_kind::TEMPLATE || ( t.symbols [ walk ].kind == symbol_kind::FUNCTION && types_at ( t.types, t.functions [ t.symbols [ walk ].entity ].type ).count == 1 ) ) )
					postfix = true;

			if ( member >= 0 && !postfix ) {

				read_problem ( t, place, up ? "this class has no postfix ++ operator: x++ calls operator++ ( int ), and the class has only the prefix form; add operator++ ( int ) or write ++x" : "this class has no postfix -- operator: x-- calls operator-- ( int ), and the class has only the prefix form; add operator-- ( int ) or write --x" );

				return expressions_bad ( );

			}

			operand operands [ 2 ] = { target, convert_constant ( types_builtin ( type_kind::INT ), 0 ) };
			bool found = false;
			operand made = expressions_overloaded ( t, up ? mark_of ( "++" ) : mark_of ( "--" ), operands, 2, place, found );

			if ( !found )
				read_problem ( t, place, "this class has no postfix ++ or -- operator, one that takes an int" );

			return made;

		}

		bool found = false;
		operand made = expressions_overloaded ( t, up ? mark_of ( "++" ) : mark_of ( "--" ), &target, 1, place, found );

		if ( !found )
			read_problem ( t, place, "this class has no ++ or -- operator" );

		return made;

	}

	if ( target.kind != operand_kind::ADDRESS || !target.lvalue || types_is_const ( t.types, target.type ) ) {

		read_problem ( t, place, "++ and -- need a value that can change" );

		return expressions_bad ( );

	}

	operand old = convert_value ( t, target );
	operand one = convert_constant ( types_builtin ( type_kind::INT ), 1 );
	operand next = expressions_arithmetic ( t, up ? mark_of ( "+" ) : mark_of ( "-" ), old, one, place );

	if ( expressions_is_bad ( next ) )
		return next;

	operand converted = convert_to ( t, next, types_unqualified ( t.types, target.type ), place, true );

	lower_store ( t, target.value, convert_materialize ( t, converted ) );

	return post ? old : target;

}

code::operand code::expressions_converted ( translation& t, const operand& value, int32_t place ) {

	const type_entry& one = types_at ( t.types, types_unqualified ( t.types, value.type ) );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || t.user_conversions > 0 || expressions_is_bad ( value ) )
		return value;

	int32_t record_index = one.entity;
	int32_t chosen = convert_find_conversion ( t, record_index, types_builtin ( type_kind::INT ), false );

	if ( chosen < 0 )
		chosen = convert_find_conversion ( t, record_index, types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_CONST ) ), false );

	if ( chosen < 0 )
		return value;

	return convert_call_conversion ( t, value, chosen, place );

}

code::operand code::expressions_unary_operation ( translation& t, uint32_t mark, const operand& given, int32_t place ) {

	if ( types_is_record ( t.types, given.type ) ) {

		bool found = false;
		operand made = expressions_overloaded ( t, mark, &given, 1, place, found );

		if ( found )
			return made;

		if ( mark == mark_of ( "!" ) ) {

			int32_t value = -1;
			int32_t known = -1;

			if ( !convert_condition ( t, given, place, value, known ) )
				return expressions_bad ( );

			return expressions_unary_operation ( t, mark, convert_from_condition ( t, value, known ), place );

		}

		operand converted = expressions_converted ( t, given, place );

		if ( !types_is_record ( t.types, converted.type ) && !expressions_is_bad ( converted ) )
			return expressions_unary_operation ( t, mark, converted, place );

		read_problem ( t, place, "this class has no such operator" );

		return expressions_bad ( );

	}

	operand value = convert_value ( t, given );

	if ( mark == mark_of ( "!" ) ) {

		int32_t condition = -1;
		int32_t known = -1;

		if ( !convert_condition ( t, value, place, condition, known ) )
			return expressions_bad ( );

		if ( known >= 0 )
			return convert_bool ( known == 0 );

		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );
		made.condition = true;
		made.value = lower_add ( t, ir_op::EQ, ir_type::B, lower_add ( t, ir_op::EXTEND_U, ir_type::I32, condition ), lower_constant ( t, ir_type::I32, 0 ) );

		return made;

	}

	if ( !types_is_arithmetic ( t.types, value.type ) && !( types_kind ( t.types, value.type ) == type_kind::ENUM && mark != mark_of ( "-" ) ) ) {

		read_problem ( t, place, "this operator needs a number" );

		return expressions_bad ( );

	}

	int32_t type = types_is_floating ( t.types, value.type ) ? types_unqualified ( t.types, value.type ) : convert_promote ( t, value.type );
	operand promoted = convert_arithmetic ( t, value, type );

	if ( mark == mark_of ( "+" ) )
		return promoted;

	bool floating = types_is_floating ( t.types, type );

	if ( mark == mark_of ( "~" ) && floating ) {

		read_problem ( t, place, "~ needs an integer" );

		return expressions_bad ( );

	}

	if ( promoted.kind == operand_kind::CONSTANT ) {

		if ( floating )
			return convert_real ( type, -promoted.real );

		if ( mark == mark_of ( "-" ) )
			return convert_constant ( type, convert_wrap ( t, static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( promoted.number ) ), type ) );

		return convert_constant ( type, convert_wrap ( t, ~promoted.number, type ) );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = lower_add ( t, floating ? ir_op::FNEG : mark == mark_of ( "-" ) ? ir_op::NEG : ir_op::NOT, lower_type ( t, type ), promoted.value );

	return made;

}

code::operand code::expressions_unary ( translation& t ) {

	if ( !read_step ( t ) )
		return expressions_bad ( );

	int32_t place = t.at;
	const piece& one = read_peek ( t );

	if ( one.kind == token_kind::MARK ) {

		if ( piece_mark ( one, "::" ) && ( read_is ( t, KEYWORD_NEW, 1 ) || read_is ( t, KEYWORD_DELETE, 1 ) ) ) {

			t.at++;

			return read_is ( t, KEYWORD_NEW ) ? dynamic_new ( t, true, place ) : dynamic_delete ( t, true, place );

		}

		if ( piece_mark ( one, "++" ) || piece_mark ( one, "--" ) ) {

			t.at++;

			operand target = expressions_unary ( t );

			return expressions_increment ( t, target, piece_mark ( one, "++" ), false, place );

		}

		if ( piece_mark ( one, "*" ) ) {

			t.at++;

			return expressions_dereference ( t, expressions_unary ( t ), place );

		}

		if ( piece_mark ( one, "&" ) ) {

			t.at++;

			return expressions_address_of ( t, expressions_unary ( t ), place );

		}

		if ( piece_mark ( one, "-" ) || piece_mark ( one, "+" ) || piece_mark ( one, "!" ) || piece_mark ( one, "~" ) ) {

			uint32_t mark = one.mark;

			t.at++;

			return expressions_unary_operation ( t, mark, expressions_unary ( t ), place );

		}

		if ( piece_mark ( one, "(" ) ) {

			int32_t start = t.at;

			t.at++;

			if ( qualify_starts_type ( t ) ) {

				int32_t type = declarations_type_id ( t );

				if ( type != 0 && read_mark ( t, ")" ) ) {

					t.at++;

					if ( read_mark ( t, "{" ) ) {

						t.at = start;

					} else {

						operand value = expressions_unary ( t );

						return expressions_cast ( t, type, value, place, EXPRESSIONS_STYLE_C );

					}

				}

			}

			t.at = start;

		}

	}

	if ( one.kind == token_kind::NAME ) {

		if ( one.name == KEYWORD_SIZEOF || one.name == KEYWORD_ALIGNOF )
			return expressions_sizeof ( t );

		if ( one.name == KEYWORD_NEW )
			return dynamic_new ( t, false, place );

		if ( one.name == KEYWORD_DELETE )
			return dynamic_delete ( t, false, place );

		if ( one.name == KEYWORD_CO_AWAIT ) {

			read_problem ( t, place, "coroutines are not supported yet" );

			return expressions_bad ( );

		}

	}

	operand base = expressions_primary ( t );

	return expressions_postfix ( t, base );

}

code::operand code::expressions_postfix ( translation& t, operand base ) {

	for ( ;; ) {

		if ( expressions_is_bad ( base ) || !read_step ( t ) )
			return base;

		int32_t place = t.at;

		if ( read_mark ( t, "(" ) ) {

			stock::list < operand > arguments;

			if ( base.kind == operand_kind::TYPE ) {

				base = expressions_functional_cast ( t, base.type, place );

				continue;

			}

			if ( !expressions_arguments ( t, arguments ) )
				return expressions_bad ( );

			base = calls_invoke ( t, base, arguments, place );

			continue;

		}

		if ( read_mark ( t, "{" ) && base.kind == operand_kind::TYPE ) {

			base = expressions_functional_cast ( t, base.type, place );

			continue;

		}

		if ( read_mark ( t, "[" ) && !read_mark ( t, "[", 1 ) ) {

			t.at++;

			bool angle = t.in_angle;

			t.in_angle = false;

			operand index = expressions_parse ( t );

			t.in_angle = angle;
			read_expect ( t, "]" );

			if ( types_is_record ( t.types, base.type ) ) {

				operand pair [ 2 ] = { base, index };
				bool found = false;

				base = expressions_overloaded ( t, mark_of ( "[]" ), pair, 2, place, found );

				if ( !found ) {

					read_problem ( t, place, "this class has no [ ] operator" );

					return expressions_bad ( );

				}

				continue;

			}

			base = expressions_index ( t, base, index, place );

			continue;

		}

		if ( read_mark ( t, "." ) || read_mark ( t, "->" ) ) {

			bool arrow = read_mark ( t, "->" );

			t.at++;
			base = expressions_member ( t, base, arrow, place );

			continue;

		}

		if ( read_mark ( t, "++" ) || read_mark ( t, "--" ) ) {

			bool up = read_mark ( t, "++" );

			t.at++;
			base = expressions_increment ( t, base, up, true, place );

			continue;

		}

		return base;

	}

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

bool code::expressions_expand ( translation& t, int32_t start, int32_t end, stock::list < operand >& out ) {

	int32_t pack = -1;
	int32_t length = 0;

	if ( !templates_expansion ( t, start, end, pack, length ) ) {

		read_problem ( t, start, "... must follow a pattern that names a parameter pack" );

		return false;

	}

	for ( int32_t k = 0; k < length; k++ ) {

		pack_index index;

		index.symbol = pack;
		index.index = k;
		t.packs.push ( index );
		t.at = start;

		operand one = expressions_assignment ( t );

		t.packs.pop ( );

		if ( expressions_is_bad ( one ) )
			return false;

		if ( t.at != end - 1 ) {

			read_problem ( t, t.at, "expected ... after the pattern" );

			return false;

		}

		out.push ( one );

	}

	return true;

}

code::operand code::expressions_primary ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );

	switch ( one.kind ) {

		case token_kind::NUMBER: return expressions_number ( t );
		case token_kind::CHARACTER: return expressions_character ( t );
		case token_kind::STRING: return expressions_string ( t );
		default: break;

	}

	if ( piece_mark ( one, "(" ) ) {

		bool angle = t.in_angle;
		int32_t close = read_close_of ( t, t.at );

		for ( int32_t i = t.at + 1, depth = 0; i < close; i++ ) {

			const piece& inside = t.tokens [ i ];

			if ( piece_mark ( inside, "(" ) || piece_mark ( inside, "[" ) || piece_mark ( inside, "{" ) )
				depth++;
			else if ( piece_mark ( inside, ")" ) || piece_mark ( inside, "]" ) || piece_mark ( inside, "}" ) )
				depth--;
			else if ( depth == 0 && piece_mark ( inside, "..." ) && ( ( i == t.at + 1 && expressions_fold_operator ( t, i + 1 ) ) || ( i > t.at + 1 && expressions_fold_operator ( t, i - 1 ) ) ) )
				return expressions_fold ( t, t.at, i, close );

		}

		t.at++;
		t.in_angle = false;

		operand inner = expressions_parse ( t );

		t.in_angle = angle;
		read_expect ( t, ")" );

		return inner;

	}

	if ( piece_mark ( one, "[" ) )
		return expressions_lambda ( t );

	if ( one.kind == token_kind::NAME && one.name >= 0 && one.name < KEYWORD_FINAL ) {

		switch ( one.name ) {

			case KEYWORD_TRUE: t.at++; return convert_bool ( true );
			case KEYWORD_FALSE: t.at++; return convert_bool ( false );
			case KEYWORD_NULLPTR: t.at++; return convert_constant ( types_builtin ( type_kind::NULLPTR ), 0 );
			case KEYWORD_THIS: t.at++; return expressions_this ( t, place );
			case KEYWORD_STATIC_CAST: return expressions_named_cast ( t, EXPRESSIONS_STATIC );
			case KEYWORD_REINTERPRET_CAST: return expressions_named_cast ( t, EXPRESSIONS_REINTERPRET );
			case KEYWORD_CONST_CAST: return expressions_named_cast ( t, EXPRESSIONS_CONST );
			case KEYWORD_REQUIRES: return concepts_requires ( t );

			case KEYWORD_DYNAMIC_CAST: return rtti_dynamic_cast ( t );
			case KEYWORD_TYPEID: return rtti_typeid ( t );

			case KEYWORD_OFFSETOF:
			case KEYWORD_SQRTF:
			case KEYWORD_SQRT:
			case KEYWORD_EXPECT:
			case KEYWORD_UNREACHABLE:
			case KEYWORD_TRAP:
			case KEYWORD_TRIVIALLY_COPYABLE:
			case KEYWORD_TRIVIALLY_DESTRUCTIBLE:
			case KEYWORD_MUL_OVERFLOW:
			case KEYWORD_ADD_OVERFLOW:
			case KEYWORD_SUB_OVERFLOW:
			case KEYWORD_BIT_CAST:
			case KEYWORD_FASTFAIL:

				return expressions_builtin ( t );

			case KEYWORD_OPERATOR:

				break;

			default: {

				if ( !qualify_starts_type ( t ) )
					break;

				specifiers given;

				if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

					read_problem ( t, place, "expected an expression" );

					return expressions_bad ( );

				}

				operand made;

				made.kind = operand_kind::TYPE;
				made.type = given.type;
				made.place = place;

				return made;

			}

		}

	}

	if ( one.kind == token_kind::NAME || piece_mark ( one, "::" ) ) {

		resolved found;

		if ( !qualify_parse ( t, found, false ) )
			return expressions_bad ( );

		return expressions_resolved ( t, found );

	}

	if ( one.kind == token_kind::END )
		read_problem ( t, place, "expected an expression before the end of the file" );
	else {

		stock::writer message;

		message.add ( "expected an expression before " ).add ( one.letters, one.size );
		read_problem ( t, place, message );

	}

	return expressions_bad ( );

}

code::operand code::expressions_resolved ( translation& t, resolved& found ) {

	operand made;

	made.place = found.place;

	switch ( found.kind ) {

		case symbol_kind::NONE: {

			stock::writer message;

			message.add ( names_letters ( t.names, found.name ) ).add ( " is not declared" );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

		case symbol_kind::VARIABLE:

			return expressions_variable ( t, t.symbols [ found.symbol ].entity, found.place );

		case symbol_kind::FUNCTION:
		case symbol_kind::TEMPLATE: {

			made.kind = operand_kind::OVERLOADS;
			made.symbol = found.symbol;
			made.type = types_builtin ( type_kind::VOID );
			made.condition = found.qualified;

			if ( found.has_arguments ) {

				made.explicit_first = types_store_arguments ( t.types, found.arguments.data ( ), found.arguments.count ( ) );
				made.explicit_count = found.arguments.count ( );

			}

			int32_t owner = t.symbols [ found.symbol ].scope;
			int32_t this_value = -1;
			int32_t this_type = 0;

			if ( owner >= 0 && t.scopes [ owner ].kind == scope_kind::RECORD && t.emit >= 0 && t.emissions [ t.emit ].closure_record != t.scopes [ owner ].entity && expressions_current_this ( t, found.place, this_value, this_type ) ) {

				int32_t record_type = types_at ( t.types, this_type ).base;
				int32_t inside = types_at ( t.types, types_unqualified ( t.types, record_type ) ).entity;

				if ( inside == t.scopes [ owner ].entity || ( inside >= 0 && scopes_is_base ( t, inside, t.scopes [ owner ].entity ) ) ) {

					made.object = this_value;
					made.object_type = record_type;

				}

			}

			return made;

		}

		case symbol_kind::FIELD: {

			operand self = expressions_this ( t, found.place );

			if ( expressions_is_bad ( self ) )
				return self;

			operand object = expressions_dereference ( t, self, found.place );
			int32_t here = types_at ( t.types, types_unqualified ( t.types, object.type ) ).entity;
			int32_t owner = t.fields [ t.symbols [ found.symbol ].entity ].record;

			if ( here != owner && !( here >= 0 && owner >= 0 && scopes_is_base ( t, here, owner ) ) ) {

				read_problem ( t, found.place, "this field belongs to another class" );

				return expressions_bad ( );

			}

			return expressions_field ( t, object, t.symbols [ found.symbol ].entity, found.place );

		}

		case symbol_kind::ENUMERATOR:
		case symbol_kind::VALUE:

			made = convert_constant ( found.type, found.value );
			made.place = found.place;

			return made;

		case symbol_kind::TYPE:

			made.kind = operand_kind::TYPE;
			made.type = found.type;

			return made;

		case symbol_kind::PACK:
		case symbol_kind::PARAMETER_PACK: {

			if ( found.kind == symbol_kind::PARAMETER_PACK && found.pack_element >= 0 )
				return expressions_variable ( t, t.pack_variables [ t.symbols [ found.symbol ].first + found.pack_element ], found.place );

			stock::writer message;

			message.add ( "the parameter pack " ).add ( names_letters ( t.names, found.name ) ).add ( " must be expanded with ..." );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

		default: {

			stock::writer message;

			message.add ( names_letters ( t.names, found.name ) ).add ( " is not a value" );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

	}

}

code::operand code::expressions_variable ( translation& t, int32_t index, int32_t place ) {

	variable one = t.variables [ index ];
	operand made;

	made.place = place;

	if ( one.storage == storage_kind::GLOBAL ) {

		if ( one.known ) {

			made = convert_constant ( types_unqualified ( t.types, one.type ), one.number );
			made.place = place;

			return made;

		}

		made.kind = operand_kind::ADDRESS;
		made.lvalue = true;
		made.type = one.type;

		if ( one.symbol >= 0 && t.module.symbols [ one.symbol ].kind == ir_symbol_kind::THREAD ) {

			made.value = lower_thread_address ( t, one.symbol, statics_thread_support ( t ) );

			return made;

		}

		made.global = one.symbol;
		made.value = lower_symbol ( t, one.symbol );

		return made;

	}

	if ( one.storage == storage_kind::CAPTURE ) {

		if ( t.emit < 0 || one.emission != t.emit || t.emissions [ t.emit ].this_value < 0 ) {

			read_problem ( t, place, "this captured value is used outside its lambda" );

			return expressions_bad ( );

		}

		int32_t address = lower_offset ( t, t.emissions [ t.emit ].this_value, one.number );

		made.kind = operand_kind::ADDRESS;
		made.lvalue = true;

		if ( one.reference ) {

			made.type = types_referred ( t.types, one.type );
			made.value = lower_load ( t, ir_type::I64, address );

		} else {

			made.type = one.type;
			made.value = address;

		}

		return made;

	}

	if ( one.emission != t.emit ) {

		if ( t.emit < 0 ) {

			read_problem ( t, place, "a local variable is used outside its function" );

			return expressions_bad ( );

		}

		emission& here = t.emissions [ t.emit ];

		if ( here.closure_record < 0 || here.capture_default == 0 ) {

			stock::writer message;

			message.add ( "the lambda does not capture " ).add ( names_letters ( t.names, one.name ) ).add ( "; name it in [ ] or use [ & ]" );
			read_problem ( t, place, message );

			return expressions_bad ( );

		}

		if ( one.emission != here.outer ) {

			read_problem ( t, place, "a lambda inside a lambda cannot reach this far yet" );

			return expressions_bad ( );

		}

		bool by_reference = here.capture_default == 1 || one.reference;
		int32_t referred = types_referred ( t.types, one.type );
		int32_t field_type = by_reference ? types_pointer ( t.types, referred ) : types_unqualified ( t.types, referred );
		int32_t field_index = expressions_closure_field ( t, here.closure_record, one.name, field_type, place );
		int32_t made_variable = t.variables.count ( );
		variable& captured = t.variables.emplace ( );

		captured.name = one.name;
		captured.type = by_reference ? types_reference ( t.types, referred ) : types_qualified ( t.types, referred, TYPES_CONST );
		captured.storage = storage_kind::CAPTURE;
		captured.emission = t.emit;
		captured.reference = by_reference;
		captured.number = t.fields [ field_index ].offset;
		captured.place = place;

		int32_t declared = scopes_declare ( t, t.emissions [ t.emit ].closure_scope, one.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = made_variable;
		t.symbols [ declared ].type = captured.type;
		t.emissions [ t.emit ].captured.push ( index );
		t.emissions [ t.emit ].captured.push ( field_index );
		t.emissions [ t.emit ].captured.push ( by_reference ? 1 : 0 );

		return expressions_variable ( t, made_variable, place );

	}

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;

	if ( one.reference ) {

		made.type = types_referred ( t.types, one.type );
		made.value = lower_load ( t, ir_type::I64, one.address );

	} else {

		made.type = one.type;
		made.value = one.address;

	}

	return made;

}

int32_t code::expressions_closure_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );
	int32_t align = scopes_align ( t, type );
	int64_t offset = ( t.records [ record_index ].size + align - 1 ) / align * align;
	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = name;
	made.type = type;
	made.record = record_index;
	made.offset = offset;
	made.place = place;
	t.records [ record_index ].fields.push ( index );
	t.records [ record_index ].size = offset + ( size > 0 ? size : 0 );

	if ( align > t.records [ record_index ].align )
		t.records [ record_index ].align = align;

	return index;

}

bool code::expressions_current_this ( translation& t, int32_t place, int32_t& value, int32_t& type ) {

	value = -1;
	type = 0;

	if ( t.emit < 0 )
		return false;

	if ( t.emissions [ t.emit ].closure_record < 0 ) {

		value = t.emissions [ t.emit ].this_value;
		type = t.emissions [ t.emit ].this_type;

		return value >= 0;

	}

	if ( t.emissions [ t.emit ].this_field < 0 ) {

		const emission& here = t.emissions [ t.emit ];

		if ( here.outer < 0 || here.capture_default == 0 || t.emissions [ here.outer ].this_value < 0 || t.emissions [ here.outer ].closure_record >= 0 )
			return false;

		int32_t outer_type = t.emissions [ here.outer ].this_type;
		int32_t field_index = expressions_closure_field ( t, here.closure_record, names_intern ( t.names, "(this)" ), outer_type, place );

		t.emissions [ t.emit ].this_field = t.fields [ field_index ].offset;
		t.emissions [ t.emit ].outer_this_type = outer_type;
		t.emissions [ t.emit ].captured.push ( -1 );
		t.emissions [ t.emit ].captured.push ( field_index );
		t.emissions [ t.emit ].captured.push ( 0 );

	}

	const emission& now = t.emissions [ t.emit ];
	int32_t address = lower_offset ( t, now.this_value, now.this_field );

	value = now.copies_this ? address : lower_load ( t, ir_type::I64, address );
	type = now.outer_this_type;

	return true;

}

code::operand code::expressions_this ( translation& t, int32_t place ) {

	int32_t value = -1;
	int32_t type = 0;

	if ( !expressions_current_this ( t, place, value, type ) ) {

		read_problem ( t, place, t.emit >= 0 && t.emissions [ t.emit ].closure_record >= 0 ? "the lambda does not capture this; write [ this ], [ *this ], [ & ] or [ = ]" : "this is used outside a member function" );

		return expressions_bad ( );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = value;
	made.place = place;

	return made;

}

code::operand code::expressions_member ( translation& t, const operand& object, bool arrow, int32_t place ) {

	operand base = object;

	if ( arrow ) {

		operand pointer = convert_value ( t, object );

		if ( !types_is_pointer ( t.types, pointer.type ) ) {

			read_problem ( t, place, "-> needs a pointer" );

			return expressions_bad ( );

		}

		base = expressions_dereference ( t, pointer, place );

	}

	if ( base.kind == operand_kind::VALUE && types_is_record ( t.types, base.type ) )
		base = convert_address ( t, base );

	int32_t record_type = types_unqualified ( t.types, base.type );

	if ( !types_is_record ( t.types, record_type ) || base.kind != operand_kind::ADDRESS ) {

		read_problem ( t, place, arrow ? "-> needs a pointer to a class" : ". needs a class value" );

		return expressions_bad ( );

	}

	int32_t record_index = types_at ( t.types, record_type ).entity;

	if ( !t.records [ record_index ].complete && !t.records [ record_index ].defining ) {

		read_problem ( t, place, "this class is not defined here" );

		return expressions_bad ( );

	}

	read_take ( t, KEYWORD_TEMPLATE );

	int32_t name_place = t.at;
	int32_t name = -1;

	if ( read_is ( t, KEYWORD_OPERATOR ) )
		name = qualify_operator_name ( t );
	else if ( read_mark ( t, "~" ) ) {

		t.at++;

		if ( read_name ( t ) < 0 || !read_expect ( t, "(" ) || !read_expect ( t, ")" ) )
			return expressions_bad ( );

		int32_t table = -1;
		int32_t slot = dynamic_destructor_slot ( t, record_index, table );

		if ( slot >= 0 && lower_live ( t ) )
			dynamic_call_deleting ( t, base.value, record_index, table, slot, 0 );
		else
			cleanup_destroy ( t, base.value, record_type, name_place );

		operand done;

		done.kind = operand_kind::VALUE;
		done.type = types_builtin ( type_kind::VOID );
		done.place = place;

		return done;

	} else
		name = read_name ( t );

	if ( name < 0 )
		return expressions_bad ( );

	int32_t found = scopes_find_here ( t, t.records [ record_index ].members, name );

	if ( found < 0 ) {

		stock::writer message;

		scopes_write_type ( t, record_type, message );
		message.add ( " has no member named " ).add ( names_letters ( t.names, name ) );
		read_problem ( t, name_place, message );

		return expressions_bad ( );

	}

	const symbol member = t.symbols [ found ];

	if ( member.kind == symbol_kind::FIELD )
		return expressions_field ( t, base, member.entity, name_place );

	if ( member.kind == symbol_kind::VARIABLE )
		return expressions_variable ( t, member.entity, name_place );

	if ( member.kind == symbol_kind::FUNCTION || member.kind == symbol_kind::TEMPLATE ) {

		operand made;

		made.kind = operand_kind::OVERLOADS;
		made.symbol = found;
		made.object = base.value;
		made.object_type = base.type;
		made.type = types_builtin ( type_kind::VOID );
		made.place = name_place;

		if ( member.kind == symbol_kind::TEMPLATE && read_mark ( t, "<" ) ) {

			stock::list < template_argument > arguments;

			if ( !templates_arguments ( t, member.entity, arguments ) )
				return expressions_bad ( );

			made.explicit_first = types_store_arguments ( t.types, arguments.data ( ), arguments.count ( ) );
			made.explicit_count = arguments.count ( );

		}

		return made;

	}

	if ( member.kind == symbol_kind::ENUMERATOR ) {

		operand made = convert_constant ( member.type, member.value );

		made.place = name_place;

		return made;

	}

	read_problem ( t, name_place, "this member is not a value" );

	return expressions_bad ( );

}

code::operand code::expressions_field ( translation& t, const operand& object, int32_t field_index, int32_t place ) {

	const field one = t.fields [ field_index ];
	operand made;
	uint8_t qualifiers = types_at ( t.types, object.type ).qualifiers;
	const type_entry& holder = types_at ( t.types, object.type );
	int64_t offset = one.offset;
	int64_t extra = 0;
	int32_t vbase = -1;
	int32_t start = object.value;

	if ( holder.kind == type_kind::RECORD && holder.entity >= 0 && one.record >= 0 && holder.entity != one.record && scopes_base_path ( t, holder.entity, one.record, vbase, extra ) ) {

		offset += extra;

		if ( vbase >= 0 && lower_live ( t ) )
			start = bases_vbase_address ( t, object.value, holder.entity, vbase );

	}

	made.kind = operand_kind::ADDRESS;
	made.lvalue = object.lvalue;
	made.type = types_qualified ( t.types, one.type, qualifiers );
	made.value = lower_offset ( t, start, offset );
	made.place = place;

	if ( object.global >= 0 && vbase < 0 ) {

		made.global = object.global;
		made.number = object.number + offset;

	}

	return made;

}

code::operand code::expressions_index ( translation& t, const operand& given, const operand& index, int32_t place ) {

	operand base = convert_value ( t, given );
	operand offset = convert_value ( t, index );

	if ( !types_is_pointer ( t.types, base.type ) && types_is_pointer ( t.types, offset.type ) ) {

		operand swap = base;

		base = offset;
		offset = swap;

	}

	if ( !types_is_pointer ( t.types, base.type ) ) {

		read_problem ( t, place, "[ ] needs an array or a pointer" );

		return expressions_bad ( );

	}

	operand moved = expressions_arithmetic ( t, mark_of ( "+" ), base, offset, place );

	if ( expressions_is_bad ( moved ) )
		return moved;

	return expressions_dereference ( t, moved, place );

}

code::operand code::expressions_dereference ( translation& t, const operand& given, int32_t place ) {

	if ( types_is_record ( t.types, given.type ) ) {

		bool found = false;
		operand made = expressions_overloaded ( t, mark_of ( "*" ), &given, 1, place, found );

		if ( !found )
			read_problem ( t, place, "this class has no * operator" );

		return made;

	}

	operand pointer = convert_value ( t, given );

	if ( !types_is_pointer ( t.types, pointer.type ) ) {

		read_problem ( t, place, "* needs a pointer" );

		return expressions_bad ( );

	}

	operand made;
	int32_t pointee = types_at ( t.types, pointer.type ).base;

	if ( types_kind ( t.types, pointee ) == type_kind::VOID ) {

		read_problem ( t, place, "a void pointer cannot be read" );

		return expressions_bad ( );

	}

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = pointee;
	made.place = place;

	if ( pointer.kind == operand_kind::CONSTANT && pointer.global >= 0 ) {

		made.global = pointer.global;
		made.number = pointer.number;

	}

	made.value = convert_materialize ( t, pointer );

	return made;

}

code::operand code::expressions_address_of ( translation& t, const operand& target, int32_t place ) {

	if ( target.kind == operand_kind::OVERLOADS )
		return target;

	if ( target.kind != operand_kind::ADDRESS || !target.lvalue ) {

		read_problem ( t, place, "& needs a value with an address" );

		return expressions_bad ( );

	}

	operand made;

	made.type = types_pointer ( t.types, target.type );
	made.place = place;

	if ( target.global >= 0 ) {

		made.kind = operand_kind::CONSTANT;
		made.global = target.global;
		made.number = target.number;

		return made;

	}

	made.kind = operand_kind::VALUE;
	made.value = target.value;

	return made;

}

code::operand code::expressions_cast ( translation& t, int32_t type, const operand& value, int32_t place, int32_t how ) {

	if ( expressions_is_bad ( value ) )
		return value;

	const type_entry& target = types_at ( t.types, type );

	if ( target.kind == type_kind::REFERENCE || target.kind == type_kind::RVALUE ) {

		if ( value.kind != operand_kind::ADDRESS ) {

			read_problem ( t, place, "a cast to a reference needs a value with an address" );

			return expressions_bad ( );

		}

		operand made = value;

		if ( how == EXPRESSIONS_STATIC && !convert_same_unqualified ( t, value.type, target.base ) ) {

			read_problem ( t, place, "static_cast to a reference needs the same type" );

			return expressions_bad ( );

		}

		made.type = target.base;
		made.lvalue = true;

		return made;

	}

	if ( target.kind == type_kind::RECORD ) {

		if ( !convert_same_unqualified ( t, value.type, type ) ) {

			read_problem ( t, place, "a class can only be cast from its own type" );

			return expressions_bad ( );

		}

		operand made = value;

		made.lvalue = false;

		return made;

	}

	if ( how == EXPRESSIONS_CONST || ( how == EXPRESSIONS_REINTERPRET && target.kind == type_kind::POINTER && types_is_pointer ( t.types, types_unqualified ( t.types, value.type ) ) ) ) {

		operand made = convert_value ( t, value );

		made.type = type;

		return made;

	}

	return convert_to ( t, value, type, place, true );

}

code::operand code::expressions_named_cast ( translation& t, int32_t how ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "<" ) )
		return expressions_bad ( );

	bool angle = t.in_angle;

	t.in_angle = true;

	int32_t type = declarations_type_id ( t );

	t.in_angle = angle;

	if ( type == 0 || !templates_close ( t ) || !read_expect ( t, "(" ) )
		return expressions_bad ( );

	t.in_angle = false;

	operand value = expressions_parse ( t );

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	return expressions_cast ( t, type, value, place, how );

}

code::operand code::expressions_temporary ( translation& t, int32_t type, int32_t place ) {

	operand made;
	int64_t size = scopes_size ( t, type );

	if ( size < 0 ) {

		scopes_complete ( t, type, place );

		return expressions_bad ( );

	}

	made.kind = operand_kind::ADDRESS;
	made.type = types_unqualified ( t.types, type );
	made.value = lower_slot ( t, size, scopes_align ( t, type ) );
	made.place = place;
	cleanup_temporary ( t, made.value, made.type );

	return made;

}

code::operand code::expressions_functional_cast ( translation& t, int32_t type, int32_t place ) {

	if ( read_mark ( t, "{" ) ) {

		if ( types_is_scalar ( t.types, type ) ) {

			t.at++;

			if ( read_take_mark ( t, "}" ) )
				return convert_to ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), type, place, true );

			operand value = expressions_assignment ( t );

			read_take_mark ( t, "," );
			read_expect ( t, "}" );

			return convert_to ( t, value, type, place, false );

		}

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		initialize_braced ( t, at, made.type, place );

		return made;

	}

	stock::list < operand > arguments;

	if ( !expressions_arguments ( t, arguments ) )
		return expressions_bad ( );

	if ( arguments.empty ( ) ) {

		if ( types_is_scalar ( t.types, type ) ) {

			if ( types_is_floating ( t.types, type ) )
				return convert_real ( types_unqualified ( t.types, type ), 0.0 );

			return convert_to ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), type, place, true );

		}

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) )
			return made;

		init_place at;

		at.address = made.value;
		initialize_value ( t, at, made.type, place );

		return made;

	}

	if ( initialize_constructors ( t, type ) >= 0 ) {

		operand made = expressions_temporary ( t, type, place );

		if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, false, place ) )
			return expressions_bad ( );

		return made;

	}

	if ( arguments.count ( ) != 1 ) {

		read_problem ( t, place, "a type that is not a class with constructors takes one value or none here" );

		return expressions_bad ( );

	}

	if ( arguments [ 0 ].kind == operand_kind::BRACED ) {

		operand made = calls_braced ( t, arguments [ 0 ], type, place );

		return types_is_scalar ( t.types, made.type ) && !expressions_is_bad ( made ) ? convert_value ( t, made ) : made;

	}

	return expressions_cast ( t, type, arguments [ 0 ], place, EXPRESSIONS_STYLE_C );

}

code::operand code::expressions_number ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );
	number_form form;

	t.at++;

	if ( !number_read ( one.letters, one.size, form ) ) {

		stock::writer message;

		message.add ( "malformed number: " ).add ( form.why );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	const char* suffix = one.letters + form.suffix_at;
	int32_t suffix_size = one.size - form.suffix_at;

	if ( suffix_size > 0 && suffix [ 0 ] == '_' ) {

		read_problem ( t, place, "user-defined literals are not supported" );

		return expressions_bad ( );

	}

	if ( form.floating ) {

		bool single = suffix_size == 1 && ( suffix [ 0 ] == 'f' || suffix [ 0 ] == 'F' );

		if ( form.base == 16 ) {

			float narrow = 0.0f;
			double wide = 0.0;
			literal_result read = single ? literals_hex_float ( one.letters, form.suffix_at, narrow ) : literals_hex_double ( one.letters, form.suffix_at, wide );

			if ( read != literal_result::FINE ) {

				read_problem ( t, place, read == literal_result::TOO_LARGE ? "this hexadecimal floating number is too large for its type" : "this hexadecimal floating number cannot be read" );

				return expressions_bad ( );

			}

			if ( single )
				return convert_real ( types_builtin ( type_kind::FLOAT ), static_cast < double > ( narrow ) );

			return convert_real ( types_builtin ( suffix_size > 0 ? type_kind::LDOUBLE : type_kind::DOUBLE ), wide );

		}
		stock::list < char > digits;

		for ( int32_t i = 0; i < form.suffix_at; i++ )
			if ( one.letters [ i ] != '\'' )
				digits.push ( one.letters [ i ] );

		if ( single ) {

			float value = 0.0f;
			stock::scanned read = stock::scan_real ( digits.data ( ), digits.count ( ), value );

			if ( !read.fine || read.used != digits.count ( ) ) {

				read_problem ( t, place, "this floating number cannot be read" );

				return expressions_bad ( );

			}

			return convert_real ( types_builtin ( type_kind::FLOAT ), static_cast < double > ( value ) );

		}

		if ( suffix_size > 0 && !( suffix_size == 1 && ( suffix [ 0 ] == 'l' || suffix [ 0 ] == 'L' ) ) ) {

			read_problem ( t, place, "this floating suffix is not supported" );

			return expressions_bad ( );

		}

		double value = 0.0;
		stock::scanned read = stock::scan_real ( digits.data ( ), digits.count ( ), value );

		if ( !read.fine || read.used != digits.count ( ) ) {

			read_problem ( t, place, "this floating number cannot be read" );

			return expressions_bad ( );

		}

		return convert_real ( types_builtin ( suffix_size > 0 ? type_kind::LDOUBLE : type_kind::DOUBLE ), value );

	}

	bool is_unsigned = false;
	int32_t longs = 0;

	for ( int32_t i = 0; i < suffix_size; i++ ) {

		char letter = suffix [ i ];

		if ( letter == 'u' || letter == 'U' )
			is_unsigned = true;
		else if ( letter == 'l' || letter == 'L' )
			longs++;
		else if ( letter == 'z' || letter == 'Z' )
			longs = 2;

	}

	uint64_t value = form.value;
	bool decimal = form.base == 10;
	type_kind kind = type_kind::INT;

	if ( longs >= 2 ) {

		kind = is_unsigned || ( !decimal && value > 0x7FFFFFFFFFFFFFFFull ) || value > 0x7FFFFFFFFFFFFFFFull ? type_kind::ULLONG : type_kind::LLONG;

	} else if ( is_unsigned ) {

		kind = value <= 0xFFFFFFFFull ? ( longs == 1 ? type_kind::ULONG : type_kind::UINT ) : type_kind::ULLONG;

	} else if ( value <= 0x7FFFFFFFull ) {

		kind = longs == 1 ? type_kind::LONG : type_kind::INT;

	} else if ( !decimal && value <= 0xFFFFFFFFull ) {

		kind = longs == 1 ? type_kind::ULONG : type_kind::UINT;

	} else if ( value <= 0x7FFFFFFFFFFFFFFFull ) {

		kind = type_kind::LLONG;

	} else {

		kind = type_kind::ULLONG;

	}

	return convert_constant ( types_builtin ( kind ), static_cast < int64_t > ( value ) );

}

code::operand code::expressions_character ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );
	int64_t value = 0;

	t.at++;

	if ( !character_value ( one.letters, one.size, value ) ) {

		read_problem ( t, place, "this character cannot be read" );

		return expressions_bad ( );

	}

	type_kind kind = type_kind::CHAR;

	if ( one.letters [ 0 ] == 'L' )
		kind = type_kind::WCHAR;
	else if ( one.letters [ 0 ] == 'U' )
		kind = type_kind::CHAR32;
	else if ( one.letters [ 0 ] == 'u' )
		kind = one.letters [ 1 ] == '8' ? type_kind::CHAR8 : type_kind::CHAR16;

	int32_t length = 0;

	for ( int32_t i = 0; i < one.size; i++ )
		if ( one.letters [ i ] == '\'' )
			length++;

	if ( kind == type_kind::CHAR && length == 2 && one.size > 4 && one.letters [ 1 ] != '\\' )
		kind = type_kind::INT;

	return convert_constant ( types_builtin ( kind ), convert_wrap ( t, value, types_builtin ( kind ) ) );

}

int32_t code::expressions_string_symbol ( translation& t, const char* bytes, int32_t size, int32_t align ) {

	uint64_t key = ir_name_key ( bytes, size ) ^ static_cast < uint64_t > ( align );
	int32_t found = stock::lookup_find ( t.strings_seen, key );

	if ( found >= 0 && t.module.symbols [ found ].align == align && t.module.symbols [ found ].bytes.count ( ) == size && stock::bytes_equal ( t.module.symbols [ found ].bytes.data ( ), bytes, size ) )
		return found;

	stock::writer name;

	name.add ( "@string_" ).number ( t.strings++ );

	int32_t made = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& data = t.module.symbols [ made ];

	data.local = true;
	data.defined = true;
	data.align = align;
	data.bytes.add ( reinterpret_cast < const uint8_t* > ( bytes ), size );
	data.size = size;

	if ( found < 0 )
		stock::lookup_set ( t.strings_seen, key, made );

	return made;

}

code::operand code::expressions_string ( translation& t ) {

	int32_t place = t.at;
	stock::list < char > bytes;
	literal_encoding encoding = literal_encoding::PLAIN;

	for ( int32_t k = t.at; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ ) {

		literal_encoding one = literals_encoding_of ( t.tokens [ k ].letters, t.tokens [ k ].size );

		if ( one == literal_encoding::PLAIN || one == encoding )
			continue;

		if ( encoding != literal_encoding::PLAIN ) {

			read_problem ( t, k, "strings with different encoding prefixes cannot be joined" );

			while ( read_peek ( t ).kind == token_kind::STRING )
				t.at++;

			return expressions_bad ( );

		}

		encoding = one;

	}

	if ( encoding != literal_encoding::PLAIN && encoding != literal_encoding::UTF8 )
		return expressions_wide_string ( t, encoding, place );

	while ( read_peek ( t ).kind == token_kind::STRING ) {

		const piece& one = read_peek ( t );
		stock::text value;

		if ( !string_value ( one.letters, one.size, value ) ) {

			read_problem ( t, t.at, "this string cannot be read" );

			return expressions_bad ( );

		}

		bytes.add ( value.get ( ), value.size ( ) );
		t.at++;

	}

	bytes.push ( 0 );

	int32_t symbol = expressions_string_symbol ( t, bytes.data ( ), bytes.count ( ), 1 );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( encoding == literal_encoding::UTF8 ? type_kind::CHAR8 : type_kind::CHAR ), TYPES_CONST ), bytes.count ( ) );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return made;

}

code::operand code::expressions_wide_string ( translation& t, literal_encoding encoding, int32_t place ) {

	stock::list < uint32_t > points;
	stock::list < uint32_t > part;
	stock::list < uint8_t > bytes;

	while ( read_peek ( t ).kind == token_kind::STRING ) {

		const piece& one = read_peek ( t );

		if ( !literals_code_points ( one.letters, one.size, part ) ) {

			read_problem ( t, t.at, "this string cannot be read" );

			return expressions_bad ( );

		}

		points.add ( part.data ( ), part.count ( ) );
		t.at++;

	}

	points.push ( 0 );

	if ( !literals_encode ( points, encoding, bytes ) ) {

		read_problem ( t, place, "this string holds a character beyond U+10FFFF" );

		return expressions_bad ( );

	}

	int32_t unit = literals_unit_size ( encoding );
	type_kind kind = encoding == literal_encoding::WIDE ? type_kind::WCHAR : encoding == literal_encoding::UTF16 ? type_kind::CHAR16 : type_kind::CHAR32;
	int32_t symbol = expressions_string_symbol ( t, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), unit );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( kind ), TYPES_CONST ), bytes.count ( ) / unit );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return made;

}

code::operand code::expressions_sizeof ( translation& t ) {

	int32_t place = t.at;
	bool align = read_is ( t, KEYWORD_ALIGNOF );
	int32_t type = 0;

	t.at++;

	if ( !align && read_take_mark ( t, "..." ) ) {

		if ( !read_expect ( t, "(" ) )
			return expressions_bad ( );

		int32_t name_place = t.at;
		int32_t name = read_name ( t );
		int32_t found = name >= 0 ? scopes_find ( t, t.current, name ) : -1;

		read_expect ( t, ")" );

		if ( found < 0 || ( t.symbols [ found ].kind != symbol_kind::PACK && t.symbols [ found ].kind != symbol_kind::PARAMETER_PACK ) ) {

			if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::PARAM )
				return convert_constant ( types_builtin ( type_kind::ULLONG ), 0 );

			read_problem ( t, name_place, "sizeof... needs a parameter pack" );

			return expressions_bad ( );

		}

		return convert_constant ( types_builtin ( type_kind::ULLONG ), t.symbols [ found ].count );

	}

	if ( read_mark ( t, "(" ) ) {

		int32_t start = t.at;

		t.at++;

		if ( qualify_starts_type ( t ) ) {

			type = declarations_type_id ( t );

			if ( !read_take_mark ( t, ")" ) ) {

				type = 0;
				t.at = start;

			}

		} else {

			t.at = start;

		}

	}

	if ( type == 0 ) {

		bool discard = t.discard;

		t.discard = true;

		operand value = expressions_unary ( t );

		t.discard = discard;

		if ( expressions_is_bad ( value ) )
			return value;

		type = value.type;

	}

	if ( types_is_dependent ( t.types, type ) )
		return convert_constant ( types_builtin ( type_kind::ULLONG ), 1 );

	type = types_referred ( t.types, type );

	if ( !scopes_complete ( t, type, place ) )
		return expressions_bad ( );

	int64_t size = align ? scopes_align ( t, type ) : scopes_size ( t, type );

	if ( size < 0 ) {

		read_problem ( t, place, "this type has no size" );

		return expressions_bad ( );

	}

	return convert_constant ( types_builtin ( type_kind::ULLONG ), size );

}

code::operand code::expressions_builtin ( translation& t ) {

	int32_t place = t.at;
	int32_t word = read_peek ( t ).name;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	bool angle = t.in_angle;

	t.in_angle = false;

	operand made;

	switch ( word ) {

		case KEYWORD_OFFSETOF: {

			int32_t type = declarations_type_id ( t );

			if ( type == 0 || !read_expect ( t, "," ) )
				break;

			int64_t offset = 0;
			int32_t walk = type;

			for ( ;; ) {

				if ( !types_is_record ( t.types, walk ) || !scopes_complete ( t, walk, place ) ) {

					read_problem ( t, place, "__builtin_offsetof needs a class and its field" );

					break;

				}

				int32_t name_place = t.at;
				int32_t name = read_name ( t );
				int32_t found = name >= 0 ? scopes_field ( t, types_at ( t.types, types_unqualified ( t.types, walk ) ).entity, name ) : -1;

				if ( found < 0 ) {

					read_problem ( t, name_place, "this class has no such field" );

					break;

				}

				offset += t.fields [ found ].offset;
				walk = t.fields [ found ].type;

				while ( read_take_mark ( t, "[" ) ) {

					operand index;

					if ( !expressions_constant ( t, index ) || types_kind ( t.types, walk ) != type_kind::ARRAY )
						break;

					walk = types_at ( t.types, walk ).base;
					offset += index.number * scopes_size ( t, walk );
					read_expect ( t, "]" );

				}

				if ( !read_take_mark ( t, "." ) )
					break;

			}

			made = convert_constant ( types_builtin ( type_kind::ULLONG ), offset );

			break;

		}

		case KEYWORD_SQRTF:
		case KEYWORD_SQRT: {

			int32_t type = types_builtin ( word == KEYWORD_SQRTF ? type_kind::FLOAT : type_kind::DOUBLE );
			operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

			if ( expressions_is_bad ( value ) )
				break;

			if ( value.kind == operand_kind::CONSTANT ) {

				made = convert_real ( type, word == KEYWORD_SQRTF ? static_cast < double > ( __builtin_sqrtf ( static_cast < float > ( value.real ) ) ) : __builtin_sqrt ( value.real ) );

				break;

			}

			made.kind = operand_kind::VALUE;
			made.type = type;
			made.value = lower_add ( t, ir_op::FSQRT, lower_type ( t, type ), convert_materialize ( t, value ) );

			break;

		}

		case KEYWORD_EXPECT: {

			made = expressions_assignment ( t );
			read_expect ( t, "," );
			expressions_assignment ( t );

			break;

		}

		case KEYWORD_UNREACHABLE:
		case KEYWORD_TRAP: {

			lower_add ( t, ir_op::TRAP, ir_type::NONE );
			made.type = types_builtin ( type_kind::VOID );

			break;

		}

		case KEYWORD_FASTFAIL: {

			operand code;

			if ( !expressions_constant ( t, code ) )
				break;

			int32_t trap = lower_add ( t, ir_op::TRAP, ir_type::NONE );
			ir_function* into = lower_function ( t );

			if ( into && trap >= 0 )
				into->values [ trap ].number = static_cast < int64_t > ( static_cast < uint32_t > ( code.number ) ) + 1;

			made.type = types_builtin ( type_kind::VOID );

			break;

		}

		case KEYWORD_TRIVIALLY_COPYABLE:
		case KEYWORD_TRIVIALLY_DESTRUCTIBLE: {

			int32_t type = declarations_type_id ( t );
			bool trivial = true;

			if ( types_is_record ( t.types, type ) ) {

				const record& one = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ];

				trivial = !one.user_destructor && ( word == KEYWORD_TRIVIALLY_DESTRUCTIBLE || !one.user_copy );

			}

			made = convert_bool ( trivial );

			break;

		}

		default:

			read_problem ( t, place, "this built-in function is not supported yet" );
			read_skip_to ( t, ")" );

			break;

	}

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	return made;

}

code::operand code::expressions_overloaded ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool& found ) {

	found = false;

	bool any_record = false;

	for ( int32_t i = 0; i < count; i++ )
		any_record = any_record || types_is_record ( t.types, operands [ i ].type );

	if ( !any_record )
		return expressions_bad ( );

	stock::writer spelled;

	spelled.add ( "operator" );
	expressions_mark_text ( mark, spelled );

	int32_t name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	stock::list < operand > arguments;

	if ( types_is_record ( t.types, operands [ 0 ].type ) ) {

		operand object = operands [ 0 ].kind == operand_kind::ADDRESS ? operands [ 0 ] : convert_address ( t, operands [ 0 ] );
		int32_t record_index = types_at ( t.types, types_unqualified ( t.types, object.type ) ).entity;
		int32_t member = mark == mark_of ( "=" ) ? scopes_head ( t, t.records [ record_index ].members, name ) : scopes_find_here ( t, t.records [ record_index ].members, name );

		if ( member >= 0 && ( t.symbols [ member ].kind == symbol_kind::FUNCTION || t.symbols [ member ].kind == symbol_kind::TEMPLATE ) ) {

			operand callee;

			callee.kind = operand_kind::OVERLOADS;
			callee.symbol = member;
			callee.object = object.value;
			callee.object_type = object.type;
			callee.type = types_builtin ( type_kind::VOID );

			for ( int32_t i = 1; i < count; i++ )
				arguments.push ( operands [ i ] );

			found = true;

			return calls_invoke ( t, callee, arguments, place );

		}

	}

	int32_t free = scopes_find ( t, t.current, name );

	if ( free < 0 || ( t.symbols [ free ].kind != symbol_kind::FUNCTION && t.symbols [ free ].kind != symbol_kind::TEMPLATE ) )
		return count == 2 ? comparisons_rewritten ( t, mark, operands, place, found ) : expressions_bad ( );

	operand callee;

	callee.kind = operand_kind::OVERLOADS;
	callee.symbol = free;
	callee.type = types_builtin ( type_kind::VOID );

	for ( int32_t i = 0; i < count; i++ )
		arguments.push ( operands [ i ] );

	found = true;

	return calls_invoke ( t, callee, arguments, place );

}

code::operand code::expressions_lambda ( translation& t ) {

	int32_t place = t.at;

	if ( t.emit < 0 ) {

		read_problem ( t, place, "a lambda is only allowed inside a function" );
		read_skip_balanced ( t );

		return expressions_bad ( );

	}

	int32_t capture_default = 0;
	int32_t this_capture = 0;
	int32_t this_place = -1;
	stock::list < int32_t > explicit_captures;
	int32_t close = read_close_of ( t, t.at );

	t.at++;

	while ( t.at < close ) {

		if ( read_mark ( t, "&" ) && ( read_mark ( t, ",", 1 ) || t.at + 1 == close ) ) {

			capture_default = 1;
			t.at++;

		} else if ( read_mark ( t, "=" ) ) {

			capture_default = 2;
			t.at++;

		} else if ( read_is ( t, KEYWORD_THIS ) || ( read_mark ( t, "*" ) && read_is ( t, KEYWORD_THIS, 1 ) ) ) {

			this_capture = read_mark ( t, "*" ) ? 2 : 1;
			this_place = t.at;
			t.at += this_capture;

		} else {

			bool by_reference = read_take_mark ( t, "&" );
			int32_t name_place = t.at;
			int32_t name = read_name ( t );

			if ( name < 0 ) {

				t.at = close;

				break;

			}

			int32_t found = scopes_find ( t, t.current, name );

			if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VARIABLE ) {

				read_problem ( t, name_place, "a lambda captures only local variables" );

			} else {

				explicit_captures.push ( t.symbols [ found ].entity );
				explicit_captures.push ( by_reference ? 1 : 0 );
				explicit_captures.push ( name_place );

			}

		}

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	t.at = close + 1;

	int32_t record_index = declarations_lambda_record ( t );
	declarator named;
	stock::list < int32_t > parameters;
	bool variadic = false;
	int32_t parameters_at = t.at;

	if ( read_mark ( t, "(" ) )
		declarations_parameters ( t, named, parameters, variadic );

	int32_t result = 0;

	for ( ;; ) {

		if ( read_take ( t, KEYWORD_MUTABLE ) || read_take ( t, KEYWORD_CONSTEXPR ) )
			continue;

		if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

			if ( read_mark ( t, "(" ) )
				read_skip_balanced ( t );

			continue;

		}

		if ( read_attributes ( t ) != 0 )
			continue;

		break;

	}

	if ( read_take_mark ( t, "->" ) )
		result = declarations_type_id ( t );

	if ( !read_mark ( t, "{" ) ) {

		read_expect ( t, "{" );

		return expressions_bad ( );

	}

	bool generic = false;

	for ( int32_t i = 0; i < parameters.count ( ); i++ )
		generic = generic || closures_has_auto ( t, parameters [ i ] );

	if ( generic ) {

		bool needs_this = false;
		int32_t body = t.at;
		int32_t body_end = read_close_of ( t, t.at );

		closures_precapture ( t, body + 1, body_end, capture_default, explicit_captures, needs_this );

		if ( needs_this && this_capture == 0 && capture_default != 0 ) {

			int32_t outer_this = -1;
			int32_t outer_type = 0;

			if ( expressions_current_this ( t, place, outer_this, outer_type ) ) {

				this_capture = 1;
				this_place = place;

			}

		}

		t.at = body_end + 1;

		return expressions_closure ( t, record_index, -1, explicit_captures, this_capture, this_place, capture_default, place, parameters_at, body, result );

	}

	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = names_intern ( t.names, "operator()" );
	made.scope = t.records [ record_index ].members;
	made.context = t.current;
	made.record = record_index;
	made.type = types_function ( t.types, result != 0 ? result : types_auto ( t.types ), parameters.data ( ), parameters.count ( ), false );
	made.flags = FUNCTION_LAMBDA | FUNCTION_CONST | FUNCTION_INTERNAL | FUNCTION_DEFINED;
	made.body_first = t.at;
	made.parameter_names = named.parameter_names;
	made.defaults_first = named.defaults_first;
	made.defaults_end = named.defaults_end;
	made.place = place;
	t.records [ record_index ].call_operator = index;

	int32_t declared = scopes_declare ( t, t.records [ record_index ].members, made.name, symbol_kind::FUNCTION );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = t.functions [ index ].type;

	return expressions_closure ( t, record_index, index, explicit_captures, this_capture, this_place, capture_default, place, parameters_at, -1, result );

}

code::operand code::expressions_closure ( translation& t, int32_t record_index, int32_t function_index, const stock::list < int32_t >& explicit_captures, int32_t this_capture, int32_t this_place, int32_t capture_default, int32_t place, int32_t parameters_at, int32_t body, int32_t result ) {

	stock::list < int32_t > captures;

	if ( this_capture != 0 ) {

		int32_t outer_this = -1;
		int32_t outer_type = 0;

		if ( !expressions_current_this ( t, this_place, outer_this, outer_type ) ) {

			read_problem ( t, this_place, "this can only be captured inside a member function" );

		} else {

			int32_t field_type = this_capture == 2 ? types_unqualified ( t.types, types_at ( t.types, outer_type ).base ) : outer_type;

			captures.push ( -1 );
			captures.push ( expressions_closure_field ( t, record_index, names_intern ( t.names, "(this)" ), field_type, this_place ) );
			captures.push ( this_capture );

		}

	}

	for ( int32_t i = 0; i < explicit_captures.count ( ); i += 3 ) {

		const variable& outer = t.variables [ explicit_captures [ i ] ];
		bool by_reference = explicit_captures [ i + 1 ] != 0 || outer.reference;
		int32_t referred = types_referred ( t.types, outer.type );
		int32_t field_type = by_reference ? types_pointer ( t.types, referred ) : types_unqualified ( t.types, referred );
		int32_t field_index = expressions_closure_field ( t, record_index, outer.name, field_type, explicit_captures [ i + 2 ] );

		captures.push ( explicit_captures [ i ] );
		captures.push ( field_index );
		captures.push ( by_reference ? 1 : 0 );

	}

	if ( function_index >= 0 ) {

		statements_lambda ( t, function_index, record_index, captures, capture_default );

	} else {

		int32_t generic = t.generics.count ( );
		generic_lambda& made = t.generics.emplace ( );

		made.record = record_index;
		made.parameters = parameters_at;
		made.body = body;
		made.context = t.current;
		made.result = result;
		made.place = place;
		made.captures = captures;
		t.records [ record_index ].generic = generic;

	}

	t.records [ record_index ].defining = false;
	t.records [ record_index ].complete = true;

	t.records [ record_index ].size = ( t.records [ record_index ].size + t.records [ record_index ].align - 1 ) / t.records [ record_index ].align * t.records [ record_index ].align;
	t.records [ record_index ].nv_size = t.records [ record_index ].size;
	t.records [ record_index ].nv_align = t.records [ record_index ].align;

	if ( t.records [ record_index ].size == 0 ) {

		t.records [ record_index ].size = 1;
		t.records [ record_index ].leads_zero = true;
		t.records [ record_index ].ends_zero = true;

	}

	operand closure = expressions_temporary ( t, t.records [ record_index ].type, place );

	for ( int32_t i = 0; i < captures.count ( ); i += 3 ) {

		if ( captures [ i ] < 0 ) {

			int32_t outer_this = -1;
			int32_t outer_type = 0;
			const field slot = t.fields [ captures [ i + 1 ] ];
			int32_t address = lower_offset ( t, closure.value, slot.offset );

			if ( !expressions_current_this ( t, place, outer_this, outer_type ) )
				continue;

			if ( captures [ i + 2 ] == 2 ) {

				operand object;

				object.kind = operand_kind::ADDRESS;
				object.lvalue = true;
				object.type = slot.type;
				object.value = outer_this;
				initialize_copy ( t, address, object, slot.type, place );

			} else {

				lower_store ( t, address, outer_this );

			}

			continue;

		}

		operand outer = expressions_variable ( t, captures [ i ], place );
		const field& slot = t.fields [ captures [ i + 1 ] ];
		int32_t address = lower_offset ( t, closure.value, slot.offset );

		if ( expressions_is_bad ( outer ) )
			continue;

		if ( captures [ i + 2 ] )
			lower_store ( t, address, outer.value );
		else
			expressions_store ( t, address, slot.type, outer, place );

	}

	return closure;

}