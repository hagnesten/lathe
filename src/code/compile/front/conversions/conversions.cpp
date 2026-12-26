#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

int32_t code::conversions_rank ( translation& t, const conversion_search& search, int32_t function_index ) {

	int32_t type = types_at ( t.types, t.functions [ function_index ].type ).base;
	bool lvalue = types_kind ( t.types, type ) == type_kind::REFERENCE;
	int64_t offset = 0;
	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_referred ( t.types, type );

	if ( search.wanted != conversion_result::VALUE && lvalue != ( search.wanted == conversion_result::LVALUE ) )
		return CONVERT_NONE;

	if ( search.wanted != conversion_result::VALUE && ( types_qualifiers ( t.types, made.type ) & ~types_qualifiers ( t.types, search.target ) ) )
		return CONVERT_NONE;

	if ( convert_same_unqualified ( t, made.type, search.target ) )
		return CONVERT_EXACT;

	if ( convert_base_offset ( t, made.type, search.target, false, offset ) )
		return CONVERT_STANDARD;

	return search.wanted == conversion_result::VALUE ? convert_standard_rank ( t, made, search.target ) : CONVERT_NONE;

}

void code::conversions_consider ( translation& t, const operand& given, int32_t record_index, conversion_search& search ) {

	int32_t plain = types_unqualified ( t.types, search.target );

	if ( t.records [ record_index ].is_lambda )
		closures_pointer ( t, record_index, plain );

	stock::list < int32_t > candidates = t.records [ record_index ].conversions;
	const stock::list < int32_t > templates = t.records [ record_index ].conversion_templates;
	const stock::list < int32_t > bases = t.records [ record_index ].bases;

	for ( int32_t one : templates ) {

		int32_t failures = t.quiet_failures;

		t.quiet++;

		int32_t made = deduction_conversion ( t, one, plain );

		t.quiet--;

		if ( made >= 0 && t.quiet_failures == failures )
			candidates.push ( made );

		t.quiet_failures = failures;

	}

	for ( int32_t one : candidates ) {

		if ( ( ( t.functions [ one ].flags & FUNCTION_EXPLICIT ) && !search.allow_explicit ) || !concepts_function_holds ( t, one ) )
			continue;

		argument_fit object = overloads_object_fit ( t, given, one );
		int32_t rank = conversions_rank ( t, search, one );

		if ( object.rank == CONVERT_NONE || rank == CONVERT_NONE )
			continue;

		int32_t order = search.best < 0 ? 1 : overloads_compare_fits ( t, object, search.object );

		if ( order > 0 || ( order == 0 && rank < search.rank ) ) {

			search.best = one;
			search.object = object;
			search.rank = rank;
			search.tied = false;

		} else if ( order == 0 && rank == search.rank && conversions_rival ( t, search, one ) ) {

			search.tied = true;

		}

	}

	for ( int32_t base : bases )
		conversions_consider ( t, given, base, search );

}

bool code::conversions_rival ( const translation& t, const conversion_search& search, int32_t function_index ) {

	const function& one = t.functions [ function_index ];
	const function& other = t.functions [ search.best ];

	return search.wanted == conversion_result::VALUE && types_is_arithmetic ( t.types, search.target ) && one.template_index < 0 && other.template_index < 0 && types_at ( t.types, one.type ).base != types_at ( t.types, other.type ).base;

}

code::conversion_search code::conversions_look ( translation& t, const operand& given, int32_t type, conversion_result wanted, bool allow_explicit ) {

	const type_entry source = types_at ( t.types, types_unqualified ( t.types, given.type ) );
	conversion_search search;

	if ( source.kind != type_kind::RECORD || source.entity < 0 )
		return search;

	search.target = types_referred ( t.types, type );
	search.wanted = wanted;
	search.allow_explicit = allow_explicit;

	instances_finish ( t, given.type );
	conversions_consider ( t, given, source.entity, search );

	return search;

}

int32_t code::conversions_find ( translation& t, const operand& given, int32_t type, conversion_result wanted, bool allow_explicit ) {

	return conversions_look ( t, given, type, wanted, allow_explicit ).best;

}

bool code::conversions_settle ( translation& t, const operand& given, int32_t type, bool allow_explicit, int32_t place ) {

	if ( !conversions_look ( t, given, type, conversion_result::VALUE, allow_explicit ).tied )
		return true;

	stock::writer message;

	scopes_write_type ( t, types_unqualified ( t.types, given.type ), message );
	message.add ( " has more than one conversion that leads to " );
	scopes_write_type ( t, types_unqualified ( t.types, type ), message );
	read_problem ( t, place, message );

	return false;

}

int32_t code::conversions_find_reference ( translation& t, const operand& given, int32_t reference ) {

	int32_t referred = types_referred ( t.types, reference );
	bool lvalue = types_kind ( t.types, reference ) == type_kind::REFERENCE;
	int32_t found = lvalue ? conversions_find ( t, given, referred, conversion_result::LVALUE, false ) : CONVERSIONS_NONE;

	if ( found >= 0 || ( lvalue && types_qualifiers ( t.types, referred ) != TYPES_CONST ) || !types_is_record ( t.types, referred ) )
		return found;

	return conversions_find ( t, given, referred, conversion_result::TEMPORARY, false );

}

int32_t code::conversions_called ( const translation& t, int32_t record_index, int32_t count ) {

	for ( int32_t one : t.records [ record_index ].conversions ) {

		int32_t made = types_referred ( t.types, types_at ( t.types, t.functions [ one ].type ).base );
		const type_entry held = types_at ( t.types, made );
		const type_entry shape = held.kind == type_kind::POINTER ? types_at ( t.types, held.base ) : held;

		if ( shape.kind == type_kind::FUNCTION && ( shape.count == count || ( shape.variadic && shape.count < count ) ) && ( t.functions [ one ].flags & FUNCTION_EXPLICIT ) == 0 )
			return one;

	}

	for ( int32_t base : t.records [ record_index ].bases ) {

		int32_t found = conversions_called ( t, base, count );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

code::operand code::conversions_call ( translation& t, const operand& given, int32_t function_index, int32_t place ) {

	operand object = convert_address ( t, given );
	stock::list < operand > arguments;

	if ( object.kind == operand_kind::NONE && object.type == 0 )
		return operand ( );

	if ( t.functions [ function_index ].made == function_made::CLOSURE_POINTER )
		return calls_pointer ( t, t.functions [ function_index ].target );

	if ( t.functions [ function_index ].flags & FUNCTION_SELF )
		arguments.push ( calls_self ( object.value, given.type, given.lvalue, place ) );

	return calls_function ( t, function_index, object.value, types_unqualified ( t.types, given.type ), arguments, place );

}

code::operand code::conversions_counted ( translation& t, const operand& given, int32_t place ) {

	stock::list < int32_t > classes;
	int32_t found = -1;

	instances_finish ( t, given.type );
	classes.push ( types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity );

	for ( int32_t i = 0; i < classes.count ( ); i++ ) {

		const stock::list < int32_t >& known = t.records [ classes [ i ] ].conversions;

		for ( int32_t one : known ) {

			int32_t type = types_referred ( t.types, types_at ( t.types, t.functions [ one ].type ).base );
			bool counts = types_is_integer ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ENUM;

			if ( found < 0 && counts && ( t.functions [ one ].flags & FUNCTION_EXPLICIT ) == 0 && overloads_object_fit ( t, given, one ).rank != CONVERT_NONE )
				found = one;

		}

		if ( found >= 0 )
			break;

		classes.add ( t.records [ classes [ i ] ].bases.data ( ), t.records [ classes [ i ] ].bases.count ( ) );

	}

	return found < 0 ? given : conversions_call ( t, given, found, place );

}

code::operand code::conversions_refer ( translation& t, const operand& given, int32_t reference, int32_t place ) {

	int32_t referred = types_referred ( t.types, reference );
	int64_t offset = 0;

	if ( given.kind == operand_kind::ADDRESS && types_is_reference ( t.types, reference ) && convert_opens_array ( t, given.type, referred ) ) {

		operand opened = given;

		opened.type = types_qualified ( t.types, referred, types_qualifiers ( t.types, given.type ) );

		return opened;

	}

	if ( given.kind != operand_kind::ADDRESS || !types_is_reference ( t.types, reference ) || convert_same_unqualified ( t, given.type, referred ) || convert_base_offset ( t, given.type, referred, false, offset ) )
		return given;

	int32_t found = conversions_find_reference ( t, given, reference );

	return found < 0 ? given : conversions_call ( t, given, found, place );

}