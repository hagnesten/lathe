#include "code/compile/front/possible/possible.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/throws/throws.h"
#include "code/compile/front/traits/traits.h"
#include "code/compile/front/types/types.h"

void code::possible_join ( possible_answer& into, const possible_answer& part ) {

	into.holds = into.holds && part.holds;
	into.throws = into.throws || part.throws;
	into.trivial = into.trivial && part.trivial;

}

code::operand code::possible_value ( const translation& t, int32_t type ) {

	operand made;

	made.kind = operand_kind::ADDRESS;
	made.type = types_referred ( t.types, type );
	made.lvalue = types_kind ( t.types, type ) == type_kind::REFERENCE || types_kind ( t.types, made.type ) == type_kind::FUNCTION;

	return made;

}

code::own_kinds code::possible_declared ( translation& t, int32_t record_index, int32_t symbol ) {

	own_kinds made;

	for ( int32_t walk = symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		if ( t.symbols [ walk ].kind != symbol_kind::FUNCTION )
			continue;

		const type_entry shape = types_at ( t.types, t.functions [ t.symbols [ walk ].entity ].type );
		int32_t first = shape.count > 0 ? t.types.lists [ shape.first ] : 0;

		if ( shape.count < 1 || !convert_same_unqualified ( t, types_referred ( t.types, first ), t.records [ record_index ].type ) )
			continue;

		made.moves = made.moves || types_kind ( t.types, first ) == type_kind::RVALUE;
		made.copies = made.copies || types_kind ( t.types, first ) != type_kind::RVALUE;

	}

	return made;

}

int32_t code::possible_resolved ( translation& t, int32_t symbol, const operand& object, const operand* arguments, int32_t count, int32_t place ) {

	if ( symbol < 0 )
		return -1;

	operand callee;
	stock::list < operand > given;
	int32_t failures = t.quiet_failures;

	given.add ( arguments, count );
	callee.kind = operand_kind::OVERLOADS;
	callee.symbol = symbol;
	callee.object_type = object.type;
	callee.lvalue = object.lvalue;
	callee.type = types_builtin ( type_kind::VOID );
	t.quiet++;

	int32_t chosen = calls_resolve ( t, callee, given, place );

	t.quiet--;
	t.quiet_failures = failures;

	return chosen;

}

bool code::possible_allowed ( translation& t, int32_t function_index, int32_t type, int32_t place ) {

	int32_t failures = t.quiet_failures;

	t.quiet++;

	bool allowed = permission_function ( t, function_index, type, false, place );

	t.quiet--;
	t.quiet_failures = failures;

	return allowed;

}

code::possible_answer code::possible_call ( translation& t, int32_t function_index, const operand& object, const operand* arguments, int32_t count, int32_t place ) {

	possible_answer made;
	stock::list < operand > given;
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;
	bool asked = t.asks_throws;
	bool found = t.throws;

	given.add ( arguments, count );
	t.quiet++;
	t.discard = true;
	t.asks_throws = true;
	t.throws = false;

	made.holds = !expressions_is_bad ( calls_function ( t, function_index, 0, object.type, given, place ) ) && t.quiet_failures == failures;
	made.throws = t.throws;
	made.trivial = false;
	t.quiet--;
	t.quiet_failures = failures;
	t.discard = discard;
	t.asks_throws = asked;
	t.throws = found;

	return made;

}

code::possible_answer code::possible_destroy ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );
	possible_answer made;

	if ( one.kind == type_kind::ARRAY && one.length > 0 )
		return possible_destroy ( t, one.base );

	made.holds = one.kind != type_kind::VOID && one.kind != type_kind::FUNCTION && one.kind != type_kind::ARRAY;

	if ( one.kind != type_kind::RECORD || !scopes_complete ( t, type, t.at ) )
		return made;

	int32_t destructor = cleanup_destructor ( t, one.entity );

	if ( destructor >= 0 && !possible_allowed ( t, destructor, type, t.at ) )
		made.holds = false;

	if ( destructor >= 0 && ( t.functions [ destructor ].flags & FUNCTION_DEFAULTED ) == 0 ) {

		made.holds = made.holds && ( t.functions [ destructor ].flags & FUNCTION_DELETED ) == 0;
		made.throws = made.holds && throws_function ( t, destructor );
		made.trivial = false;

		return made;

	}

	made.trivial = destructor < 0 || ( t.functions [ destructor ].flags & FUNCTION_VIRTUAL ) == 0;

	const stock::list < int32_t > bases = t.records [ one.entity ].bases;
	const stock::list < int32_t > fields = t.records [ one.entity ].fields;
	permission_view inside ( t, one.entity );

	for ( int32_t base : bases ) {

		t.part_of = base;
		possible_join ( made, possible_destroy ( t, t.records [ base ].type ) );

	}

	t.part_of = -1;

	for ( int32_t index : fields )
		possible_join ( made, possible_destroy ( t, t.fields [ index ].type ) );

	made.holds = made.holds && ( made.trivial || !t.records [ one.entity ].is_union );

	return made;

}

bool code::possible_start_throws ( translation& t, int32_t record_index, int32_t field_index, int32_t place ) {

	int32_t failures = t.quiet_failures;
	bool discard = t.discard;
	bool asked = t.asks_throws;
	bool found = t.throws;

	t.quiet++;
	t.discard = true;
	t.asks_throws = true;
	t.throws = false;
	initialize_member ( t, init_place ( ), record_index, field_index, place );

	bool throws = t.throws;

	t.quiet--;
	t.quiet_failures = failures;
	t.discard = discard;
	t.asks_throws = asked;
	t.throws = found;

	return throws;

}

code::possible_answer code::possible_default ( translation& t, int32_t type, int32_t place ) {

	const type_entry one = types_at ( t.types, type );
	possible_answer made;

	if ( one.kind == type_kind::ARRAY )
		return possible_default ( t, one.base, place );

	made.holds = !types_is_reference ( t.types, type );

	if ( one.kind != type_kind::RECORD )
		return made;

	int32_t constructors = initialize_constructors ( t, type );

	if ( constructors >= 0 ) {

		operand object = possible_value ( t, types_unqualified ( t.types, type ) );
		int32_t chosen = possible_resolved ( t, constructors, object, nullptr, 0, place );

		made.holds = chosen >= 0 && possible_allowed ( t, chosen, type, place );

		if ( chosen >= 0 && ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) == 0 )
			return possible_call ( t, chosen, object, nullptr, 0, place );

	}

	const stock::list < int32_t > bases = t.records [ one.entity ].bases;
	const stock::list < int32_t > fields = t.records [ one.entity ].fields;

	made.trivial = t.records [ one.entity ].vfptr == ENTITIES_NO_VFPTR && t.records [ one.entity ].vbases.empty ( );

	permission_view inside ( t, one.entity );

	for ( int32_t base : bases ) {

		t.part_of = base;
		possible_join ( made, possible_default ( t, t.records [ base ].type, place ) );

	}

	t.part_of = -1;

	for ( int32_t index : fields ) {

		const field member = t.fields [ index ];

		if ( member.init_first >= 0 ) {

			made.trivial = false;
			made.throws = made.throws || possible_start_throws ( t, one.entity, index, place );

			continue;

		}

		possible_join ( made, possible_default ( t, member.type, place ) );
		made.holds = made.holds && ( !types_is_const ( t.types, member.type ) || types_is_record ( t.types, member.type ) );

	}

	made.holds = made.holds && ( made.trivial || !t.records [ one.entity ].is_union || t.records [ one.entity ].vfptr == ENTITIES_NO_VFPTR );

	return made;

}

bool code::possible_takes_const ( translation& t, int32_t record_index, int32_t chosen, bool assigning ) {

	if ( chosen >= 0 )
		return types_is_const ( t.types, types_referred ( t.types, t.types.lists [ types_at ( t.types, t.functions [ chosen ].type ).first ] ) );

	int32_t type = t.records [ record_index ].type;
	bool written = false;

	for ( int32_t walk = assigning ? scopes_head ( t, t.records [ record_index ].members, names_intern ( t.names, "operator=" ) ) : initialize_constructors ( t, type ); walk >= 0; walk = t.symbols [ walk ].next ) {

		if ( t.symbols [ walk ].kind != symbol_kind::FUNCTION || ( t.functions [ t.symbols [ walk ].entity ].flags & FUNCTION_DEFAULTED ) )
			continue;

		const type_entry shape = types_at ( t.types, t.functions [ t.symbols [ walk ].entity ].type );
		int32_t first = shape.count > 0 ? t.types.lists [ shape.first ] : 0;

		if ( shape.count < 1 || types_kind ( t.types, first ) == type_kind::RVALUE || !convert_same_unqualified ( t, types_referred ( t.types, first ), type ) )
			continue;

		if ( types_kind ( t.types, first ) != type_kind::REFERENCE || types_is_const ( t.types, types_referred ( t.types, first ) ) )
			return true;

		written = true;

	}

	if ( written )
		return false;

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	const stock::list < int32_t > fields = t.records [ record_index ].fields;

	for ( int32_t base : bases )
		if ( !possible_takes_const ( t, base, -1, assigning ) )
			return false;

	for ( int32_t index : fields ) {

		int32_t held = types_unqualified ( t.types, t.fields [ index ].type );

		while ( types_kind ( t.types, held ) == type_kind::ARRAY )
			held = types_unqualified ( t.types, types_at ( t.types, held ).base );

		if ( types_kind ( t.types, held ) == type_kind::RECORD && types_at ( t.types, held ).entity >= 0 && !t.fields [ index ].is_mutable && !possible_takes_const ( t, types_at ( t.types, held ).entity, -1, assigning ) )
			return false;

	}

	return true;

}

code::operand code::possible_source ( translation& t, int32_t record_index, int32_t chosen, const operand& given, bool assigning, int32_t place ) {

	operand source = given;
	bool copies = false;

	if ( given.lvalue ) {

		if ( possible_takes_const ( t, record_index, chosen, assigning ) )
			source.type = types_qualified ( t.types, given.type, types_qualifiers ( t.types, given.type ) | TYPES_CONST );

		return source;

	}

	if ( chosen >= 0 ) {

		copies = types_kind ( t.types, t.types.lists [ types_at ( t.types, t.functions [ chosen ].type ).first ] ) != type_kind::RVALUE;

	} else {

		own_kinds constructed = possible_declared ( t, record_index, initialize_constructors ( t, t.records [ record_index ].type ) );
		own_kinds assigned = possible_declared ( t, record_index, scopes_head ( t, t.records [ record_index ].members, names_intern ( t.names, "operator=" ) ) );

		copies = !( assigning ? assigned : constructed ).moves && ( constructed.copies || assigned.copies || cleanup_destructor ( t, record_index ) >= 0 || !possible_members ( t, record_index, given, assigning, place ).holds );

	}

	if ( copies ) {

		source.lvalue = true;
		source.type = types_qualified ( t.types, given.type, types_qualifiers ( t.types, given.type ) | TYPES_CONST );

	}

	return source;

}

code::possible_answer code::possible_copy ( translation& t, int32_t type, const operand& given, bool assigning, int32_t place ) {

	const type_entry one = types_at ( t.types, type );
	possible_answer made;

	if ( one.kind == type_kind::ARRAY ) {

		operand element = given;

		element.type = types_qualified ( t.types, one.base, types_qualifiers ( t.types, given.type ) );

		return possible_copy ( t, one.base, element, assigning, place );

	}

	made.holds = !assigning || ( !types_is_reference ( t.types, type ) && ( one.kind == type_kind::RECORD || !types_is_const ( t.types, type ) ) );

	if ( one.kind != type_kind::RECORD || !scopes_complete ( t, type, place ) )
		return made;

	int32_t members = t.records [ one.entity ].members;
	int32_t constructors = initialize_constructors ( t, type );
	int32_t assignments = scopes_head ( t, members, names_intern ( t.names, "operator=" ) );
	int32_t candidates = assigning ? assignments : constructors;
	own_kinds own = possible_declared ( t, one.entity, candidates );
	own_kinds other = possible_declared ( t, one.entity, assigning ? constructors : assignments );
	operand object = possible_value ( t, assigning ? type : types_unqualified ( t.types, type ) );

	object.lvalue = true;

	int32_t chosen = possible_resolved ( t, candidates, object, &given, 1, place );
	bool from_template = chosen >= 0 && t.functions [ chosen ].template_index >= 0;

	if ( from_template && !own.copies && !own.moves && ( !given.lvalue || types_is_const ( t.types, given.type ) ) )
		chosen = -1;

	if ( chosen >= 0 && ( t.functions [ chosen ].flags & FUNCTION_DEFAULTED ) == 0 )
		return possible_call ( t, chosen, object, &given, 1, place );

	if ( chosen >= 0 )
		made.holds = made.holds && possible_allowed ( t, chosen, type, place );
	else
		made.holds = !own.copies && !own.moves && !other.moves && ( !assigning || !types_is_const ( t.types, type ) );

	possible_join ( made, possible_members ( t, one.entity, possible_source ( t, one.entity, chosen, given, assigning, place ), assigning, place ) );

	return made;

}

code::possible_answer code::possible_members ( translation& t, int32_t record_index, const operand& given, bool assigning, int32_t place ) {

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	const stock::list < int32_t > fields = t.records [ record_index ].fields;
	uint8_t qualifiers = types_qualifiers ( t.types, given.type );
	uint64_t key = static_cast < uint64_t > ( record_index ) << 10 | static_cast < uint64_t > ( qualifiers ) << 2 | ( given.lvalue ? 2 : 0 ) | ( assigning ? 1 : 0 );
	int32_t known = stock::lookup_find ( t.copied, key );
	bool converting = t.converting;
	operand source = given;
	possible_answer made;

	if ( known >= 0 ) {

		made.holds = ( known & 1 ) != 0;
		made.throws = ( known & 2 ) != 0;
		made.trivial = ( known & 4 ) != 0;

		return made;

	}

	made.trivial = t.records [ record_index ].vfptr == ENTITIES_NO_VFPTR && t.records [ record_index ].vbases.empty ( );
	t.converting = false;

	permission_view inside ( t, record_index );

	for ( int32_t base : bases ) {

		t.part_of = base;
		source.type = types_qualified ( t.types, t.records [ base ].type, qualifiers );
		possible_join ( made, possible_copy ( t, t.records [ base ].type, source, assigning, place ) );

	}

	t.part_of = -1;

	for ( int32_t index : fields ) {

		int32_t field_type = t.fields [ index ].type;

		source.type = types_qualified ( t.types, types_referred ( t.types, field_type ), t.fields [ index ].is_mutable ? qualifiers & ~TYPES_CONST : qualifiers );
		possible_join ( made, possible_copy ( t, field_type, source, assigning, place ) );
		made.holds = made.holds && ( assigning || ( possible_destroy ( t, field_type ).holds && ( !given.lvalue || types_kind ( t.types, field_type ) != type_kind::RVALUE ) ) );

	}

	made.holds = made.holds && ( made.trivial || !t.records [ record_index ].is_union );
	t.converting = converting;

	if ( !t.throws_circular )
		stock::lookup_set ( t.copied, key, ( made.holds ? 1 : 0 ) | ( made.throws ? 2 : 0 ) | ( made.trivial ? 4 : 0 ) );

	return made;

}

code::possible_answer code::possible_construct ( translation& t, int32_t type, const operand* arguments, int32_t count, int32_t place ) {

	const type_entry one = types_at ( t.types, type );
	possible_answer made;

	made.holds = false;

	if ( types_is_reference ( t.types, type ) )
		return count == 1 ? possible_convert ( t, arguments [ 0 ], type, place ) : made;

	if ( one.kind == type_kind::VOID || one.kind == type_kind::FUNCTION || ( one.kind == type_kind::ARRAY && ( one.length <= 0 || count > 0 ) ) )
		return made;

	possible_answer destroyed = possible_destroy ( t, type );

	if ( count == 0 ) {

		made = possible_default ( t, type, place );
		made.holds = made.holds && ( one.kind != type_kind::RECORD || !dynamic_abstract ( t, one.entity ) );
		possible_join ( made, destroyed );

		return made;

	}

	if ( one.kind != type_kind::RECORD ) {

		const type_entry from = types_at ( t.types, types_unqualified ( t.types, arguments [ 0 ].type ) );
		int32_t conversion = count == 1 ? conversions_find ( t, arguments [ 0 ], type, conversion_result::VALUE, true ) : CONVERSIONS_NONE;

		if ( conversion >= 0 )
			return possible_call ( t, conversion, arguments [ 0 ], nullptr, 0, place );

		made.holds = count == 1 && ( overloads_standard_fit ( t, arguments [ 0 ], type ).rank != CONVERT_NONE || ( one.kind == type_kind::BOOL && from.kind == type_kind::NULLPTR ) );

		return made;

	}

	if ( dynamic_abstract ( t, one.entity ) )
		return made;

	operand object = possible_value ( t, types_unqualified ( t.types, type ) );
	int64_t offset = 0;

	if ( count == 1 && ( convert_same_unqualified ( t, arguments [ 0 ].type, object.type ) || convert_base_offset ( t, arguments [ 0 ].type, object.type, false, offset ) ) ) {

		made = possible_copy ( t, object.type, arguments [ 0 ], false, place );

	} else {

		int32_t chosen = possible_resolved ( t, initialize_constructors ( t, type ), object, arguments, count, place );
		int32_t conversion = chosen < 0 && count == 1 ? conversions_find ( t, arguments [ 0 ], object.type, conversion_result::VALUE, true ) : CONVERSIONS_NONE;

		if ( chosen >= 0 )
			made = possible_call ( t, chosen, object, arguments, count, place );
		else if ( conversion >= 0 )
			made = possible_call ( t, conversion, arguments [ 0 ], nullptr, 0, place );

		if ( !made.holds && chosen < 0 && traits_aggregate ( t, one.entity ) )
			made = possible_spread ( t, one.entity, arguments, count, place );

	}

	possible_join ( made, destroyed );

	return made;

}

code::possible_answer code::possible_spread ( translation& t, int32_t record_index, const operand* arguments, int32_t count, int32_t place ) {

	const record whole = t.records [ record_index ];
	int32_t bases = whole.bases.count ( );
	int32_t limit = whole.is_union ? 1 : bases + whole.fields.count ( );
	possible_answer made;

	made.holds = count <= limit;

	for ( int32_t i = 0; i < limit && made.holds; i++ ) {

		bool starts = i >= bases && t.fields [ whole.fields [ i - bases ] ].init_first >= 0;
		int32_t type = i < bases ? t.records [ whole.bases [ i ] ].type : t.fields [ whole.fields [ i - bases ] ].type;

		if ( i < count )
			possible_join ( made, possible_convert ( t, arguments [ i ], type, place ) );
		else if ( !starts )
			possible_join ( made, possible_construct ( t, type, nullptr, 0, place ) );

	}

	return made;

}

code::possible_answer code::possible_convert ( translation& t, const operand& given, int32_t type, int32_t place ) {

	possible_answer made;
	argument_fit fit = overloads_fit ( t, given, type );
	int32_t target = types_unqualified ( t.types, types_referred ( t.types, type ) );

	made.holds = fit.rank != CONVERT_NONE && types_kind ( t.types, type ) != type_kind::ARRAY && types_kind ( t.types, type ) != type_kind::FUNCTION;

	if ( !made.holds )
		return made;

	if ( fit.through >= 0 ) {

		bool builds = ( t.functions [ fit.through ].flags & FUNCTION_CONSTRUCTOR ) != 0;

		made = possible_call ( t, fit.through, builds ? possible_value ( t, target ) : given, &given, builds ? 1 : 0, place );

	} else if ( types_is_record ( t.types, type ) ) {

		bool converting = t.converting;

		t.converting = true;
		made = possible_copy ( t, target, given, false, place );
		t.converting = converting;

	}

	if ( types_is_record ( t.types, type ) )
		made.holds = made.holds && possible_destroy ( t, target ).holds && !dynamic_abstract ( t, types_at ( t.types, target ).entity );

	return made;

}

void code::possible_say_unassignable ( translation& t, int32_t type, int32_t place ) {

	int32_t record_index = types_at ( t.types, type ).entity;
	own_kinds built = possible_declared ( t, record_index, initialize_constructors ( t, t.records [ record_index ].type ) );
	own_kinds assigned = possible_declared ( t, record_index, scopes_head ( t, t.records [ record_index ].members, names_intern ( t.names, "operator=" ) ) );
	const char* reason = ": one of its bases or members cannot be";
	stock::writer message;

	if ( assigned.moves && !assigned.copies )
		reason = " from this: it declares only a move assignment, so it has no copy assignment";
	else if ( built.moves && !assigned.copies )
		reason = ": it declares a move constructor, so it has no assignment of its own";

	scopes_write_type ( t, types_unqualified ( t.types, type ), message );
	message.add ( " cannot be assigned" ).add ( reason );
	read_problem ( t, place, message );

}

code::possible_answer code::possible_assign ( translation& t, const operand& to, const operand& from, int32_t place ) {

	const type_entry one = types_at ( t.types, to.type );
	possible_answer made;

	made.holds = false;

	if ( one.kind != type_kind::RECORD ) {

		if ( !to.lvalue || types_is_const ( t.types, to.type ) || one.kind == type_kind::VOID || one.kind == type_kind::ARRAY || one.kind == type_kind::FUNCTION )
			return made;

		return possible_convert ( t, from, types_unqualified ( t.types, to.type ), place );

	}

	int64_t offset = 0;

	if ( convert_same_unqualified ( t, from.type, to.type ) || convert_base_offset ( t, from.type, to.type, false, offset ) )
		return possible_copy ( t, to.type, from, true, place );

	if ( !scopes_complete ( t, to.type, place ) )
		return made;

	int32_t chosen = possible_resolved ( t, scopes_head ( t, t.records [ one.entity ].members, names_intern ( t.names, "operator=" ) ), to, &from, 1, place );

	if ( chosen >= 0 )
		return possible_call ( t, chosen, to, &from, 1, place );

	made = possible_convert ( t, from, types_unqualified ( t.types, to.type ), place );

	if ( made.holds )
		possible_join ( made, possible_copy ( t, to.type, possible_value ( t, types_unqualified ( t.types, to.type ) ), true, place ) );

	made.trivial = false;

	return made;

}