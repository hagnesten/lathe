#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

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