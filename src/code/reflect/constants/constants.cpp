#include "code/reflect/constants/constants.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

code::constant_result code::constant_evaluate ( const char* letters, const token* tokens, int32_t count, const constant_names* names, int32_t depth ) {

	constant_reader reader;

	reader.letters = letters;
	reader.tokens = tokens;
	reader.count = count;
	reader.names = names;
	reader.depth = depth;

	constant_result result;

	if ( count <= 0 ) {

		result.state = constant_state::BROKEN;
		result.why = "the expression is empty";

		return result;

	}

	if ( depth > CONSTANTS_MOST_DEPTH ) {

		result.state = constant_state::NOT_CONSTANT;
		result.why = "names refer to each other too deeply";

		return result;

	}

	constant value = constant_conditional ( reader );

	if ( reader.at < reader.count )
		constant_fail ( reader, constant_state::BROKEN, "unexpected text after the expression" );

	result.state = reader.state;
	result.value = value;
	result.why = reader.why;
	result.why_token = reader.why_token;

	return result;

}

void code::constant_fail ( constant_reader& reader, constant_state state, const char* why ) {

	if ( reader.state == constant_state::CONSTANT || ( state == constant_state::BROKEN && reader.state == constant_state::NOT_CONSTANT ) ) {

		reader.state = state;
		reader.why = why;
		reader.why_token = reader.at < reader.count ? reader.at : reader.count - 1;

	}

}

bool code::constant_at_mark ( const constant_reader& reader, const char* mark ) {

	return reader.at < reader.count && token_mark ( reader.tokens [ reader.at ], mark );

}

bool code::constant_at_name ( const constant_reader& reader, const char* name ) {

	return reader.at < reader.count && token_is ( reader.letters, reader.tokens [ reader.at ], name );

}

void code::constant_skip_group ( constant_reader& reader, uint32_t open, uint32_t close ) {

	int32_t depth = 0;

	reader.at++;

	while ( reader.at < reader.count ) {

		const token& one = reader.tokens [ reader.at ];

		reader.at++;

		if ( one.kind != token_kind::MARK )
			continue;

		if ( one.mark == open ) {

			depth++;

		} else if ( one.mark == close || ( close == mark_of ( ">" ) && one.mark == mark_of ( ">>" ) ) ) {

			depth -= one.mark == close ? 1 : 2;

			if ( depth < 0 )
				return;

		}

	}

}

code::constant code::constant_conditional ( constant_reader& reader ) {

	if ( reader.nesting >= CONSTANTS_MOST_NESTING ) {

		constant_fail ( reader, constant_state::BROKEN, "the expression is nested too deeply" );

		return constant { };

	}

	reader.nesting++;

	constant chosen = constant_binary ( reader, 0 );

	if ( constant_at_mark ( reader, "?" ) ) {

		reader.at++;

		bool pick = chosen.value != 0;

		reader.dead += pick ? 0 : 1;

		constant first = constant_conditional ( reader );

		reader.dead -= pick ? 0 : 1;

		if ( constant_at_mark ( reader, ":" ) )
			reader.at++;
		else
			constant_fail ( reader, constant_state::BROKEN, "expected : in a ? : choice" );

		reader.dead += pick ? 1 : 0;

		constant second = constant_conditional ( reader );

		reader.dead -= pick ? 1 : 0;
		chosen = pick ? first : second;
		chosen.is_unsigned = first.is_unsigned || second.is_unsigned;

	}

	reader.nesting--;

	return chosen;

}

int32_t code::constant_precedence ( const constant_reader& reader, uint32_t& operation ) {

	if ( reader.at >= reader.count )
		return -1;

	const token& one = reader.tokens [ reader.at ];

	operation = one.mark;

	if ( one.kind == token_kind::NAME ) {

		if ( token_is ( reader.letters, one, "and" ) )
			operation = mark_of ( "&&" );
		else if ( token_is ( reader.letters, one, "or" ) )
			operation = mark_of ( "||" );
		else if ( token_is ( reader.letters, one, "bitand" ) )
			operation = mark_of ( "&" );
		else if ( token_is ( reader.letters, one, "bitor" ) )
			operation = mark_of ( "|" );
		else if ( token_is ( reader.letters, one, "xor" ) )
			operation = mark_of ( "^" );
		else if ( token_is ( reader.letters, one, "not_eq" ) )
			operation = mark_of ( "!=" );
		else
			return -1;

	} else if ( one.kind != token_kind::MARK ) {

		return -1;

	}

	switch ( operation ) {

		case mark_of ( "*" ): case mark_of ( "/" ): case mark_of ( "%" ): return 10;
		case mark_of ( "+" ): case mark_of ( "-" ): return 9;
		case mark_of ( "<<" ): case mark_of ( ">>" ): return 8;
		case mark_of ( "<" ): case mark_of ( ">" ): case mark_of ( "<=" ): case mark_of ( ">=" ): return 6;
		case mark_of ( "==" ): case mark_of ( "!=" ): return 5;
		case mark_of ( "&" ): return 4;
		case mark_of ( "^" ): return 3;
		case mark_of ( "|" ): return 2;
		case mark_of ( "&&" ): return 1;
		case mark_of ( "||" ): return 0;
		default: return -1;

	}

}

code::constant code::constant_binary ( constant_reader& reader, int32_t least ) {

	constant left = constant_unary ( reader );

	for ( ;; ) {

		uint32_t operation = 0;
		int32_t precedence = constant_precedence ( reader, operation );

		if ( precedence < 0 || precedence < least )
			break;

		reader.at++;

		if ( operation == mark_of ( "&&" ) || operation == mark_of ( "||" ) ) {

			bool settled = operation == mark_of ( "&&" ) ? left.value == 0 : left.value != 0;

			reader.dead += settled ? 1 : 0;

			constant right = constant_binary ( reader, precedence + 1 );

			reader.dead -= settled ? 1 : 0;
			left.value = settled ? ( operation == mark_of ( "||" ) ? 1 : 0 ) : ( right.value != 0 ? 1 : 0 );
			left.is_unsigned = false;

			continue;

		}

		constant right = constant_binary ( reader, precedence + 1 );

		left = constant_apply ( reader, operation, left, right );

	}

	return left;

}

code::constant code::constant_apply ( constant_reader& reader, uint32_t operation, constant left, constant right ) {

	bool live = reader.dead == 0 && reader.state == constant_state::CONSTANT;
	bool is_unsigned = left.is_unsigned || right.is_unsigned;
	uint64_t a = static_cast < uint64_t > ( left.value );
	uint64_t b = static_cast < uint64_t > ( right.value );
	constant made;

	made.is_unsigned = is_unsigned;

	auto overflow = [ & ] ( ) {

		if ( live )
			constant_fail ( reader, constant_state::BROKEN, "the value overflows a 64-bit integer" );

	};

	switch ( operation ) {

		case mark_of ( "*" ):

			if ( is_unsigned )
				made.value = static_cast < int64_t > ( a * b );
			else if ( __builtin_mul_overflow ( left.value, right.value, &made.value ) )
				overflow ( );

			break;

		case mark_of ( "+" ):

			if ( is_unsigned )
				made.value = static_cast < int64_t > ( a + b );
			else if ( __builtin_add_overflow ( left.value, right.value, &made.value ) )
				overflow ( );

			break;

		case mark_of ( "-" ):

			if ( is_unsigned )
				made.value = static_cast < int64_t > ( a - b );
			else if ( __builtin_sub_overflow ( left.value, right.value, &made.value ) )
				overflow ( );

			break;

		case mark_of ( "/" ):
		case mark_of ( "%" ):

			if ( b == 0 ) {

				if ( live )
					constant_fail ( reader, constant_state::BROKEN, "division by zero" );

				made.value = 0;

			} else if ( is_unsigned ) {

				made.value = static_cast < int64_t > ( operation == mark_of ( "/" ) ? a / b : a % b );

			} else if ( left.value == LATHE_INT64_LEAST && right.value == -1 ) {

				overflow ( );
				made.value = 0;

			} else {

				made.value = operation == mark_of ( "/" ) ? left.value / right.value : left.value % right.value;

			}

			break;

		case mark_of ( "<<" ):
		case mark_of ( ">>" ):

			made.is_unsigned = left.is_unsigned;

			if ( ( !right.is_unsigned && right.value < 0 ) || b >= 64 ) {

				if ( live )
					constant_fail ( reader, constant_state::BROKEN, "shift by a negative amount or by 64 or more" );

				made.value = 0;

			} else if ( operation == mark_of ( "<<" ) ) {

				made.value = static_cast < int64_t > ( a << b );

			} else {

				made.value = left.is_unsigned ? static_cast < int64_t > ( a >> b ) : left.value >> b;

			}

			break;

		case mark_of ( "<" ): made.value = is_unsigned ? a < b : left.value < right.value; made.is_unsigned = false; break;
		case mark_of ( ">" ): made.value = is_unsigned ? a > b : left.value > right.value; made.is_unsigned = false; break;
		case mark_of ( "<=" ): made.value = is_unsigned ? a <= b : left.value <= right.value; made.is_unsigned = false; break;
		case mark_of ( ">=" ): made.value = is_unsigned ? a >= b : left.value >= right.value; made.is_unsigned = false; break;
		case mark_of ( "==" ): made.value = a == b; made.is_unsigned = false; break;
		case mark_of ( "!=" ): made.value = a != b; made.is_unsigned = false; break;
		case mark_of ( "&" ): made.value = static_cast < int64_t > ( a & b ); break;
		case mark_of ( "^" ): made.value = static_cast < int64_t > ( a ^ b ); break;
		case mark_of ( "|" ): made.value = static_cast < int64_t > ( a | b ); break;
		default: break;

	}

	return made;

}

code::constant code::constant_unary ( constant_reader& reader ) {

	if ( reader.at >= reader.count ) {

		constant_fail ( reader, constant_state::BROKEN, "the expression ends too early" );

		return constant { };

	}

	if ( reader.nesting >= CONSTANTS_MOST_NESTING ) {

		constant_fail ( reader, constant_state::BROKEN, "the expression is nested too deeply" );

		return constant { };

	}

	bool negate = constant_at_mark ( reader, "-" );
	bool flip = constant_at_mark ( reader, "~" ) || constant_at_name ( reader, "compl" );
	bool invert = constant_at_mark ( reader, "!" ) || constant_at_name ( reader, "not" );

	if ( !negate && !flip && !invert && !constant_at_mark ( reader, "+" ) )
		return constant_primary ( reader );

	reader.at++;
	reader.nesting++;

	constant value = constant_unary ( reader );

	reader.nesting--;

	if ( negate ) {

		if ( !value.is_unsigned && value.value == LATHE_INT64_LEAST && reader.dead == 0 && reader.state == constant_state::CONSTANT )
			constant_fail ( reader, constant_state::BROKEN, "the value overflows a 64-bit integer" );

		value.value = static_cast < int64_t > ( 0 - static_cast < uint64_t > ( value.value ) );

	} else if ( flip ) {

		value.value = ~value.value;

	} else if ( invert ) {

		value.value = value.value == 0 ? 1 : 0;
		value.is_unsigned = false;

	}

	return value;

}

code::constant code::constant_primary ( constant_reader& reader ) {

	const token& one = reader.tokens [ reader.at ];
	constant value;

	if ( one.kind == token_kind::NUMBER ) {

		if ( one.flags & TOKENS_BROKEN ) {

			constant_fail ( reader, constant_state::BROKEN, "malformed number" );

		} else if ( one.flags & TOKENS_FLOATING ) {

			constant_fail ( reader, constant_state::NOT_CONSTANT, "a floating number is not an integer constant" );

		} else {

			number_form form;

			bool fine = number_read ( reader.letters + one.at, one.size, form );

			if ( form.named ) {

				constant_fail ( reader, constant_state::NOT_CONSTANT, "a number with a suffix of its own calls a function" );

			} else if ( fine ) {

				value.value = static_cast < int64_t > ( form.value );
				value.is_unsigned = form.is_unsigned;

			} else {

				constant_fail ( reader, constant_state::BROKEN, form.why );

			}

		}

		reader.at++;

		return value;

	}

	if ( one.kind == token_kind::CHARACTER ) {

		if ( !character_value ( reader.letters + one.at, one.size, value.value ) )
			constant_fail ( reader, constant_state::BROKEN, "the character literal cannot be read" );

		reader.at++;

		return value;

	}

	if ( token_mark ( one, "(" ) ) {

		reader.at++;
		value = constant_conditional ( reader );

		if ( constant_at_mark ( reader, ")" ) )
			reader.at++;
		else
			constant_fail ( reader, constant_state::BROKEN, "expected )" );

		return value;

	}

	if ( one.kind == token_kind::NAME || token_mark ( one, "::" ) )
		return constant_name ( reader );

	if ( one.kind == token_kind::STRING ) {

		reader.at++;
		constant_fail ( reader, constant_state::NOT_CONSTANT, "a string is not an integer constant" );

		return value;

	}

	constant_fail ( reader, constant_state::BROKEN, "expected a value" );

	return value;

}

code::constant code::constant_name ( constant_reader& reader ) {

	constant value;

	if ( constant_at_name ( reader, "true" ) || constant_at_name ( reader, "false" ) ) {

		value.value = constant_at_name ( reader, "true" ) ? 1 : 0;
		reader.at++;

		return value;

	}

	if ( reader.names && reader.names->defined && constant_at_name ( reader, "defined" ) ) {

		reader.at++;

		bool paren = constant_at_mark ( reader, "(" );

		if ( paren )
			reader.at++;

		if ( reader.at < reader.count && reader.tokens [ reader.at ].kind == token_kind::NAME ) {

			const token& asked = reader.tokens [ reader.at ];

			value.value = reader.names->defined ( reader.names->context, reader.letters + asked.at, asked.size ) ? 1 : 0;
			reader.at++;

		} else {

			constant_fail ( reader, constant_state::BROKEN, "defined needs a macro name" );

		}

		if ( paren ) {

			if ( constant_at_mark ( reader, ")" ) )
				reader.at++;
			else
				constant_fail ( reader, constant_state::BROKEN, "expected ) after defined" );

		}

		return value;

	}

	if ( constant_at_name ( reader, "sizeof" ) || constant_at_name ( reader, "alignof" ) || constant_at_name ( reader, "noexcept" ) || constant_at_name ( reader, "typeid" ) ) {

		reader.at++;

		if ( constant_at_mark ( reader, "..." ) )
			reader.at++;

		if ( constant_at_mark ( reader, "(" ) )
			constant_skip_group ( reader, mark_of ( "(" ), mark_of ( ")" ) );

		constant_fail ( reader, constant_state::NOT_CONSTANT, "sizeof and alignof are not evaluated here" );

		return value;

	}

	if ( constant_at_name ( reader, "static_cast" ) ) {

		reader.at++;

		if ( constant_at_mark ( reader, "<" ) )
			constant_skip_group ( reader, mark_of ( "<" ), mark_of ( ">" ) );

		if ( !constant_at_mark ( reader, "(" ) ) {

			constant_fail ( reader, constant_state::BROKEN, "expected ( after static_cast" );

			return value;

		}

		return constant_primary ( reader );

	}

	char name [ CONSTANTS_NAME_MOST ];
	int32_t used = 0;
	bool fits = true;

	auto append = [ & ] ( const char* from, int32_t amount ) {

		if ( used + amount >= CONSTANTS_NAME_MOST ) {

			fits = false;

			return;

		}

		stock::bytes_copy ( name + used, from, amount );
		used += amount;

	};

	if ( constant_at_mark ( reader, "::" ) )
		reader.at++;

	while ( reader.at < reader.count && reader.tokens [ reader.at ].kind == token_kind::NAME ) {

		const token& part = reader.tokens [ reader.at ];

		append ( reader.letters + part.at, part.size );
		reader.at++;

		if ( !constant_at_mark ( reader, "::" ) || reader.at + 1 >= reader.count || reader.tokens [ reader.at + 1 ].kind != token_kind::NAME )
			break;

		append ( "::", 2 );
		reader.at++;

	}

	if ( used == 0 ) {

		constant_fail ( reader, constant_state::BROKEN, "expected a name after ::" );

		return value;

	}

	if ( constant_at_mark ( reader, "(" ) || constant_at_mark ( reader, "{" ) ) {

		bool round = constant_at_mark ( reader, "(" );

		constant_skip_group ( reader, mark_of ( round ? "(" : "{" ), mark_of ( round ? ")" : "}" ) );
		constant_fail ( reader, constant_state::NOT_CONSTANT, "calls are not evaluated" );

		return value;

	}

	if ( !fits || !reader.names || !reader.names->value ) {

		constant_fail ( reader, constant_state::NOT_CONSTANT, "names a value that is not known here" );

		return value;

	}

	constant_state state = reader.names->value ( reader.names->context, name, used, reader.depth + 1, value );

	if ( state == constant_state::BROKEN ) {

		reader.at--;
		constant_fail ( reader, state, "names a constant that cannot be evaluated" );
		reader.at++;

	} else if ( state == constant_state::NOT_CONSTANT ) {

		reader.at--;
		constant_fail ( reader, state, "names a value that is not a known constant" );
		reader.at++;

	}

	return value;

}

stock::text code::constant_write ( constant value ) {

	stock::writer out;

	if ( value.is_unsigned )
		out.natural ( static_cast < uint64_t > ( value.value ) );
	else
		out.number ( value.value );

	return out.take ( );

}