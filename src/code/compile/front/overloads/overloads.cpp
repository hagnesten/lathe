#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/captures/captures.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/constraints/constraints.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/ordering/ordering.h"
#include "code/compile/front/reached/reached.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/deduction/deduction.h"

code::argument_fit code::overloads_standard_fit ( translation& t, const operand& given, int32_t parameter ) {

	if ( types_is_reference ( t.types, parameter ) )
		return overloads_reference_fit ( t, given, parameter );

	argument_fit made;
	int64_t offset = 0;

	made.reached = types_unqualified ( t.types, parameter );
	made.from_pointer = types_is_pointer ( t.types, given.type ) || types_kind ( t.types, given.type ) == type_kind::ARRAY;

	if ( !types_is_record ( t.types, parameter ) || broad_vectors_as_value ( t, parameter ) )
		made.rank = convert_standard_rank ( t, given, parameter );
	else if ( convert_same_unqualified ( t, given.type, parameter ) )
		made.rank = CONVERT_EXACT;
	else if ( convert_base_offset ( t, given.type, parameter, false, offset ) )
		made.rank = CONVERT_STANDARD;

	return made;

}

code::argument_fit code::overloads_reference_fit ( translation& t, const operand& given, int32_t parameter ) {

	const type_entry reference = types_at ( t.types, parameter );
	uint8_t wanted = types_qualifiers ( t.types, reference.base );
	bool takes_temporary = reference.kind == type_kind::RVALUE || wanted == TYPES_CONST;
	bool to_function = types_kind ( t.types, reference.base ) == type_kind::FUNCTION;
	argument_fit made;
	int64_t offset = 0;

	made.reached = reference.base;
	made.reference = reference.kind;
	made.temporary = !given.lvalue;

	if ( given.kind == operand_kind::OVERLOADS && !given.through && to_function ) {

		made.rank = calls_matching ( t, given, reference.base ) >= 0 ? CONVERT_EXACT : CONVERT_NONE;

		return made;

	}

	bool same = convert_same_unqualified ( t, given.type, reference.base ) || convert_opens_array ( t, given.type, reference.base );

	if ( same || convert_base_offset ( t, given.type, reference.base, false, offset ) ) {

		uint8_t held = types_qualifiers ( t.types, given.type );
		bool binds = given.lvalue ? reference.kind == type_kind::REFERENCE || to_function : takes_temporary;

		if ( binds && ( held & ~wanted ) == 0 )
			made.rank = same ? CONVERT_EXACT : CONVERT_STANDARD;

		return made;

	}

	if ( !takes_temporary || ( types_is_record ( t.types, reference.base ) && !broad_vectors_as_value ( t, reference.base ) ) )
		return made;

	made.temporary = true;
	made.rank = convert_standard_rank ( t, given, reference.base );

	return made;

}

void code::overloads_converted_fit ( translation& t, int32_t conversion, int32_t parameter, argument_fit& out ) {

	int32_t type = types_at ( t.types, t.functions [ conversion ].type ).base;
	operand result;

	result.kind = operand_kind::VALUE;
	result.lvalue = types_kind ( t.types, type ) == type_kind::REFERENCE;
	result.type = types_referred ( t.types, type );
	out.rank = CONVERT_USER;
	out.second = overloads_standard_fit ( t, result, parameter ).rank;
	out.through = conversion;

}

code::argument_fit code::overloads_user_fit ( translation& t, const operand& given, int32_t parameter ) {

	argument_fit best;

	if ( given.kind == operand_kind::OVERLOADS || !read_enter ( t ) ) {

		read_leave ( t );

		return best;

	}

	int32_t target = types_unqualified ( t.types, types_referred ( t.types, parameter ) );
	bool reference = types_is_reference ( t.types, parameter );
	int32_t direct = reference && t.user_conversions == 0 ? conversions_find_reference ( t, given, parameter ) : CONVERSIONS_NONE;

	if ( direct >= 0 || ( types_kind ( t.types, parameter ) == type_kind::REFERENCE && types_qualifiers ( t.types, types_referred ( t.types, parameter ) ) != TYPES_CONST ) ) {

		if ( direct >= 0 )
			overloads_converted_fit ( t, direct, parameter, best );

		read_leave ( t );

		return best;

	}

	operand callee;

	callee.kind = operand_kind::OVERLOADS;

	for ( int32_t walk = initialize_constructors ( t, target ); walk >= 0; walk = t.symbols [ walk ].next ) {

		int32_t entity = t.symbols [ walk ].entity;
		int32_t function_index = t.symbols [ walk ].kind == symbol_kind::TEMPLATE ? overloads_from_template ( t, entity, callee, &given, 1, t.at ) : entity;

		if ( function_index < 0 || ( t.functions [ function_index ].flags & FUNCTION_EXPLICIT ) || !concepts_function_holds ( t, function_index ) )
			continue;

		const type_entry shape = types_at ( t.types, t.functions [ function_index ].type );

		if ( shape.count < 1 || ( shape.count > 1 && t.functions [ function_index ].defaults_first [ 1 ] < 0 ) )
			continue;

		argument_fit fit = overloads_standard_fit ( t, given, t.types.lists [ shape.first ] );

		if ( fit.rank == CONVERT_NONE || ( best.rank != CONVERT_NONE && fit.rank >= best.second ) )
			continue;

		best.rank = CONVERT_USER;
		best.second = fit.rank;
		best.through = function_index;

	}

	int32_t conversion = best.rank == CONVERT_NONE && t.user_conversions == 0 ? conversions_find ( t, given, target, conversion_result::VALUE, false ) : CONVERSIONS_NONE;

	if ( conversion >= 0 )
		overloads_converted_fit ( t, conversion, target, best );

	read_leave ( t );

	return best;

}

bool code::overloads_takes_list ( translation& t, const operand& given, int32_t record_index ) {

	instances_finish ( t, t.records [ record_index ].type );

	const record holder = t.records [ record_index ];
	const piece& first = t.tokens [ static_cast < int32_t > ( given.number ) + 1 ];
	stock::list < operand > values;

	if ( piece_mark ( first, "}" ) || piece_mark ( first, "." ) || !holder.complete )
		return holder.complete;

	if ( lists_choose_constructor ( t, holder.type, given ) != 0 )
		return true;

	if ( !lists_values ( t, given, values ) )
		return false;

	if ( values.count ( ) == 1 && overloads_standard_fit ( t, values [ 0 ], holder.type ).rank != CONVERT_NONE )
		return true;

	int32_t constructors = initialize_constructors ( t, holder.type );

	if ( constructors >= 0 ) {

		operand callee;
		overload_set found;

		callee.kind = operand_kind::OVERLOADS;
		callee.symbol = constructors;
		overloads_gather ( t, callee, nullptr, values.data ( ), values.count ( ), given.place, { }, found );

		return !found.candidates.empty ( );

	}

	int32_t next = 0;

	for ( int32_t i = 0; i < holder.bases.count ( ) + holder.fields.count ( ) && next < values.count ( ); i++ ) {

		int32_t type = i < holder.bases.count ( ) ? t.records [ holder.bases [ i ] ].type : t.fields [ holder.fields [ i - holder.bases.count ( ) ] ].type;

		if ( overloads_fit ( t, values [ next ], type ).rank == CONVERT_NONE )
			return types_is_record ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ARRAY;

		next++;

	}

	return next == values.count ( );

}

code::argument_fit code::overloads_braced_fit ( translation& t, const operand& given, int32_t parameter ) {

	bool reference = types_is_reference ( t.types, parameter );
	int32_t target = reference ? types_at ( t.types, parameter ).base : parameter;
	argument_fit made;

	made.reached = target;
	made.temporary = true;
	made.reference = reference ? types_kind ( t.types, parameter ) : type_kind::NONE;

	if ( made.reference == type_kind::REFERENCE && !types_is_const ( t.types, target ) )
		return made;

	const type_entry shape = types_at ( t.types, target );
	int32_t element = shape.kind == type_kind::ARRAY ? shape.base : lists_element ( t, target );

	made.list = element != 0;

	if ( shape.kind == type_kind::RECORD && element == 0 ) {

		made.rank = overloads_takes_list ( t, given, shape.entity ) ? CONVERT_USER : CONVERT_NONE;

		return made;

	}

	stock::list < operand > values;

	if ( !lists_values ( t, given, values ) || values.count ( ) > ( shape.kind == type_kind::ARRAY && shape.length >= 0 ? shape.length : element != 0 ? values.count ( ) : 1 ) )
		return made;

	if ( shape.kind == type_kind::ARRAY )
		made.counted = shape.length < 0 ? values.count ( ) * 2 + 1 : shape.length * 2;

	made.rank = CONVERT_EXACT;

	for ( const operand& value : values ) {

		argument_fit one = element == 0 && value.kind == operand_kind::BRACED ? argument_fit ( ) : overloads_fit ( t, value, element != 0 ? element : target );

		if ( one.rank == CONVERT_NONE ) {

			made.rank = CONVERT_NONE;

			return made;

		}

		if ( one.rank > made.rank ) {

			made.rank = one.rank;
			made.second = one.second;
			made.through = one.through;

		}

	}

	return made;

}

code::argument_fit code::overloads_fit ( translation& t, const operand& given, int32_t parameter ) {

	if ( given.kind == operand_kind::BRACED )
		return overloads_braced_fit ( t, given, parameter );

	argument_fit made = overloads_standard_fit ( t, given, parameter );
	int32_t target = types_is_reference ( t.types, parameter ) ? types_at ( t.types, parameter ).base : parameter;
	int64_t offset = 0;

	if ( made.rank != CONVERT_NONE )
		return made;

	if ( convert_same_unqualified ( t, given.type, target ) || convert_base_offset ( t, given.type, target, false, offset ) )
		return made;

	argument_fit through = overloads_user_fit ( t, given, parameter );

	through.reached = made.reached;
	through.reference = made.reference;
	through.temporary = true;

	return through;

}

int32_t code::overloads_holder ( const translation& t, int32_t record_index, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( record_index == one.record )
		return record_index;

	for ( int32_t walk = scopes_head ( t, t.records [ record_index ].members, one.name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].entity == ( t.symbols [ walk ].kind == symbol_kind::TEMPLATE ? one.template_index : function_index ) && ( t.symbols [ walk ].kind == symbol_kind::FUNCTION || t.symbols [ walk ].kind == symbol_kind::TEMPLATE ) )
			return record_index;

	for ( int32_t base : t.records [ record_index ].bases ) {

		int32_t found = overloads_holder ( t, base, function_index );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

code::argument_fit code::overloads_object_fit ( translation& t, const operand& object, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.flags & FUNCTION_SELF )
		return overloads_fit ( t, object, t.types.lists [ types_at ( t.types, one.type ).first ] );

	uint8_t taken = scopes_object_qualifiers ( one.flags ) & ( TYPES_CONST | TYPES_VOLATILE );
	argument_fit made;

	int32_t held = types_is_record ( t.types, object.type ) ? types_at ( t.types, object.type ).entity : -1;
	int32_t holder = held >= 0 && held != one.record ? overloads_holder ( t, held, function_index ) : -1;

	made.reached = types_qualified ( t.types, t.records [ holder >= 0 ? holder : one.record ].type, taken );
	made.reference = ( one.flags & FUNCTION_ON_TEMPORARY ) ? type_kind::RVALUE : type_kind::REFERENCE;
	made.temporary = !object.lvalue;

	if ( types_qualifiers ( t.types, object.type ) & ~taken )
		return made;

	if ( object.lvalue ? ( one.flags & FUNCTION_ON_TEMPORARY ) != 0 : ( one.flags & FUNCTION_ON_LVALUE ) != 0 && taken != TYPES_CONST )
		return made;

	made.rank = convert_same_unqualified ( t, object.type, made.reached ) ? CONVERT_EXACT : CONVERT_STANDARD;

	return made;

}

int32_t code::overloads_compare_fits ( translation& t, const argument_fit& a, const argument_fit& b ) {

	if ( a.ignored || b.ignored )
		return 0;

	if ( a.list != b.list && ( a.rank == CONVERT_USER ) == ( b.rank == CONVERT_USER ) )
		return a.list ? 1 : -1;

	if ( a.rank != b.rank )
		return a.rank < b.rank ? 1 : -1;

	if ( a.rank == CONVERT_REST )
		return 0;

	if ( a.counted >= 0 && b.counted >= 0 && a.counted != b.counted && types_at ( t.types, a.reached ).base == types_at ( t.types, b.reached ).base )
		return a.counted < b.counted ? 1 : -1;

	if ( a.rank == CONVERT_USER ) {

		if ( a.through != b.through || ( a.through < 0 && !convert_same_unqualified ( t, a.reached, b.reached ) ) )
			return 0;

		if ( a.second != b.second )
			return a.second < b.second ? 1 : -1;

	}

	int32_t x = a.reached;
	int32_t y = b.reached;

	if ( a.from_pointer && b.from_pointer ) {

		bool a_bool = types_kind ( t.types, x ) == type_kind::BOOL;
		bool b_bool = types_kind ( t.types, y ) == type_kind::BOOL;

		if ( a_bool != b_bool )
			return b_bool ? 1 : -1;

	}

	bool references = a.reference != type_kind::NONE && b.reference != type_kind::NONE;

	if ( references && a.temporary && a.reference != b.reference )
		return a.reference == type_kind::RVALUE ? 1 : -1;

	if ( types_is_pointer ( t.types, x ) && types_is_pointer ( t.types, y ) ) {

		x = types_at ( t.types, x ).base;
		y = types_at ( t.types, y ).base;

		bool a_void = types_kind ( t.types, x ) == type_kind::VOID;
		bool b_void = types_kind ( t.types, y ) == type_kind::VOID;

		if ( a_void != b_void )
			return b_void ? 1 : -1;

	} else if ( !references && convert_same_unqualified ( t, x, y ) )
		return 0;

	int64_t offset = 0;

	if ( convert_base_offset ( t, x, y, false, offset ) )
		return 1;

	if ( convert_base_offset ( t, y, x, false, offset ) )
		return -1;

	bool less = true;
	bool more = true;

	for ( ;; ) {

		uint8_t a_held = types_qualifiers ( t.types, x );
		uint8_t b_held = types_qualifiers ( t.types, y );

		less = less && ( a_held & ~b_held ) == 0;
		more = more && ( b_held & ~a_held ) == 0;

		if ( !types_is_pointer ( t.types, x ) || !types_is_pointer ( t.types, y ) )
			break;

		x = types_at ( t.types, x ).base;
		y = types_at ( t.types, y ).base;

	}

	return less == more || !convert_same_unqualified ( t, x, y ) ? 0 : less ? 1 : -1;

}

int32_t code::overloads_compare ( translation& t, const overload_candidate& a, const overload_candidate& b ) {

	bool better = false;
	bool worse = false;

	if ( a.function == b.function )
		return b.swapped ? 1 : -1;

	for ( int32_t i = 0; i < a.fits.count ( ); i++ ) {

		int32_t one = overloads_compare_fits ( t, a.fits [ i ], b.fits [ i ] );

		better = better || one > 0;
		worse = worse || one < 0;

	}

	if ( better || worse )
		return better && worse ? 0 : better ? 1 : -1;

	if ( ( a.template_index < 0 ) != ( b.template_index < 0 ) )
		return a.template_index < 0 ? 1 : -1;

	int32_t written = a.fits.count ( ) - ( a.has_object && b.has_object ? 1 : 0 );
	int32_t order = a.template_index < 0 ? constraints_order_functions ( t, a.function, b.function ) : ordering_functions ( t, a.template_index, b.template_index, written );

	if ( order != 0 )
		return order;

	if ( ( a.rewritten != 0 ) != ( b.rewritten != 0 ) )
		return a.rewritten == 0 ? 1 : -1;

	return a.swapped == b.swapped ? 0 : b.swapped ? 1 : -1;

}

int32_t code::overloads_from_template ( translation& t, int32_t template_index, const operand& callee, const operand* arguments, int32_t count, int32_t place ) {

	int32_t failures = t.quiet_failures;
	bool given = callee.explicit_count >= 0;

	t.quiet++;

	int32_t made = deduction_function ( t, template_index, given ? t.types.arguments.data ( ) + callee.explicit_first : nullptr, given ? callee.explicit_count : 0, arguments, count, place );

	t.quiet--;

	bool fine = t.quiet_failures == failures;

	t.quiet_failures = failures;

	return fine ? made : -1;

}

bool code::overloads_viable ( translation& t, int32_t function_index, const operand* object, const operand* arguments, int32_t count, stock::list < argument_fit >& fits ) {

	const function& one = t.functions [ function_index ];
	uint32_t flags = one.flags;
	const type_entry type = types_at ( t.types, one.type );

	if ( ( t.converting && ( flags & FUNCTION_EXPLICIT ) ) || ( count > type.count && !type.variadic ) )
		return false;

	for ( int32_t i = count; i < type.count; i++ )
		if ( i >= one.defaults_first.count ( ) || one.defaults_first [ i ] < 0 )
			return false;

	if ( !concepts_function_holds ( t, function_index ) )
		return false;

	if ( object ) {

		argument_fit made;

		if ( calls_is_member ( t, function_index ) && ( flags & FUNCTION_CONSTRUCTOR ) == 0 ) {

			made = overloads_object_fit ( t, *object, function_index );

			if ( made.rank == CONVERT_NONE )
				return false;

		} else
			made.ignored = true;

		fits.push ( made );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		argument_fit made;

		if ( i < type.count )
			made = overloads_fit ( t, arguments [ i ], t.types.lists [ type.first + i ] );
		else
			made.rank = CONVERT_REST;

		if ( made.rank == CONVERT_NONE )
			return false;

		fits.push ( made );

	}

	return true;

}

bool code::overloads_object_in_list ( const translation& t, const symbol& one ) {

	uint32_t flags = one.kind == symbol_kind::FUNCTION ? t.functions [ one.entity ].flags : one.kind == symbol_kind::TEMPLATE ? t.templates [ one.entity ].object_flags : 0;

	return ( flags & FUNCTION_SELF ) != 0;

}

bool code::overloads_same_c ( const translation& t, int32_t one_index, int32_t other_index ) {

	const function& one = t.functions [ one_index ];
	const function& other = t.functions [ other_index ];

	return ( one.flags & other.flags & FUNCTION_EXTERN_C ) != 0 && one.name == other.name && one.type == other.type;

}

void code::overloads_gather ( translation& t, const operand& callee, const operand* object, const operand* arguments, int32_t count, int32_t place, const stock::list < int32_t >& befriending, overload_set& into ) {

	stock::list < operand > listed;

	if ( object != nullptr ) {

		listed.push ( *object );
		listed.add ( arguments, count );

	}

	for ( int32_t head : reached_heads ( t, callee ) ) {

		for ( int32_t walk = head; walk >= 0; walk = attached_next ( t, walk ) ) {

			const symbol one = t.symbols [ walk ];
			bool in_list = object != nullptr && overloads_object_in_list ( t, one );
			const operand* values = in_list ? listed.data ( ) : arguments;
			int32_t values_count = in_list ? listed.count ( ) : count;
			overload_candidate made;

			if ( one.friend_of >= 0 && !befriending.has ( one.friend_of ) )
				continue;

			if ( one.kind == symbol_kind::FUNCTION && callee.explicit_count < 0 )
				made.function = one.entity;
			else if ( one.kind == symbol_kind::TEMPLATE && t.templates [ one.entity ].is_function ) {

				made.template_index = one.entity;
				made.function = overloads_from_template ( t, one.entity, callee, values, values_count, place );

			}

			bool known = made.function < 0;

			for ( const overload_candidate& other : into.candidates )
				known = known || other.function == made.function || overloads_same_c ( t, other.function, made.function );

			if ( known )
				continue;

			into.considered++;
			made.has_object = object != nullptr && !in_list;

			if ( overloads_viable ( t, made.function, in_list ? nullptr : object, values, values_count, made.fits ) )
				into.candidates.push ( stock::move ( made ) );

		}

	}

}

void code::overloads_space ( const translation& t, int32_t scope, stock::list < int32_t >& spaces ) {

	int32_t space = scopes_enclosing_namespace ( t, scope );

	if ( spaces.has ( space ) )
		return;

	spaces.push ( space );

	if ( t.scopes [ space ].inline_namespace )
		overloads_space ( t, t.scopes [ space ].parent, spaces );

	for ( int32_t inner : t.scopes [ space ].used )
		if ( t.scopes [ inner ].inline_namespace )
			overloads_space ( t, inner, spaces );

}

void code::overloads_spaces ( const translation& t, int32_t type, stock::list < int32_t >& spaces, stock::list < int32_t >& classes, int32_t nesting ) {

	const type_entry& one = types_at ( t.types, type );

	if ( nesting > OVERLOADS_MOST_NESTING )
		return;

	if ( one.kind == type_kind::POINTER || one.kind == type_kind::ARRAY || one.kind == type_kind::REFERENCE || one.kind == type_kind::RVALUE )
		overloads_spaces ( t, one.base, spaces, classes, nesting + 1 );

	if ( one.kind == type_kind::FUNCTION ) {

		overloads_spaces ( t, one.base, spaces, classes, nesting + 1 );

		for ( int32_t i = 0; i < one.count; i++ )
			overloads_spaces ( t, t.types.lists [ one.first + i ], spaces, classes, nesting + 1 );

	}

	if ( one.kind == type_kind::ENUM && one.entity >= 0 )
		overloads_space ( t, t.enums [ one.entity ].scope, spaces );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return;

	const record& holder = t.records [ one.entity ];

	overloads_space ( t, holder.scope, spaces );
	classes.push ( one.entity );

	for ( int32_t base : holder.bases )
		overloads_spaces ( t, t.records [ base ].type, spaces, classes, nesting + 1 );

	for ( int32_t i = 0; i < holder.arguments_count; i++ )
		if ( t.types.arguments [ holder.arguments_first + i ].kind == argument_kind::TYPE )
			overloads_spaces ( t, t.types.arguments [ holder.arguments_first + i ].type, spaces, classes, nesting + 1 );

}

void code::overloads_gather_associated ( translation& t, const operand& callee, const operand* arguments, int32_t count, int32_t place, overload_set& into ) {

	stock::list < int32_t > spaces;
	stock::list < int32_t > classes;

	for ( int32_t i = 0; i < count; i++ ) {

		instances_finish ( t, types_unqualified ( t.types, arguments [ i ].type ) );
		overloads_spaces ( t, arguments [ i ].type, spaces, classes, 0 );

	}

	for ( int32_t space : spaces ) {

		operand found = callee;

		found.seat = -1;
		found.symbol = scopes_head ( t, space, callee.name );

		if ( found.symbol >= 0 && attached_hidden ( t, found.symbol ) )
			found.symbol = attached_next ( t, found.symbol );
		overloads_gather ( t, found, nullptr, arguments, count, place, classes, into );

	}

}

void code::overloads_gather_operator ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool rewritten, bool swapped, overload_set& into ) {

	stock::writer spelled;
	operand given [ 2 ] = { operands [ swapped ? 1 : 0 ], operands [ count == 2 && !swapped ? 1 : 0 ] };
	overload_set found;
	operand callee;

	spelled.add ( "operator" );
	expressions_mark_text ( mark, spelled );
	callee.kind = operand_kind::OVERLOADS;
	callee.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );

	if ( types_is_record ( t.types, given [ 0 ].type ) ) {

		instances_finish ( t, given [ 0 ].type );

		int32_t members = t.records [ types_at ( t.types, types_unqualified ( t.types, given [ 0 ].type ) ).entity ].members;

		callee.symbol = mark == mark_of ( "=" ) ? scopes_head ( t, members, callee.name ) : scopes_find_here ( t, members, callee.name );
		overloads_gather ( t, callee, &given [ 0 ], given + 1, count - 1, place, { }, found );

	}

	callee.seat = t.current;
	callee.symbol = -1;

	for ( int32_t walk = t.current; walk >= 0 && callee.symbol < 0; walk = t.scopes [ walk ].parent )
		if ( t.scopes [ walk ].kind != scope_kind::RECORD )
			callee.symbol = scopes_find_plain ( t, walk, callee.name );

	overloads_gather ( t, callee, nullptr, given, count, place, { }, found );
	overloads_gather_associated ( t, callee, given, count, place, found );
	into.considered += found.considered;

	for ( overload_candidate& one : found.candidates ) {

		one.rewritten = rewritten ? mark : 0;
		one.swapped = swapped;

		if ( swapped )
			stock::swap ( one.fits [ 0 ], one.fits [ 1 ] );

		into.candidates.push ( stock::move ( one ) );

	}

}

int32_t code::overloads_best ( translation& t, const overload_set& from ) {

	int32_t best = 0;

	if ( from.candidates.empty ( ) )
		return OVERLOADS_NONE;

	for ( int32_t i = 1; i < from.candidates.count ( ); i++ )
		if ( overloads_compare ( t, from.candidates [ i ], from.candidates [ best ] ) > 0 )
			best = i;

	for ( int32_t i = 0; i < from.candidates.count ( ); i++ )
		if ( i != best && overloads_compare ( t, from.candidates [ best ], from.candidates [ i ] ) <= 0 )
			return OVERLOADS_TIE;

	return best;

}

bool code::overloads_implicit_object ( const translation& t, operand& object ) {

	int32_t type = captures_this_type ( t, t.emit );

	if ( type == 0 )
		return false;

	object.kind = operand_kind::ADDRESS;
	object.lvalue = true;
	object.type = types_at ( t.types, type ).base;

	return true;

}

void code::overloads_write_arguments ( const translation& t, const operand* arguments, int32_t count, stock::writer& out ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 )
			out.add ( ", " );

		if ( arguments [ i ].kind == operand_kind::OVERLOADS )
			out.add ( "a function" );
		else if ( arguments [ i ].kind == operand_kind::BRACED )
			out.add ( "a braced list" );
		else
			scopes_write_type ( t, arguments [ i ].type, out );

	}

}