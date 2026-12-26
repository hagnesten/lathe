#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::expressions_fold_operator ( const translation& t, int32_t at ) {

	if ( at < 0 || at >= t.token_count || t.tokens [ at ].kind != token_kind::MARK )
		return false;

	const char* marks [ 32 ] = { "+", "-", "*", "/", "%", "^", "&", "|", "=", "<", ">", "<<", ">>", "+=", "-=", "*=", "/=", "%=", "^=", "&=", "|=", "<<=", ">>=", "==", "!=", "<=", ">=", "&&", "||", ",", ".*", "->*" };

	for ( const char* one : marks )
		if ( piece_mark ( t.tokens [ at ], one ) )
			return true;

	return false;

}

int32_t code::expressions_fold_dots ( const translation& t, int32_t open, int32_t close ) {

	int32_t depth = 0;
	int32_t between = -1;

	for ( int32_t i = open + 1; i < close; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			depth++;
		else if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) )
			depth--;

		if ( depth != 0 || !piece_mark ( one, "..." ) || !expressions_fold_operator ( t, i == open + 1 ? i + 1 : i - 1 ) )
			continue;

		if ( i == open + 1 || i + 1 == close )
			return i;

		if ( between < 0 || piece_mark ( t.tokens [ between - 1 ], ">" ) )
			between = i;

	}

	return between;

}

code::operand code::expressions_fold_operand ( translation& t, int32_t first, int32_t end, const pack_expansion& packs, int32_t index ) {

	if ( index >= 0 )
		templates_element_begin ( t, packs, index );

	t.at = first;

	operand value = expressions_unary ( t );

	if ( index >= 0 )
		templates_element_end ( t, packs );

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
	pack_expansion packs;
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

		pack_expansion before;

		if ( templates_expansion ( t, open + 1, dots - 1, dots, before ) ) {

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

	if ( !templates_expansion ( t, pattern_first, pattern_end, dots, packs ) ) {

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

	for ( int32_t k = 0; k < packs.length; k++ ) {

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

		result = expressions_fold_logical ( t, mark == mark_of ( "&&" ), firsts, ends, indexes, packs, dots );

	} else if ( mark == mark_of ( "," ) ) {

		for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

			operand one = expressions_fold_operand ( t, firsts [ k ], ends [ k ], packs, indexes [ k ] );

			result = k == 0 ? one : expressions_comma ( t, result, one, dots );

			if ( expressions_is_bad ( result ) )
				break;

		}

	} else {

		stock::list < operand > values;

		for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

			operand one = expressions_fold_operand ( t, firsts [ k ], ends [ k ], packs, indexes [ k ] );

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

code::operand code::expressions_fold_logical ( translation& t, bool is_and, const stock::list < int32_t >& firsts, const stock::list < int32_t >& ends, const stock::list < int32_t >& indexes, const pack_expansion& packs, int32_t place ) {

	stock::list < int32_t > blocks;
	stock::list < int32_t > values;
	bool live = lower_live ( t );
	int32_t done = -1;
	int32_t decided = -1;

	for ( int32_t k = 0; k < firsts.count ( ); k++ ) {

		operand one = expressions_fold_operand ( t, firsts [ k ], ends [ k ], packs, indexes [ k ] );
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

		done = done < 0 ? lower_block ( t ) : done;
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

	if ( done < 0 && decided >= 0 )
		return convert_bool ( decided != 0 );

	if ( decided >= 0 ) {

		blocks.push ( lower_here ( t ) );
		values.push ( lower_constant ( t, ir_type::B, decided ) );

	}

	done = done < 0 ? lower_block ( t ) : done;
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

bool code::expressions_expand ( translation& t, int32_t start, int32_t end, stock::list < operand >& out ) {

	pack_expansion packs;

	if ( !templates_expansion ( t, start, end - 1, end - 1, packs ) ) {

		read_problem ( t, start, "... must follow a pattern that names a parameter pack" );

		return false;

	}

	for ( int32_t k = 0; k < packs.length; k++ ) {

		templates_element_begin ( t, packs, k );
		t.at = start;

		operand one = read_mark ( t, "{" ) ? expressions_braced ( t ) : expressions_assignment ( t );

		templates_element_end ( t, packs );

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