#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"
#include "code/compile/middle/optimize/optimize.h"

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
	expressions_uncertain ( t, 1 );

	operand right = expressions_binary ( t, least );

	expressions_uncertain ( t, -1 );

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

	bool wide = types_builtin_size ( t.types, type ) == 8;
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

	double made = optimize_real_made ( op, a, b );

	return single && made == made ? static_cast < double > ( static_cast < float > ( made ) ) : made;

}

code::operand code::expressions_arithmetic ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	if ( broad_vectors_is ( t, given_left.type ) || broad_vectors_is ( t, given_right.type ) )
		return broad_vectors_binary ( t, mark, given_left, given_right, false, place );

	if ( vectors_is ( t, given_left.type ) || vectors_is ( t, given_right.type ) )
		return vectors_binary ( t, mark, given_left, given_right, false, place );

	if ( complex_part ( t, given_left.type ) != 0 || complex_part ( t, given_right.type ) != 0 )
		return complex_arithmetic ( t, mark, given_left, given_right, place );

	operand left = bitfields_promoted ( t, given_left );
	operand right = bitfields_promoted ( t, given_right );
	bool left_pointer = types_is_pointer ( t.types, left.type );
	bool right_pointer = types_is_pointer ( t.types, right.type );
	bool plus = mark == mark_of ( "+" );
	bool minus = mark == mark_of ( "-" );

	if ( ( left_pointer || right_pointer ) && ( plus || minus ) ) {

		if ( left_pointer && right_pointer ) {

			int32_t one = types_at ( t.types, left.type ).base;
			int32_t other = types_at ( t.types, right.type ).base;

			if ( !minus || !( convert_same_unqualified ( t, one, other ) || ( t.c_year > 0 && convert_as_c_does ( t, one, other ) ) ) ) {

				read_problem ( t, place, "two pointers can only be subtracted, and only with the same type" );

				return expressions_bad ( );

			}

			int32_t pointee = types_at ( t.types, left.type ).base;
			int64_t size = c_step ( t, pointee );
			int32_t from = convert_materialize ( t, left );
			int32_t difference = lower_add ( t, ir_op::SUB, ir_type::I64, from, convert_materialize ( t, right ) );
			operand made;

			made.kind = operand_kind::VALUE;
			made.type = types_distance_type ( t.types );
			made.value = size > 1 || counted_is ( t, pointee ) ? lower_add ( t, ir_op::DIV_S, ir_type::I64, difference, counted_size ( t, pointee ) ) : difference;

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
		bool counted = counted_is ( t, pointee );
		int64_t size = counted ? 0 : c_step ( t, pointee );

		if ( size <= 0 && !counted ) {

			read_problem ( t, place, "this pointer's type has no size to step by" );

			return expressions_bad ( );

		}

		operand wide = convert_arithmetic ( t, offset, types_builtin ( type_kind::LLONG ) );

		if ( pointer.kind == operand_kind::CONSTANT && wide.kind == operand_kind::CONSTANT && !counted ) {

			operand made = pointer;

			made.number = pointer.number + ( minus ? -wide.number : wide.number ) * size;
			made.lvalue = false;

			return made;

		}

		int32_t step = counted ? lower_add ( t, ir_op::MUL, ir_type::I64, convert_materialize ( t, wide ), counted_size ( t, pointee ) ) : wide.kind == operand_kind::CONSTANT ? lower_constant ( t, ir_type::I64, wide.number * size ) : size == 1 ? wide.value : lower_add ( t, ir_op::MUL, ir_type::I64, wide.value, lower_constant ( t, ir_type::I64, size ) );
		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_unqualified ( t.types, pointer.type );
		made.value = lower_add ( t, minus ? ir_op::SUB : ir_op::ADD, ir_type::I64, convert_materialize ( t, pointer ), step );

		return made;

	}

	bool left_ok = convert_counts ( t, left.type );
	bool right_ok = convert_counts ( t, right.type );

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
	if ( sized_is ( t, common ) ) {

		operand first = sized_open ( t, convert_arithmetic ( t, left, common ) );
		operand second = shift ? convert_arithmetic ( t, right, types_builtin ( type_kind::INT ) ) : sized_open ( t, convert_arithmetic ( t, right, common ) );
		operand worked = expressions_arithmetic ( t, mark, first, second, place );

		return expressions_is_bad ( worked ) ? worked : convert_arithmetic ( t, worked, common );

	}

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

	if ( a.kind == operand_kind::CONSTANT && b.kind == operand_kind::CONSTANT && lower_type ( t, common ) != ir_type::I128 ) {

		if ( longs_is ( t, common ) ) {

			long_real first = longs_of ( t, a );
			long_real second = longs_of ( t, b );
			long_real made = long_reals_made ( op, first, second );

			if ( first.kind != long_real_kind::NONE && second.kind != long_real_kind::NONE && made.kind == long_real_kind::NONE )
				made.negative = t.module.processor != os::processor_kind::ARM64;

			return longs_constant ( t, common, made );

		}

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
	int32_t first = convert_materialize ( t, a );

	made.value = lower_add ( t, op, type, first, convert_materialize ( t, shift ? convert_arithmetic ( t, b, common ) : b ) );

	return made;

}

void code::expressions_same_record ( translation& t, operand& left, operand& right, int32_t place ) {

	if ( !types_is_pointer ( t.types, left.type ) || !types_is_pointer ( t.types, right.type ) )
		return;

	int32_t first = types_unqualified ( t.types, types_at ( t.types, left.type ).base );
	int32_t second = types_unqualified ( t.types, types_at ( t.types, right.type ).base );

	if ( first == second || !types_is_record ( t.types, first ) || !types_is_record ( t.types, second ) )
		return;

	int32_t to_first = types_pointer ( t.types, types_qualified ( t.types, first, TYPES_CONST | TYPES_VOLATILE ) );
	int32_t to_second = types_pointer ( t.types, types_qualified ( t.types, second, TYPES_CONST | TYPES_VOLATILE ) );

	if ( convert_standard_rank ( t, left, to_second ) != CONVERT_NONE )
		left = convert_to ( t, left, to_second, place, false );
	else if ( convert_standard_rank ( t, right, to_first ) != CONVERT_NONE )
		right = convert_to ( t, right, to_first, place, false );

}

code::operand code::expressions_compare ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, int32_t place ) {

	if ( broad_vectors_is ( t, given_left.type ) || broad_vectors_is ( t, given_right.type ) )
		return broad_vectors_binary ( t, mark, given_left, given_right, true, place );

	if ( vectors_is ( t, given_left.type ) || vectors_is ( t, given_right.type ) )
		return vectors_binary ( t, mark, given_left, given_right, true, place );

	if ( complex_part ( t, given_left.type ) != 0 || complex_part ( t, given_right.type ) != 0 )
		return complex_compare ( t, mark, given_left, given_right, place );

	operand left = bitfields_promoted ( t, given_left );
	operand right = bitfields_promoted ( t, given_right );
	if ( ( types_is_member ( t.types, left.type ) || types_is_member ( t.types, right.type ) ) && ( mark == mark_of ( "==" ) || mark == mark_of ( "!=" ) ) )
		return member_pointers_compare ( t, mark == mark_of ( "==" ), left, right, place );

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
		expressions_same_record ( t, left, right, place );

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

			const type_entry one = types_at ( t.types, left.type );

			common = convert_promote ( t, t.enums [ one.entity ].underlying );

		} else {

			common = convert_common ( t, left.type, right.type );

		}

		if ( sized_is ( t, common ) ) {

			operand first = sized_open ( t, convert_arithmetic ( t, left, common ) );
			operand second = sized_open ( t, convert_arithmetic ( t, right, common ) );

			return expressions_compare ( t, mark, first, second, place );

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

		if ( longs_is ( t, common ) ) {

			truth = long_reals_holds ( op, longs_of ( t, a ), longs_of ( t, b ) );

		} else if ( floating ) {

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

			if ( types_builtin_size ( t.types, common ) == 4 && !is_signed ) {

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