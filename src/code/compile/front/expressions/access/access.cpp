#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/implied/implied.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"
#include "code/compile/front/throws/throws.h"

code::operand code::expressions_member ( translation& t, const operand& object, bool arrow, int32_t place ) {

	operand base = object;

	if ( arrow ) {

		bool found = true;

		for ( int32_t step = 0; found && types_is_record ( t.types, base.type ) && step < ACCESS_MOST_ARROWS; step++ )
			base = expressions_overloaded ( t, mark_of ( "->" ), &base, 1, place, found );

		if ( expressions_is_bad ( base ) && found )
			return base;

		operand pointer = convert_value ( t, base );

		if ( !types_is_pointer ( t.types, pointer.type ) ) {

			read_problem ( t, place, "-> needs a pointer" );

			return expressions_bad ( );

		}

		base = expressions_dereference ( t, pointer, place );

	}

	if ( base.kind == operand_kind::VALUE && types_is_record ( t.types, base.type ) )
		base = convert_address ( t, base );

	int32_t record_type = types_unqualified ( t.types, base.type );

	if ( types_is_scalar ( t.types, record_type ) ) {

		int32_t before = t.at;

		if ( !read_mark ( t, "~" ) && read_peek ( t ).kind == token_kind::NAME && read_mark ( t, "::", 1 ) && read_mark ( t, "~", 2 ) )
			t.at += 2;

		if ( read_mark ( t, "~" ) )
			return expressions_scalar_destructor ( t, record_type, place );

		t.at = before;

	}

	if ( !types_is_record ( t.types, record_type ) || base.kind != operand_kind::ADDRESS ) {

		read_problem ( t, place, arrow ? "-> needs a pointer to a class" : ". needs a class value" );

		return expressions_bad ( );

	}

	int32_t record_index = types_at ( t.types, record_type ).entity;
	instances_finish ( t, record_type );

	if ( !t.records [ record_index ].complete && !t.records [ record_index ].defining ) {

		read_problem ( t, place, "this class is not defined here" );

		return expressions_bad ( );

	}

	read_take ( t, KEYWORD_TEMPLATE );

	int32_t name_place = t.at;
	int32_t name = -1;
	bool direct = expressions_names_class ( t );
	resolved named;

	if ( direct ) {

		if ( !expressions_qualified_member ( t, record_index, named ) )
			return expressions_bad ( );

		name = named.name;

		if ( name == names_intern ( t.names, DECLARATIONS_DESTRUCTOR ) )
			return expressions_named_destructor ( t, base, record_index, t.scopes [ named.scope ].entity, name_place );

	} else if ( read_is ( t, KEYWORD_OPERATOR ) ) {

		name = qualify_operator_name ( t );

	} else if ( read_mark ( t, "~" ) ) {

		t.at++;

		if ( read_name ( t ) < 0 )
			return expressions_bad ( );

		if ( read_mark ( t, "<" ) )
			t.at = read_angle_close ( t, t.at ) + 1;

		if ( !read_expect ( t, "(" ) || !read_expect ( t, ")" ) )
			return expressions_bad ( );

		int32_t table = -1;
		int32_t slot = dynamic_destructor_slot ( t, record_index, table );

		throws_ended ( t, record_type );

		if ( slot >= 0 && lower_live ( t ) )
			dynamic_call_deleting ( t, base.value, record_index, table, slot, 0 );
		else
			cleanup_destroy ( t, base.value, record_type, name_place );

		operand done;

		done.kind = operand_kind::VALUE;
		done.type = types_builtin ( type_kind::VOID );
		done.place = place;

		return done;

	} else {

		name = read_name ( t );

	}

	if ( name < 0 )
		return expressions_bad ( );

	int32_t found = direct ? named.symbol : implied_assign ( t, t.records [ record_index ].members, name, scopes_find_here ( t, t.records [ record_index ].members, name ) );

	if ( found < 0 ) {

		stock::writer message;

		scopes_write_type ( t, record_type, message );
		message.add ( " has no member named " ).add ( names_letters ( t.names, name ) );
		read_problem ( t, name_place, message );

		return expressions_bad ( );

	}

	const symbol member = t.symbols [ found ];

	if ( member.kind != symbol_kind::FUNCTION && member.kind != symbol_kind::TEMPLATE && !permission_symbol ( t, found, record_index, name_place ) )
		return expressions_bad ( );

	if ( direct && named.scope >= 0 )
		base = expressions_through ( t, base, named.scope, member.scope );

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
		made.lvalue = base.lvalue;
		made.condition = direct;
		made.type = types_builtin ( type_kind::VOID );
		made.place = name_place;

		if ( named.has_arguments ) {

			made.explicit_first = types_store_arguments ( t.types, named.arguments.data ( ), named.arguments.count ( ) );
			made.explicit_count = named.arguments.count ( );

		}

		int32_t pattern = read_mark ( t, "<" ) ? templates_function_from ( t, found ) : -1;

		if ( pattern >= 0 ) {

			stock::list < template_argument > arguments;

			if ( !templates_arguments ( t, pattern, arguments ) )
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

code::operand code::expressions_through ( translation& t, const operand& object, int32_t named, int32_t owner ) {

	int32_t whole = types_is_record ( t.types, object.type ) ? types_at ( t.types, types_unqualified ( t.types, object.type ) ).entity : -1;
	int32_t part = t.scopes [ named ].kind == scope_kind::RECORD ? t.scopes [ named ].entity : -1;
	int32_t held = owner >= 0 && t.scopes [ owner ].kind == scope_kind::RECORD ? t.scopes [ owner ].entity : -1;
	int32_t vbases [ 3 ] = { -1, -1, -1 };
	int64_t offsets [ 3 ] = { };

	if ( whole < 0 || part < 0 || held < 0 || whole == part || whole == held || !scopes_base_path ( t, whole, held, vbases [ 0 ], offsets [ 0 ] ) || !scopes_base_path ( t, whole, part, vbases [ 1 ], offsets [ 1 ] ) )
		return object;

	if ( part != held && !scopes_base_path ( t, part, held, vbases [ 2 ], offsets [ 2 ] ) )
		return object;

	int64_t offset = vbases [ 2 ] >= 0 ? offsets [ 2 ] : offsets [ 1 ] + offsets [ 2 ];

	if ( vbases [ 0 ] == ( vbases [ 2 ] >= 0 ? vbases [ 2 ] : vbases [ 1 ] ) && offsets [ 0 ] == offset )
		return object;

	operand made = object;

	made.type = types_qualified ( t.types, t.records [ part ].type, types_qualifiers ( t.types, object.type ) );
	made.value = lower_live ( t ) ? convert_base_address ( t, object.value, types_unqualified ( t.types, object.type ), t.records [ part ].type ) : object.value;
	made.number = object.number + offsets [ 1 ];

	if ( vbases [ 1 ] >= 0 )
		made.global = -1;

	return made;

}

bool code::expressions_names_class ( const translation& t ) {

	int32_t at = read_mark ( t, "::" ) ? t.at + 1 : t.at;

	if ( t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name < KEYWORD_FINAL )
		return false;

	return piece_mark ( t.tokens [ piece_mark ( t.tokens [ at + 1 ], "<" ) ? read_angle_close ( t, at + 1 ) + 1 : at + 1 ], "::" );

}

bool code::expressions_qualified_member ( translation& t, int32_t record_index, resolved& out ) {

	int32_t saved = t.current;
	int32_t place = t.at;

	if ( scopes_find_here ( t, t.records [ record_index ].members, read_peek ( t ).name ) >= 0 )
		t.current = t.records [ record_index ].members;

	bool fine = qualify_parse ( t, out, false );
	int32_t owner = fine && out.scope >= 0 && t.scopes [ out.scope ].kind == scope_kind::RECORD ? t.scopes [ out.scope ].entity : -1;

	t.current = saved;

	if ( fine && owner != record_index && ( owner < 0 || !scopes_is_base ( t, record_index, owner ) ) ) {

		read_problem ( t, place, "this names a member of neither the class nor a base of it" );

		return false;

	}

	return fine;

}

code::operand code::expressions_named_destructor ( translation& t, const operand& base, int32_t record_index, int32_t owner, int32_t place ) {

	if ( !read_expect ( t, "(" ) || !read_expect ( t, ")" ) )
		return expressions_bad ( );

	int32_t type = t.records [ owner ].type;

	throws_ended ( t, type );

	if ( lower_live ( t ) )
		cleanup_destroy ( t, bases_address ( t, base.value, record_index, owner ), type, place );

	operand done;

	done.kind = operand_kind::VALUE;
	done.type = types_builtin ( type_kind::VOID );
	done.place = place;

	return done;

}

code::operand code::expressions_scalar_destructor ( translation& t, int32_t type, int32_t place ) {

	t.at++;

	int32_t name_place = t.at;
	int32_t name = read_name ( t );

	if ( name < 0 || !read_expect ( t, "(" ) || !read_expect ( t, ")" ) )
		return expressions_bad ( );

	int32_t found = scopes_find ( t, t.current, name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE || !convert_same_unqualified ( t, t.symbols [ found ].type, type ) ) {

		stock::writer message;

		message.add ( names_letters ( t.names, name ) ).add ( " does not name the type of this value, " );
		scopes_write_type ( t, type, message );
		read_problem ( t, name_place, message );

		return expressions_bad ( );

	}

	operand done;

	done.kind = operand_kind::VALUE;
	done.type = types_builtin ( type_kind::VOID );
	done.place = place;

	return done;

}

code::operand code::expressions_field ( translation& t, const operand& object, int32_t field_index, int32_t place ) {

	const field one = t.fields [ field_index ];
	operand made;
	uint8_t qualifiers = types_at ( t.types, object.type ).qualifiers;
	const type_entry holder = types_at ( t.types, object.type );
	int64_t offset = one.offset;
	int64_t extra = 0;
	int32_t vbase = -1;
	int32_t start = object.value;

	t.declared = one.type;

	if ( holder.kind == type_kind::RECORD && holder.entity >= 0 && one.record >= 0 && holder.entity != one.record && scopes_base_path ( t, holder.entity, one.record, vbase, extra ) ) {

		offset += extra;

		if ( vbase >= 0 && lower_live ( t ) )
			start = bases_vbase_address ( t, object.value, holder.entity, vbase );

	}

	made.kind = operand_kind::ADDRESS;

	if ( types_is_reference ( t.types, one.type ) ) {

		made.lvalue = true;
		made.type = types_referred ( t.types, one.type );
		made.value = lower_load ( t, ir_type::I64, lower_offset ( t, start, offset ) );
		made.place = place;

		return made;

	}

	if ( one.is_mutable )
		qualifiers = static_cast < uint8_t > ( qualifiers & ~TYPES_CONST );

	made.lvalue = object.lvalue;
	made.bits = one.bits;
	made.type = types_qualified ( t.types, one.type, qualifiers );
	made.value = lower_offset ( t, start, offset );
	made.place = place;

	if ( object.global >= 0 && vbase < 0 ) {

		made.global = object.global;
		made.number = object.number + offset;

	}

	return made;

}

code::operand code::expressions_subscript ( translation& t, const operand& base, stock::list < operand >& values, int32_t place ) {

	int32_t record_index = types_is_record ( t.types, base.type ) ? types_at ( t.types, types_unqualified ( t.types, base.type ) ).entity : -1;
	bool declared = false;

	if ( record_index >= 0 ) {

		instances_finish ( t, base.type );
		declared = scopes_find_here ( t, t.records [ record_index ].members, names_intern ( t.names, "operator[]" ) ) >= 0;

	}

	operand object = declared ? base : expressions_converted ( t, base, place );

	if ( declared || ( types_is_record ( t.types, object.type ) && !broad_vectors_is ( t, object.type ) ) )
		return calls_object ( t, convert_address ( t, base ), "operator[]", values, place );

	if ( values.count ( ) != 1 || values [ 0 ].kind == operand_kind::BRACED ) {

		read_problem ( t, place, "[ ] on an array or a pointer takes one number" );

		return expressions_bad ( );

	}

	return expressions_index ( t, object, expressions_converted ( t, values [ 0 ], place ), place );

}

code::operand code::expressions_index ( translation& t, const operand& given, const operand& index, int32_t place ) {

	if ( broad_vectors_any ( t, given.type ) )
		return vectors_index ( t, given, index, place );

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

code::operand code::expressions_settled ( translation& t, const operand& given ) {

	if ( given.kind != operand_kind::OVERLOADS || given.symbol < 0 )
		return given;

	operand only = calls_only ( t, given );

	return only.kind == operand_kind::OVERLOADS || given.through ? only : expressions_dereference ( t, only, given.place );

}

code::operand code::expressions_dereference ( translation& t, const operand& given, int32_t place ) {

	bool found = false;
	operand called = expressions_overloaded ( t, mark_of ( "*" ), &given, 1, place, found );

	if ( found )
		return called;

	if ( types_is_record ( t.types, given.type ) ) {

		read_problem ( t, place, "this class has no * operator" );

		return expressions_bad ( );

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

	if ( target.kind == operand_kind::OVERLOADS ) {

		operand pointer = target;

		pointer.through = target.symbol >= 0 && t.scopes [ t.symbols [ target.symbol ].scope ].kind != scope_kind::RECORD;

		return pointer;

	}

	if ( target.kind == operand_kind::CONSTANT && target.named >= 0 )
		return expressions_address_of ( t, expressions_variable_place ( t, target.named, place ), place );

	if ( target.kind != operand_kind::ADDRESS || !target.lvalue ) {

		read_problem ( t, place, "& needs a value with an address" );

		return expressions_bad ( );

	}

	if ( target.bits.count > 0 ) {

		read_problem ( t, place, "a bit-field has no address" );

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

	bool any_record = false;
	bool any_enum = false;

	found = false;

	for ( int32_t i = 0; i < count; i++ ) {

		any_record = any_record || types_is_record ( t.types, operands [ i ].type );
		any_enum = any_enum || types_kind ( t.types, operands [ i ].type ) == type_kind::ENUM;

	}

	if ( !any_record && !any_enum )
		return expressions_bad ( );

	overload_set set;
	bool ordering = mark == mark_of ( "<" ) || mark == mark_of ( ">" ) || mark == mark_of ( "<=" ) || mark == mark_of ( ">=" ) || mark == mark_of ( "<=>" );

	overloads_gather_operator ( t, mark, operands, count, place, false, false, set );

	if ( count == 2 && ( ordering || mark == mark_of ( "==" ) || mark == mark_of ( "!=" ) ) ) {

		uint32_t source = ordering ? mark_of ( "<=>" ) : mark_of ( "==" );

		if ( source != mark )
			overloads_gather_operator ( t, source, operands, count, place, true, false, set );

		overloads_gather_operator ( t, source, operands, count, place, true, true, set );

	}

	int32_t best = overloads_best ( t, set );

	if ( best == OVERLOADS_NONE )
		return expressions_bad ( );

	if ( best >= 0 && !any_record )
		for ( const argument_fit& one : set.candidates [ best ].fits )
			if ( one.rank == CONVERT_USER )
				return expressions_bad ( );

	found = true;

	if ( best == OVERLOADS_TIE ) {

		stock::writer message;

		message.add ( "more than one operator" );
		expressions_mark_text ( mark, message );
		message.add ( " fits (" );
		overloads_write_arguments ( t, operands, count, message );
		message.add ( ") equally well" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	const overload_candidate chosen = set.candidates [ best ];
	bool member = calls_is_member ( t, chosen.function );
	stock::list < operand > arguments;
	operand object;

	for ( int32_t i = 0; i < count; i++ )
		arguments.push ( operands [ chosen.swapped ? count - 1 - i : i ] );

	if ( member ) {

		object = convert_address ( t, arguments [ 0 ] );
		arguments.remove ( 0 );

	}

	operand made = calls_function ( t, chosen.function, object.value, object.type, arguments, place );

	if ( chosen.rewritten == 0 || mark == mark_of ( "==" ) || expressions_is_bad ( made ) )
		return made;

	if ( !ordering )
		return expressions_unary_operation ( t, mark_of ( "!" ), made, place );

	operand zero = convert_constant ( types_builtin ( type_kind::INT ), 0 );

	return chosen.swapped ? expressions_combine ( t, mark, zero, made, place ) : expressions_combine ( t, mark, made, zero, place );

}