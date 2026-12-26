#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/builtins/builtins.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/coroutines/waiting/waiting.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/plain_c/atomic_values/atomic_values.h"
#include "code/compile/front/plain_c/compounds/compounds.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/statements/computed/computed.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/throws/throws.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::expressions_store ( translation& t, int32_t address, int32_t type, const bit_span& bits, const operand& value, int32_t place ) {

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

		lower_copy ( t, address, convert_address ( t, value ).value, scopes_copy_size ( t, plain ) );

		return true;

	}

	operand converted = convert_to ( t, value, plain, place, false );

	if ( expressions_is_bad ( converted ) )
		return false;

	operand target;

	target.type = plain;
	target.value = address;
	target.bits = bits;
	bitfields_store ( t, target, convert_materialize ( t, converted ) );

	return true;

}

code::operand code::expressions_assign ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place ) {

	if ( expressions_is_bad ( left ) || expressions_is_bad ( right ) )
		return expressions_bad ( );

	if ( types_is_record ( t.types, left.type ) && mark == mark_of ( "=" ) && !atomic_values_are ( t, left.type ) )
		return expressions_assign_record ( t, convert_address ( t, left ), right, place );

	if ( mark != mark_of ( "=" ) ) {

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

	if ( mark == mark_of ( "=" ) && atomic_values_are ( t, left.type ) )
		return atomic_values_assign ( t, left, right, place );

	if ( mark == mark_of ( "=" ) ) {

		expressions_store ( t, left.value, left.type, left.bits, right, place );

		return left;

	}

	uint32_t base = mark == mark_of ( "<<=" ) ? mark_of ( "<<" ) : mark == mark_of ( ">>=" ) ? mark_of ( ">>" ) : mark & 0xFFu;

	if ( atomic_values_are ( t, left.type ) )
		return atomic_values_change ( t, base, left, right, false, place );

	operand result = expressions_arithmetic ( t, base, left, expressions_converted ( t, right, place ), place );

	if ( expressions_is_bad ( result ) )
		return result;

	operand converted = convert_to ( t, result, types_unqualified ( t.types, left.type ), place, true );

	if ( broad_vectors_as_value ( t, left.type ) ) {

		expressions_store ( t, left.value, left.type, left.bits, converted, place );

		return left;

	}

	bitfields_store ( t, left, convert_materialize ( t, converted ) );

	return left;

}

code::operand code::expressions_assign_record ( translation& t, const operand& left, const operand& right, int32_t place ) {

	bool same = convert_same_unqualified ( t, left.type, right.type );

	if ( !same || types_is_const ( t.types, left.type ) ) {

		operand pair [ 2 ] = { left, right };
		bool found = false;
		operand made = expressions_overloaded ( t, mark_of ( "=" ), pair, 2, place, found );

		if ( found )
			return made;

	}

	if ( types_is_const ( t.types, left.type ) ) {

		read_problem ( t, place, "cannot assign to a const value" );

		return expressions_bad ( );

	}

	int32_t fixed = scopes_fixed_field ( t, left.type );

	if ( fixed >= 0 ) {

		stock::writer message;

		scopes_write_type ( t, types_unqualified ( t.types, left.type ), message );
		message.add ( " cannot be assigned: its member " ).add ( names_letters ( t.names, t.fields [ fixed ].name ) ).add ( types_is_reference ( t.types, t.fields [ fixed ].type ) ? " is a reference" : " is const" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	operand source = right;

	if ( !same ) {

		init_place at;

		source = expressions_temporary ( t, left.type, place );

		if ( expressions_is_bad ( source ) )
			return source;

		at.address = source.value;
		initialize_from ( t, at, source.type, right, place );
		cleanup_temporary ( t, source.value, source.type );

	}

	int32_t failures = t.errors + t.quiet_failures;
	bool allowed = t.c_year > 0 || possible_assign ( t, left, source, place ).holds;

	initialize_assign ( t, left, source, left.type, place );

	if ( !allowed && t.errors + t.quiet_failures == failures )
		possible_say_unassignable ( t, left.type, place );

	return left;

}

code::operand code::expressions_increment ( translation& t, const operand& target, bool up, bool post, int32_t place ) {

	if ( broad_vectors_as_value ( t, target.type ) ) {

		operand old = expressions_unary_operation ( t, mark_of ( "+" ), target, place );

		expressions_assign ( t, up ? mark_of ( "+=" ) : mark_of ( "-=" ), target, convert_constant ( types_builtin ( type_kind::INT ), 1 ), place );

		return post ? old : target;

	}

	bool record_given = types_is_record ( t.types, target.type );

	if ( record_given && post ) {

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

	}

	operand operands [ 2 ] = { target, convert_constant ( types_builtin ( type_kind::INT ), 0 ) };
	bool found = false;
	operand overloaded = expressions_overloaded ( t, up ? mark_of ( "++" ) : mark_of ( "--" ), operands, post ? 2 : 1, place, found );

	if ( found )
		return overloaded;

	if ( record_given ) {

		read_problem ( t, place, post ? "this class has no postfix ++ or -- operator, one that takes an int" : "this class has no ++ or -- operator" );

		return expressions_bad ( );

	}

	if ( target.kind != operand_kind::ADDRESS || !target.lvalue || types_is_const ( t.types, target.type ) ) {

		read_problem ( t, place, "++ and -- need a value that can change" );

		return expressions_bad ( );

	}

	operand one = convert_constant ( types_builtin ( type_kind::INT ), 1 );

	if ( atomic_values_are ( t, target.type ) )
		return atomic_values_change ( t, up ? mark_of ( "+" ) : mark_of ( "-" ), target, one, post, place );

	operand old = convert_value ( t, target );
	operand next = expressions_arithmetic ( t, up ? mark_of ( "+" ) : mark_of ( "-" ), old, one, place );

	if ( expressions_is_bad ( next ) )
		return next;

	operand converted = convert_to ( t, next, types_unqualified ( t.types, target.type ), place, true );

	bitfields_store ( t, target, convert_materialize ( t, converted ) );

	if ( post )
		return old;

	operand changed = target;

	changed.acted = true;

	return changed;

}

code::operand code::expressions_converted ( translation& t, const operand& value, int32_t place ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, value.type ) );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || t.user_conversions > 0 || expressions_is_bad ( value ) )
		return value;

	int32_t record_index = one.entity;
	int32_t called = t.records [ record_index ].call_operator;

	if ( called >= 0 && t.records [ record_index ].is_lambda && t.records [ record_index ].captures.empty ( ) )
		return convert_to ( t, value, types_pointer ( t.types, t.functions [ called ].type ), place, false );

	int32_t chosen = conversions_find ( t, value, types_builtin ( type_kind::INT ), conversion_result::VALUE, false );

	if ( chosen < 0 )
		chosen = conversions_find ( t, value, types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_CONST ) ), conversion_result::VALUE, false );

	if ( chosen < 0 )
		return value;

	return conversions_call ( t, value, chosen, place );

}

code::operand code::expressions_unary_operation ( translation& t, uint32_t mark, const operand& given, int32_t place ) {

	if ( complex_part ( t, given.type ) != 0 && mark != mark_of ( "!" ) )
		return complex_unary ( t, mark, given, place );

	bool found = false;
	operand called = expressions_overloaded ( t, mark, &given, 1, place, found );

	if ( found )
		return called;

	if ( broad_vectors_is ( t, given.type ) )
		return broad_vectors_unary ( t, mark, given, place );

	if ( types_is_record ( t.types, given.type ) ) {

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

	if ( vectors_is ( t, given.type ) )
		return vectors_unary ( t, mark, given, place );

	operand value = bitfields_promoted ( t, given );

	if ( mark == mark_of ( "+" ) && types_is_pointer ( t.types, value.type ) )
		return value;

	if ( mark == mark_of ( "!" ) ) {

		int32_t condition = -1;
		int32_t known = -1;

		if ( !convert_condition ( t, value, place, condition, known ) )
			return expressions_bad ( );

		if ( known >= 0 )
			return convert_answer ( t, convert_bool ( known == 0 ) );

		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );
		made.condition = true;
		made.value = lower_add ( t, ir_op::EQ, ir_type::B, lower_add ( t, ir_op::EXTEND_U, ir_type::I32, condition ), lower_constant ( t, ir_type::I32, 0 ) );

		return convert_answer ( t, made );

	}

	if ( !types_is_arithmetic ( t.types, value.type ) && !( types_kind ( t.types, value.type ) == type_kind::ENUM && !t.enums [ types_at ( t.types, value.type ).entity ].scoped ) ) {

		read_problem ( t, place, "this operator needs a number" );

		return expressions_bad ( );

	}

	int32_t type = types_is_floating ( t.types, value.type ) ? types_unqualified ( t.types, value.type ) : convert_promote ( t, value.type );
	operand promoted = convert_arithmetic ( t, value, type );

	if ( sized_is ( t, type ) )
		return convert_arithmetic ( t, expressions_unary_operation ( t, mark, sized_open ( t, promoted ), place ), type );

	if ( mark == mark_of ( "+" ) )
		return promoted;

	bool floating = types_is_floating ( t.types, type );

	if ( mark == mark_of ( "~" ) && floating ) {

		read_problem ( t, place, "~ needs an integer" );

		return expressions_bad ( );

	}

	bool outgrows = types_builtin_size ( t.types, type ) == 16 && promoted.number == LATHE_INT64_LEAST;

	if ( promoted.kind == operand_kind::CONSTANT && !outgrows ) {

		if ( longs_is ( t, type ) )
			return longs_constant ( t, type, long_reals_opposite ( longs_of ( t, promoted ) ) );

		if ( floating )
			return convert_real ( type, -promoted.real );

		if ( mark == mark_of ( "-" ) )
			return convert_constant ( type, convert_wrap ( t, static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( promoted.number ) ), type ) );

		return convert_constant ( type, convert_wrap ( t, ~promoted.number, type ) );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = lower_add ( t, floating ? ir_op::FNEG : mark == mark_of ( "-" ) ? ir_op::NEG : ir_op::NOT, lower_type ( t, type ), convert_materialize ( t, promoted ) );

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

			operand member;

			t.at++;

			if ( member_pointers_name ( t, member ) )
				return member;

			operand target = expressions_unary ( t );
			bool found = false;
			operand made = expressions_overloaded ( t, mark_of ( "&" ), &target, 1, place, found );

			return found ? made : expressions_address_of ( t, target, place );

		}

		if ( piece_mark ( one, "&&" ) )
			return computed_label ( t );

		if ( piece_mark ( one, "-" ) || piece_mark ( one, "+" ) || piece_mark ( one, "!" ) || piece_mark ( one, "~" ) ) {

			uint32_t mark = one.mark;

			t.at++;

			return expressions_unary_operation ( t, mark, expressions_unary ( t ), place );

		}

		if ( piece_mark ( one, "(" ) ) {

			int32_t start = t.at;

			t.at++;

			compound_storage storage;

			if ( t.c_year >= 2023 )
				c_compound_storage ( t, storage );

			int32_t type = declarations_try_type ( t );

			if ( type != 0 && t.c_year > 0 && read_mark ( t, ")" ) && read_mark ( t, "{", 1 ) ) {

				t.at++;

				return expressions_postfix ( t, c_compound ( t, type, storage, place ) );

			}

			if ( types_kind ( t.types, type ) == type_kind::ARRAY && read_mark ( t, ")" ) && read_mark ( t, "{", 1 ) ) {

				t.at++;

				return expressions_postfix ( t, expressions_functional_cast ( t, type, place ) );

			}

			if ( type != 0 && types_kind ( t.types, type ) != type_kind::FUNCTION && read_mark ( t, ")" ) && !read_mark ( t, "{", 1 ) ) {

				t.at++;

				return expressions_cast ( t, type, expressions_unary ( t ), place, EXPRESSIONS_STYLE_C );

			}

			t.at = start;

		}

	}

	if ( one.kind == token_kind::NAME ) {

		if ( one.name == KEYWORD_NOEXCEPT )
			return throws_expression ( t );

		if ( one.name == KEYWORD_SIZEOF || one.name == KEYWORD_ALIGNOF )
			return expressions_sizeof ( t );

		if ( one.name == KEYWORD_REAL_PART || one.name == KEYWORD_IMAGINARY_PART )
			return complex_named_side ( t );

		if ( one.name == KEYWORD_NEW )
			return dynamic_new ( t, false, place );

		if ( one.name == KEYWORD_DELETE )
			return dynamic_delete ( t, false, place );

		if ( one.name == KEYWORD_CO_AWAIT )
			return waiting_await ( t );

	}

	operand base = expressions_postfix ( t, expressions_primary ( t ) );

	instances_finish ( t, base.type );

	return base;

}