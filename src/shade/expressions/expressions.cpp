#include "shade/expressions/expressions.h"
#include "shade/calls/calls.h"
#include "stock/memory/bytes/bytes.h"

float shade::bits_float ( uint32_t bits ) {

	float value = 0.0f;

	stock::bytes_copy ( &value, &bits, 4 );

	return value;

}

uint32_t shade::float_bits_of ( float value ) {

	uint32_t bits = 0;

	stock::bytes_copy ( &bits, &value, 4 );

	return bits;

}

bool shade::types_same ( const type* a, const type* b ) {

	if ( a == b )
		return true;

	if ( !a || !b || a->kind != b->kind )
		return false;

	if ( a->kind == type_kind::SCALAR || a->kind == type_kind::VECTOR || a->kind == type_kind::MATRIX )
		return a->of == b->of && a->rows == b->rows && a->columns == b->columns;

	if ( a->kind == type_kind::ARRAY )
		return a->count == b->count && types_same ( a->element, b->element );

	return false;

}

shade::node* shade::value_node ( checker& state, const type* of, uint32_t bits, spot where ) {

	node* made = node_new ( *state.memory, node_kind::VALUE, where );

	made->of = of;
	made->bits = bits;
	made->constant = true;

	return made;

}

bool shade::node_known ( const node* of, uint32_t& bits ) {

	if ( !of || !of->constant || !of->of || of->of->kind != type_kind::SCALAR )
		return false;

	bits = of->bits;

	return true;

}

bool shade::fold_convert ( uint32_t bits, scalar from, scalar to, uint32_t& out ) {

	if ( from == to ) {

		out = bits;

		return true;

	}

	double value = 0.0;

	switch ( from ) {

		case scalar::BOOL: value = bits != 0 ? 1.0 : 0.0; break;
		case scalar::INT: value = static_cast < double > ( static_cast < int32_t > ( bits ) ); break;
		case scalar::UINT: value = static_cast < double > ( bits ); break;
		case scalar::FLOAT: value = static_cast < double > ( bits_float ( bits ) ); break;
		default: return false;

	}

	switch ( to ) {

		case scalar::BOOL: out = value != 0.0 ? 1u : 0u; return true;
		case scalar::FLOAT: out = float_bits_of ( static_cast < float > ( value ) ); return true;

		case scalar::INT:

			if ( !( value >= -2147483648.0 && value < 2147483648.0 ) )
				return false;

			out = static_cast < uint32_t > ( static_cast < int32_t > ( value ) );

			return true;

		case scalar::UINT:

			if ( !( value > -1.0 && value < 4294967296.0 ) )
				return false;

			out = static_cast < uint32_t > ( value );

			return true;

		default:

			return false;

	}

}

shade::node* shade::convert_node ( checker& state, node* from, const type* to ) {

	uint32_t bits = 0;
	node* next = from->next;
	spot where = from->where;

	if ( to->kind == type_kind::SCALAR && node_known ( from, bits ) ) {

		uint32_t out = 0;

		if ( fold_convert ( bits, from->of->of, to->of, out ) ) {

			*from = *value_node ( state, to, out, where );
			from->next = next;

			return from;

		}

	}

	node* inner = node_new ( *state.memory, from->kind, where );

	*inner = *from;
	inner->next = nullptr;
	*from = node ( );
	from->kind = node_kind::CONVERT;
	from->where = where;
	from->first = inner;
	from->of = to;
	from->next = next;

	return from;

}

bool shade::convert_to ( checker& state, node*& slot, const type* wanted, bool arithmetic ) {

	const type* have = slot ? slot->of : nullptr;

	if ( !have || !wanted || have->kind == type_kind::BROKEN || wanted->kind == type_kind::BROKEN )
		return true;

	if ( types_same ( have, wanted ) )
		return true;

	if ( slot->kind == node_kind::NUMBER && slot->literal && !slot->real && have->kind == type_kind::SCALAR && wanted->kind == type_kind::SCALAR && wanted->of != scalar::BOOL ) {

		uint32_t out = 0;

		if ( fold_convert ( slot->bits, have->of, wanted->of, out ) ) {

			slot->bits = out;
			slot->of = wanted;
			slot->real = wanted->of == scalar::FLOAT;

			return true;

		}

		fail ( *state.report, slot->where, "the number does not fit %", wanted );

		return false;

	}

	if ( arithmetic && type_is_number ( have ) && type_is_number ( wanted ) && have->kind != type_kind::MATRIX && wanted->kind != type_kind::MATRIX ) {

		bool widen = have->of == wanted->of || ( wanted->of == scalar::FLOAT && ( have->of == scalar::INT || have->of == scalar::UINT ) );
		bool spread = have->rows == wanted->rows || have->rows == 1;

		if ( widen && spread ) {

			if ( have->of != wanted->of )
				slot = convert_node ( state, slot, type_number ( state.types, wanted->of, have->rows ) );

			if ( have->rows != wanted->rows )
				slot = convert_node ( state, slot, wanted );

			return true;

		}

	}

	fail ( *state.report, slot->where, "expected % but found %", wanted, have );

	return false;

}

bool shade::is_lvalue ( const node* of ) {

	if ( !of )
		return false;

	switch ( of->kind ) {

		case node_kind::VARIABLE:

			if ( !of->refers || of->refers->constant )
				return false;

			return of->refers->kind == variable_kind::LOCAL || of->refers->kind == variable_kind::PARAMETER || of->refers->kind == variable_kind::OUTPUT || of->refers->kind == variable_kind::OWN;

		case node_kind::MEMBER:

			return is_lvalue ( of->first );

		case node_kind::INDEX:

			if ( of->first && of->first->of && of->first->of->kind == type_kind::BUFFER )
				return of->first->of->writable;

			return is_lvalue ( of->first );

		case node_kind::SWIZZLE:

			for ( int32_t i = 0; i < of->lane_count; i++ )
				for ( int32_t j = 0; j < i; j++ )
					if ( of->lanes [ i ] == of->lanes [ j ] )
						return false;

			return is_lvalue ( of->first );

		default:

			return false;

	}

}

bool shade::lvalue_check ( checker& state, node* of ) {

	if ( !of || !of->of || of->of->kind == type_kind::BROKEN || is_lvalue ( of ) )
		return true;

	fail ( *state.report, of->where, "this cannot be written to" );

	return false;

}

const shade::type* shade::unify_numbers ( checker& state, node*& left, node*& right, spot where, const char* what ) {

	const type* a = left->of;
	const type* b = right->of;

	if ( !a || !b || a->kind == type_kind::BROKEN || b->kind == type_kind::BROKEN )
		return state.types.broken;

	if ( !type_is_number ( a ) || !type_is_number ( b ) || a->kind == type_kind::MATRIX || b->kind == type_kind::MATRIX ) {

		fail ( *state.report, where, "% needs numbers, not % and %", what, a, b );

		return state.types.broken;

	}

	if ( a->of != b->of ) {

		bool left_literal = left->kind == node_kind::NUMBER && left->literal && !left->real;
		bool right_literal = right->kind == node_kind::NUMBER && right->literal && !right->real;

		if ( left_literal && !right_literal ) {

			if ( !convert_to ( state, left, type_number ( state.types, b->of, 1 ), false ) )
				return state.types.broken;

		} else if ( right_literal ) {

			if ( !convert_to ( state, right, type_number ( state.types, a->of, 1 ), false ) )
				return state.types.broken;

		} else if ( a->of == scalar::FLOAT ) {

			right = convert_node ( state, right, type_number ( state.types, scalar::FLOAT, b->rows ) );

		} else if ( b->of == scalar::FLOAT ) {

			left = convert_node ( state, left, type_number ( state.types, scalar::FLOAT, a->rows ) );

		} else {

			fail ( *state.report, where, "% mixes % and %; convert one with int ( ) or uint ( )", what, a, b );

			return state.types.broken;

		}

		a = left->of;
		b = right->of;

	}

	if ( a->rows == b->rows )
		return a;

	if ( a->rows == 1 ) {

		left = convert_node ( state, left, b );

		return b;

	}

	if ( b->rows == 1 ) {

		right = convert_node ( state, right, a );

		return a;

	}

	fail ( *state.report, where, "% needs the same sizes, not % and %", what, a, b );

	return state.types.broken;

}

bool shade::fold_binary ( token_kind operation, uint32_t a, uint32_t b, scalar of, uint32_t& out ) {

	if ( of == scalar::FLOAT ) {

		float x = bits_float ( a );
		float y = bits_float ( b );

		switch ( operation ) {

			case token_kind::PLUS: out = float_bits_of ( x + y ); return true;
			case token_kind::MINUS: out = float_bits_of ( x - y ); return true;
			case token_kind::STAR: out = float_bits_of ( x * y ); return true;
			case token_kind::SLASH: out = float_bits_of ( x / y ); return true;
			case token_kind::LESS: out = x < y; return true;
			case token_kind::GREATER: out = x > y; return true;
			case token_kind::LESS_EQUAL: out = x <= y; return true;
			case token_kind::GREATER_EQUAL: out = x >= y; return true;
			case token_kind::EQUAL_EQUAL: out = x == y; return true;
			case token_kind::BANG_EQUAL: out = x != y; return true;
			default: return false;

		}

	}

	bool signed_kind = of == scalar::INT;
	int32_t x = static_cast < int32_t > ( a );
	int32_t y = static_cast < int32_t > ( b );

	switch ( operation ) {

		case token_kind::PLUS: out = a + b; return true;
		case token_kind::MINUS: out = a - b; return true;
		case token_kind::STAR: out = a * b; return true;

		case token_kind::SLASH:
		case token_kind::PERCENT:

			if ( b == 0 || ( signed_kind && x == static_cast < int32_t > ( 0x80000000u ) && y == -1 ) )
				return false;

			if ( operation == token_kind::SLASH )
				out = signed_kind ? static_cast < uint32_t > ( x / y ) : a / b;
			else
				out = signed_kind ? static_cast < uint32_t > ( x % y ) : a % b;

			return true;

		case token_kind::LESS: out = signed_kind ? x < y : a < b; return true;
		case token_kind::GREATER: out = signed_kind ? x > y : a > b; return true;
		case token_kind::LESS_EQUAL: out = signed_kind ? x <= y : a <= b; return true;
		case token_kind::GREATER_EQUAL: out = signed_kind ? x >= y : a >= b; return true;
		case token_kind::EQUAL_EQUAL: out = a == b; return true;
		case token_kind::BANG_EQUAL: out = a != b; return true;
		case token_kind::AND_AND: out = ( a != 0 && b != 0 ) ? 1u : 0u; return true;
		case token_kind::BAR_BAR: out = ( a != 0 || b != 0 ) ? 1u : 0u; return true;
		case token_kind::AMPERSAND: out = a & b; return true;
		case token_kind::BAR: out = a | b; return true;
		case token_kind::CARET: out = a ^ b; return true;
		case token_kind::SHIFT_LEFT: out = b < 32 ? a << b : 0u; return b < 32;
		case token_kind::SHIFT_RIGHT: out = signed_kind ? static_cast < uint32_t > ( x >> ( b & 31 ) ) : a >> ( b & 31 ); return b < 32;
		default: return false;

	}

}

const shade::type* shade::check_binary ( checker& state, node*& slot ) {

	node* made = slot;
	const type* a = check_expression ( state, made->first );
	const type* b = check_expression ( state, made->second );

	if ( a->kind == type_kind::BROKEN || b->kind == type_kind::BROKEN )
		return made->of = state.types.broken;

	made->of = binary_result ( state, made, a, b );
	fold_node ( state, slot );

	return made->of;

}

const shade::type* shade::binary_result ( checker& state, node* made, const type* a, const type* b ) {

	token_kind operation = made->operation;

	switch ( operation ) {

		case token_kind::STAR:

			if ( a->kind == type_kind::MATRIX || b->kind == type_kind::MATRIX )
				return matrix_product ( state, made, a, b );

			return unify_numbers ( state, made->first, made->second, made->where, "*" );

		case token_kind::PLUS:
		case token_kind::MINUS:
		case token_kind::SLASH:

			if ( a->kind == type_kind::MATRIX && ( types_same ( a, b ) || ( operation == token_kind::SLASH && b->kind == type_kind::SCALAR && type_is_number ( b ) ) ) ) {

				if ( operation == token_kind::SLASH )
					convert_to ( state, made->second, type_number ( state.types, scalar::FLOAT, 1 ), true );

				return a;

			}

			return unify_numbers ( state, made->first, made->second, made->where, operation == token_kind::PLUS ? "+" : operation == token_kind::MINUS ? "-" : "/" );

		case token_kind::PERCENT: {

			const type* result = unify_numbers ( state, made->first, made->second, made->where, "%" );

			if ( result->kind == type_kind::BROKEN || type_is_whole ( result ) )
				return result;

			fail ( *state.report, made->where, "% works on whole numbers; use mod ( ) or fmod ( ) for floats", "%" );

			return state.types.broken;

		}

		case token_kind::AMPERSAND:
		case token_kind::BAR:
		case token_kind::CARET: {

			const type* result = unify_numbers ( state, made->first, made->second, made->where, "a bit operation" );

			if ( result->kind == type_kind::BROKEN || type_is_whole ( result ) )
				return result;

			fail ( *state.report, made->where, "bit operations work on int and uint, not %", result );

			return state.types.broken;

		}

		case token_kind::SHIFT_LEFT:
		case token_kind::SHIFT_RIGHT:
			return shift_result ( state, made, a, b );

		case token_kind::EQUAL_EQUAL:
		case token_kind::BANG_EQUAL:

			return type_is_truth ( a ) && types_same ( a, b ) ? type_number ( state.types, scalar::BOOL, a->rows ) : comparison_result ( state, made );

		case token_kind::LESS:
		case token_kind::GREATER:
		case token_kind::LESS_EQUAL:
		case token_kind::GREATER_EQUAL:
			return comparison_result ( state, made );

		case token_kind::AND_AND:
		case token_kind::BAR_BAR:

			if ( a->kind == type_kind::SCALAR && a->of == scalar::BOOL && b->kind == type_kind::SCALAR && b->of == scalar::BOOL )
				return a;

			fail ( *state.report, made->where, "&& and || need two bools, not % and %", a, b );

			return state.types.broken;

		default:

			fail ( *state.report, made->where, "this operator is not known here" );

			return state.types.broken;

	}

}

const shade::type* shade::comparison_result ( checker& state, node* made ) {

	const type* result = unify_numbers ( state, made->first, made->second, made->where, "a comparison" );

	return result->kind == type_kind::BROKEN ? result : type_number ( state.types, scalar::BOOL, result->rows );

}

const shade::type* shade::matrix_product ( checker& state, node* made, const type* a, const type* b ) {

	const type* real = type_number ( state.types, scalar::FLOAT, 1 );
	const type* result = nullptr;

	if ( a->kind == type_kind::MATRIX && b->kind == type_kind::VECTOR && b->of == scalar::FLOAT && a->columns == b->rows )
		result = type_number ( state.types, scalar::FLOAT, a->rows );
	else if ( a->kind == type_kind::VECTOR && b->kind == type_kind::MATRIX && a->of == scalar::FLOAT && a->rows == b->rows )
		result = type_number ( state.types, scalar::FLOAT, b->columns );
	else if ( a->kind == type_kind::MATRIX && b->kind == type_kind::MATRIX && a->columns == b->rows )
		result = type_matrix ( state.types, a->rows, b->columns );
	else if ( a->kind == type_kind::MATRIX && b->kind == type_kind::SCALAR && type_is_number ( b ) && convert_to ( state, made->second, real, true ) )
		result = a;
	else if ( b->kind == type_kind::MATRIX && a->kind == type_kind::SCALAR && type_is_number ( a ) && convert_to ( state, made->first, real, true ) )
		result = b;

	if ( !result || result->kind == type_kind::BROKEN ) {

		fail ( *state.report, made->where, "% * % does not fit together", a, b );

		return state.types.broken;

	}

	made->label = slice { "matrix", 6 };

	return result;

}

const shade::type* shade::shift_result ( checker& state, node* made, const type* a, const type* b ) {

	if ( !type_is_whole ( a ) || !type_is_whole ( b ) ) {

		fail ( *state.report, made->where, "shifts work on int and uint, not % and %", a, b );

		return state.types.broken;

	}

	if ( made->second->kind == node_kind::NUMBER && made->second->literal )
		convert_to ( state, made->second, type_number ( state.types, a->of, 1 ), false );

	if ( b->rows == 1 && a->rows > 1 )
		made->second = convert_node ( state, made->second, type_number ( state.types, made->second->of->of, a->rows ) );

	return a;

}

void shade::fold_node ( checker& state, node*& slot ) {

	node* made = slot;
	uint32_t x = 0;
	uint32_t y = 0;
	uint32_t out = 0;

	if ( made->of->kind != type_kind::SCALAR || !node_known ( made->first, x ) )
		return;

	node* kept = nullptr;

	if ( made->operation == token_kind::AND_AND || made->operation == token_kind::BAR_BAR ) {

		bool decided = made->operation == token_kind::AND_AND ? x == 0 : x != 0;

		kept = decided ? value_node ( state, made->of, x != 0 ? 1u : 0u, made->where ) : made->second;

	} else if ( node_known ( made->second, y ) && fold_binary ( made->operation, x, y, made->first->of->of, out ) ) {

		kept = value_node ( state, made->of, out, made->where );

	}

	if ( !kept )
		return;

	kept->next = made->next;
	slot = kept;

}

const shade::type* shade::check_unary ( checker& state, node*& slot ) {

	node* made = slot;
	const type* a = check_expression ( state, made->first );
	uint32_t bits = 0;

	if ( a->kind == type_kind::BROKEN )
		return made->of = a;

	switch ( made->operation ) {

		case token_kind::MINUS:
		case token_kind::PLUS:

			if ( !type_is_number ( a ) ) {

				fail ( *state.report, made->where, "a sign goes on numbers, not %", a );

				return made->of = state.types.broken;

			}

			if ( made->operation == token_kind::MINUS && a->kind == type_kind::SCALAR && node_known ( made->first, bits ) ) {

				uint32_t out = a->of == scalar::FLOAT ? ( bits ^ 0x80000000u ) : 0u - bits;
				node* folded = value_node ( state, a, out, made->where );

				if ( made->first->kind == node_kind::NUMBER && made->first->literal ) {

					folded->kind = node_kind::NUMBER;
					folded->literal = true;
					folded->real = made->first->real;

				}

				folded->next = made->next;
				slot = folded;

			}

			return slot->of = a;

		case token_kind::BANG:

			if ( a->kind != type_kind::SCALAR || a->of != scalar::BOOL ) {

				fail ( *state.report, made->where, "! goes on a bool, not %", a );

				return made->of = state.types.broken;

			}

			if ( node_known ( made->first, bits ) ) {

				node* folded = value_node ( state, a, bits ? 0u : 1u, made->where );

				folded->next = made->next;
				slot = folded;

			}

			return slot->of = a;

		case token_kind::TILDE:

			if ( !type_is_whole ( a ) ) {

				fail ( *state.report, made->where, "~ goes on int or uint, not %", a );

				return made->of = state.types.broken;

			}

			return made->of = a;

		default:

			return made->of = state.types.broken;

	}

}

const shade::type* shade::check_assign ( checker& state, node*& slot ) {

	node* made = slot;
	const type* left = check_expression ( state, made->first );
	const type* right = check_expression ( state, made->second );

	if ( left->kind == type_kind::BROKEN || right->kind == type_kind::BROKEN )
		return made->of = state.types.broken;

	lvalue_check ( state, made->first );

	if ( made->operation == token_kind::ASSIGN ) {

		convert_to ( state, made->second, left, false );

		return made->of = left;

	}

	if ( made->operation == token_kind::STAR_ASSIGN && left->kind == type_kind::MATRIX && right->kind == type_kind::MATRIX && left->columns == right->rows && right->rows == right->columns )
		return made->of = left;

	if ( !type_is_number ( left ) || left->kind == type_kind::MATRIX ) {

		fail ( *state.report, made->where, "compound assignment needs a number, not %", left );

		return made->of = state.types.broken;

	}

	bool whole_only = made->operation == token_kind::PERCENT_ASSIGN || made->operation == token_kind::AND_ASSIGN || made->operation == token_kind::OR_ASSIGN || made->operation == token_kind::XOR_ASSIGN || made->operation == token_kind::SHIFT_LEFT_ASSIGN || made->operation == token_kind::SHIFT_RIGHT_ASSIGN;

	if ( whole_only && !type_is_whole ( left ) ) {

		fail ( *state.report, made->where, "this assignment works on int and uint, not %", left );

		return made->of = state.types.broken;

	}

	convert_to ( state, made->second, left, true );

	return made->of = left;

}

const shade::type* shade::check_step ( checker& state, node*& slot ) {

	node* made = slot;
	const type* a = check_expression ( state, made->first );

	if ( a->kind == type_kind::BROKEN )
		return made->of = a;

	if ( a->kind != type_kind::SCALAR || !type_is_number ( a ) ) {

		fail ( *state.report, made->where, "++ and -- work on number scalars, not %", a );

		return made->of = state.types.broken;

	}

	lvalue_check ( state, made->first );

	return made->of = a;

}

const shade::type* shade::check_choose ( checker& state, node*& slot ) {

	node* made = slot;
	const type* test = check_expression ( state, made->first );
	const type* a = check_expression ( state, made->second );
	const type* b = check_expression ( state, made->third );
	uint32_t bits = 0;

	if ( test->kind == type_kind::BROKEN || a->kind == type_kind::BROKEN || b->kind == type_kind::BROKEN )
		return made->of = state.types.broken;

	if ( test->kind != type_kind::SCALAR || test->of != scalar::BOOL )
		fail ( *state.report, made->first->where, "the test of ? : must be a bool, not %", test );

	const type* result = a;

	if ( !types_same ( a, b ) ) {

		if ( type_is_number ( a ) && type_is_number ( b ) )
			result = unify_numbers ( state, made->second, made->third, made->where, "? :" );
		else
			fail ( *state.report, made->where, "both sides of ? : must have one type, not % and %", a, b );

	}

	made->of = result;

	if ( node_known ( made->first, bits ) ) {

		node* taken = bits ? made->second : made->third;

		taken->next = made->next;
		slot = taken;

	}

	return result;

}

const shade::type* shade::check_name ( checker& state, node*& slot ) {

	node* made = slot;
	variable* found = scope_find ( state, made->name );

	if ( !found ) {

		if ( function_find ( state, made->name ) )
			fail ( *state.report, made->where, "% is a function; call it with ( )", made->name );
		else
			fail ( *state.report, made->where, "unknown name %", made->name );

		return made->of = state.types.broken;

	}

	found->used = true;

	if ( found->known && found->of && found->of->kind == type_kind::SCALAR ) {

		node* folded = value_node ( state, found->of, found->value, made->where );

		folded->next = made->next;
		folded->refers = found;
		slot = folded;

		return folded->of;

	}

	made->kind = node_kind::VARIABLE;
	made->refers = found;

	return made->of = found->of;

}

int32_t shade::swizzle_lane ( char letter, int32_t& set ) {

	const char* sets [ 2 ] = { "xyzw", "rgba" };

	for ( int32_t s = 0; s < 2; s++ ) {

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( sets [ s ] [ i ] != letter )
				continue;

			if ( set >= 0 && set != s )
				return -1;

			set = s;

			return i;

		}

	}

	return -1;

}

const shade::type* shade::check_member ( checker& state, node*& slot ) {

	node* made = slot;
	const type* base = check_expression ( state, made->first );

	if ( base->kind == type_kind::BROKEN )
		return made->of = base;

	if ( base->kind == type_kind::VECTOR || base->kind == type_kind::SCALAR ) {

		int32_t set = -1;

		if ( made->name.size < 1 || made->name.size > 4 ) {

			fail ( *state.report, made->where, "a swizzle has one to four letters" );

			return made->of = state.types.broken;

		}

		for ( int32_t i = 0; i < made->name.size; i++ ) {

			int32_t lane = swizzle_lane ( made->name.letters [ i ], set );

			if ( lane < 0 || lane >= base->rows ) {

				fail ( *state.report, made->where, "% has no part %", base, made->name );

				return made->of = state.types.broken;

			}

			made->lanes [ i ] = lane;

		}

		made->lane_count = made->name.size;
		made->kind = node_kind::SWIZZLE;

		return made->of = type_number ( state.types, base->of, made->lane_count );

	}

	if ( base->kind == type_kind::STRUCTURE || base->kind == type_kind::BLOCK ) {

		const field* found = type_field ( base, made->name );

		if ( !found ) {

			fail ( *state.report, made->where, "% has no member %", base, made->name );

			return made->of = state.types.broken;

		}

		made->index = found->index;

		return made->of = found->of;

	}

	fail ( *state.report, made->where, "% has no members", base );

	return made->of = state.types.broken;

}

const shade::type* shade::check_index ( checker& state, node*& slot ) {

	node* made = slot;
	const type* base = check_expression ( state, made->first );
	const type* at = check_expression ( state, made->second );
	uint32_t bits = 0;

	if ( base->kind == type_kind::BROKEN || at->kind == type_kind::BROKEN )
		return made->of = state.types.broken;

	if ( made->second->kind == node_kind::NUMBER && made->second->literal )
		convert_to ( state, made->second, type_number ( state.types, scalar::INT, 1 ), false );

	at = made->second->of;

	if ( at->kind != type_kind::SCALAR || !type_is_whole ( at ) ) {

		fail ( *state.report, made->second->where, "an index must be an int or a uint, not %", at );

		return made->of = state.types.broken;

	}

	int32_t limit = 0;
	const type* result = state.types.broken;

	switch ( base->kind ) {

		case type_kind::ARRAY: limit = base->count; result = base->element; break;
		case type_kind::VECTOR: limit = base->rows; result = type_number ( state.types, base->of, 1 ); break;
		case type_kind::MATRIX: limit = base->columns; result = type_column ( state.types, base ); break;
		case type_kind::BUFFER: limit = 0; result = base->element; break;

		default:

			fail ( *state.report, made->where, "% cannot be indexed", base );

			return made->of = state.types.broken;

	}

	if ( limit > 0 && node_known ( made->second, bits ) && ( static_cast < int32_t > ( bits ) < 0 || static_cast < int32_t > ( bits ) >= limit ) )
		fail ( *state.report, made->second->where, "index % is outside % ( 0 to % )", static_cast < int32_t > ( bits ), base, limit - 1 );

	return made->of = result;

}

const shade::type* shade::check_construct ( checker& state, node*& slot, const type* made_type ) {

	node* made = slot;
	int32_t count = 0;
	bool broken = false;

	for ( node** at = &made->first; *at; at = &( *at )->next ) {

		broken = check_expression ( state, *at )->kind == type_kind::BROKEN || broken;
		count++;

	}

	if ( broken )
		return made->of = state.types.broken;

	made->kind = node_kind::CONSTRUCT;
	made->of = made_type;

	bool good = false;

	switch ( made_type->kind ) {

		case type_kind::SCALAR: good = construct_scalar ( state, slot, count ); break;
		case type_kind::VECTOR: good = construct_vector ( state, slot, count ); break;
		case type_kind::MATRIX: good = construct_matrix ( state, made, count ); break;
		case type_kind::STRUCTURE: good = construct_structure ( state, made, count ); break;
		default: fail ( *state.report, made->where, "% cannot be made with ( )", made_type ); break;

	}

	return good ? made_type : made->of = state.types.broken;

}

bool shade::construct_scalar ( checker& state, node*& slot, int32_t count ) {

	node* made = slot;

	if ( count != 1 || made->first->of->kind != type_kind::SCALAR ) {

		fail ( *state.report, made->where, "% takes one scalar", made->of );

		return false;

	}

	node* converted = convert_node ( state, made->first, made->of );

	converted->next = made->next;
	slot = converted;

	return true;

}

bool shade::construct_vector ( checker& state, node*& slot, int32_t count ) {

	node* made = slot;
	const type* wanted = made->of;

	if ( count == 1 && made->first->of->kind == type_kind::SCALAR ) {

		node* inner = made->first;

		if ( inner->of->of != wanted->of )
			inner = convert_node ( state, inner, type_number ( state.types, wanted->of, 1 ) );

		node* spread = convert_node ( state, inner, wanted );

		spread->next = made->next;
		slot = spread;

		return true;

	}

	int32_t parts = 0;

	for ( node* each = made->first; each; each = each->next ) {

		if ( each->of->kind == type_kind::SCALAR || each->of->kind == type_kind::VECTOR )
			parts += each->of->rows;
		else if ( each->of->kind == type_kind::MATRIX )
			parts += each->of->rows * each->of->columns;

	}

	if ( parts != wanted->rows ) {

		fail ( *state.report, made->where, "% needs % parts, not %", wanted, wanted->rows, parts );

		return false;

	}

	for ( node** at = &made->first; *at; at = &( *at )->next ) {

		const type* each = ( *at )->of;

		if ( each->kind == type_kind::MATRIX ) {

			fail ( *state.report, ( *at )->where, "a matrix cannot go into %", wanted );

			return false;

		}

		if ( each->of != wanted->of )
			*at = convert_node ( state, *at, type_number ( state.types, wanted->of, each->rows ) );

	}

	return true;

}

bool shade::construct_matrix ( checker& state, node* made, int32_t count ) {

	const type* wanted = made->of;

	if ( count == 1 && made->first->of->kind == type_kind::MATRIX ) {

		made->label = slice { "resize", 6 };

		return true;

	}

	const type* column = type_column ( state.types, wanted );
	bool columns = count == wanted->columns;

	for ( node** at = &made->first; *at && columns; at = &( *at )->next ) {

		columns = ( *at )->of->kind == type_kind::VECTOR && ( *at )->of->rows == wanted->rows;

		if ( columns && ( *at )->of->of != scalar::FLOAT )
			*at = convert_node ( state, *at, column );

	}

	if ( columns )
		return true;

	bool numbers = count == wanted->rows * wanted->columns;

	for ( node** at = &made->first; *at && numbers; at = &( *at )->next ) {

		numbers = ( *at )->of->kind == type_kind::SCALAR;

		if ( numbers )
			convert_to ( state, *at, type_number ( state.types, scalar::FLOAT, 1 ), true );

	}

	if ( !numbers ) {

		fail ( *state.report, made->where, "% takes % columns or % numbers", wanted, wanted->columns, wanted->rows * wanted->columns );

		return false;

	}

	made->label = slice { "scalars", 7 };

	return true;

}

bool shade::construct_structure ( checker& state, node* made, int32_t count ) {

	const type* wanted = made->of;

	if ( count != wanted->field_count ) {

		fail ( *state.report, made->where, "% has % members, not %", wanted, wanted->field_count, count );

		return false;

	}

	int32_t i = 0;

	for ( node** at = &made->first; *at; at = &( *at )->next )
		convert_to ( state, *at, wanted->fields [ i++ ].of, false );

	return true;

}

const shade::type* shade::check_invoke ( checker& state, node*& slot ) {

	node* made = slot;
	int32_t count = 0;
	bool broken = false;

	for ( node** at = &made->first; *at; at = &( *at )->next ) {

		broken = check_expression ( state, *at )->kind == type_kind::BROKEN || broken;
		count++;

	}

	if ( broken )
		return made->of = state.types.broken;

	function* best = nullptr;
	int32_t best_score = 1 << 30;
	int32_t ties = 0;

	for ( function* each = state.functions; each; each = each->next ) {

		if ( each->entry || !slice_same ( each->name, made->name ) || each->parameter_count != count )
			continue;

		int32_t score = 0;
		int32_t i = 0;

		for ( node* argument = made->first; argument && score >= 0; argument = argument->next, i++ ) {

			const type* wanted = each->parameters [ i ]->of;

			if ( types_same ( argument->of, wanted ) )
				continue;

			if ( argument->kind == node_kind::NUMBER && argument->literal && !argument->real && wanted->kind == type_kind::SCALAR && wanted->of != scalar::BOOL )
				score += 1;
			else
				score = -1;

		}

		if ( score < 0 )
			continue;

		if ( score < best_score ) {

			best = each;
			best_score = score;
			ties = 0;

		} else if ( score == best_score ) {

			ties++;

		}

	}

	if ( !best ) {

		fail ( *state.report, made->where, "no % takes these arguments", made->name );

		return made->of = state.types.broken;

	}

	if ( ties > 0 )
		fail ( *state.report, made->where, "more than one % fits these arguments", made->name );

	int32_t i = 0;

	for ( node** at = &made->first; *at; at = &( *at )->next, i++ ) {

		variable* parameter = best->parameters [ i ];

		convert_to ( state, *at, parameter->of, false );

		if ( parameter->mode != passing::IN && !is_lvalue ( *at ) )
			fail ( *state.report, ( *at )->where, "an out or inout argument must be something that can be written" );

	}

	made->kind = node_kind::INVOKE;
	made->callee = best;
	best->used = true;

	if ( state.current ) {

		state.calls_from.push ( state.current );
		state.calls_to.push ( best );

	}

	return made->of = best->returns;

}

const shade::type* shade::check_call ( checker& state, node*& slot ) {

	node* made = slot;
	type* structure = nullptr;

	for ( type* each = state.structures; each; each = each->next )
		if ( slice_same ( each->name, made->name ) )
			structure = each;

	const type* plain = structure ? structure : type_plain_named ( state.types, made->name );

	if ( plain && plain->kind != type_kind::NOTHING )
		return check_construct ( state, slot, plain );

	intrinsic which = intrinsic_named ( made->name );

	if ( which != intrinsic::NONE && !function_find ( state, made->name ) )
		return intrinsic_check ( state, slot, which );

	if ( function_find ( state, made->name ) )
		return check_invoke ( state, slot );

	fail ( *state.report, made->where, "unknown function %", made->name );

	return made->of = state.types.broken;

}

const shade::type* shade::check_list ( checker& state, node*& slot, const type* wanted ) {

	node* made = slot;
	int32_t count = nodes_count ( made->first );

	made->of = wanted;

	if ( wanted->kind == type_kind::ARRAY ) {

		if ( count != wanted->count ) {

			fail ( *state.report, made->where, "% needs % items, not %", wanted, wanted->count, count );

			return made->of = state.types.broken;

		}

		for ( node** at = &made->first; *at; at = &( *at )->next ) {

			if ( ( *at )->kind == node_kind::LIST )
				check_list ( state, *at, wanted->element );
			else if ( check_expression ( state, *at )->kind != type_kind::BROKEN )
				convert_to ( state, *at, wanted->element, false );

		}

		return wanted;

	}

	if ( wanted->kind == type_kind::STRUCTURE ) {

		if ( count != wanted->field_count ) {

			fail ( *state.report, made->where, "% has % members, not %", wanted, wanted->field_count, count );

			return made->of = state.types.broken;

		}

		int32_t i = 0;

		for ( node** at = &made->first; *at; at = &( *at )->next, i++ ) {

			if ( ( *at )->kind == node_kind::LIST )
				check_list ( state, *at, wanted->fields [ i ].of );
			else if ( check_expression ( state, *at )->kind != type_kind::BROKEN )
				convert_to ( state, *at, wanted->fields [ i ].of, false );

		}

		return wanted;

	}

	fail ( *state.report, made->where, "{ } lists give arrays and structs, not %", wanted );

	return made->of = state.types.broken;

}

const shade::type* shade::check_expression ( checker& state, node*& slot ) {

	if ( !slot )
		return state.types.broken;

	if ( ++state.depth > CHECKER_DEPTH_MOST ) {

		state.depth--;
		fail ( *state.report, slot->where, "the expression is nested too deeply" );

		return slot->of = state.types.broken;

	}

	const type* result = state.types.broken;
	node* made = slot;

	switch ( made->kind ) {

		case node_kind::NUMBER:

			made->constant = true;

			if ( made->real )
				result = type_number ( state.types, scalar::FLOAT, 1 );
			else if ( made->whole_unsigned )
				result = type_number ( state.types, scalar::UINT, 1 );
			else if ( made->bits > 0x7FFFFFFFu )
				fail ( *state.report, made->where, "% does not fit an int; add u for a uint", static_cast < int64_t > ( made->bits ) );
			else
				result = type_number ( state.types, scalar::INT, 1 );

			made->of = result;

			break;

		case node_kind::TRUTH:

			made->constant = true;
			result = made->of = type_number ( state.types, scalar::BOOL, 1 );

			break;

		case node_kind::VALUE:
		case node_kind::VARIABLE:
		case node_kind::CONVERT:
		case node_kind::CONSTRUCT:
		case node_kind::SWIZZLE:
		case node_kind::INTRINSIC:
		case node_kind::INVOKE:

			result = made->of ? made->of : state.types.broken;

			break;

		case node_kind::NAME: result = check_name ( state, slot ); break;
		case node_kind::UNARY: result = check_unary ( state, slot ); break;
		case node_kind::BINARY: result = check_binary ( state, slot ); break;
		case node_kind::ASSIGN: result = check_assign ( state, slot ); break;
		case node_kind::STEP: result = check_step ( state, slot ); break;
		case node_kind::CHOOSE: result = check_choose ( state, slot ); break;
		case node_kind::CALL: result = check_call ( state, slot ); break;
		case node_kind::INDEX: result = check_index ( state, slot ); break;
		case node_kind::MEMBER: result = check_member ( state, slot ); break;

		case node_kind::LIST:

			fail ( *state.report, made->where, "a { } list only gives a variable its first value" );
			made->of = state.types.broken;

			break;

		default:

			made->of = state.types.broken;

			break;

	}

	state.depth--;

	return result ? result : state.types.broken;

}