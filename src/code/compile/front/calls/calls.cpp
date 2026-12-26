#include "code/compile/front/calls/calls.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/hidden_offsets/hidden_offsets.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/immediate/immediate.h"
#include "code/compile/front/exceptions/thrown/thrown.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/lanes/lanes.h"
#include "code/compile/front/wide/wide_calls/wide_calls.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/passing/passing.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reached/reached.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/defaulted/defaulted.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/constants/constants.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/throws/throws.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/system_names/linked/linked.h"

bool code::calls_is_member ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.record >= 0 && ( one.flags & FUNCTION_STATIC ) == 0;

}

int32_t code::calls_resolve ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place ) {

	bool of_class = callee.symbol >= 0 && t.scopes [ t.symbols [ callee.symbol ].scope ].kind == scope_kind::RECORD;
	operand object;
	overload_set set;

	if ( callee.object_type != 0 ) {

		object.kind = operand_kind::ADDRESS;
		object.lvalue = callee.lvalue;
		object.type = callee.object_type;

	}

	bool with_object = of_class && ( callee.object_type != 0 || overloads_implicit_object ( t, object ) );

	overloads_gather ( t, callee, with_object ? &object : nullptr, arguments.data ( ), arguments.count ( ), place, { }, set );

	if ( callee.name >= 0 && !of_class )
		overloads_gather_associated ( t, callee, arguments.data ( ), arguments.count ( ), place, set );

	int32_t best = overloads_best ( t, set );

	if ( best >= 0 )
		return set.candidates [ best ].function;

	int32_t name = callee.symbol >= 0 ? t.symbols [ callee.symbol ].name : callee.name;
	const char* letters = names_letters ( t.names, name );
	stock::writer message;
	stock::writer called;

	if ( letters [ 0 ] == '(' ) {

		called.add ( stock::equal ( letters, DECLARATIONS_CONSTRUCTOR ) ? "constructor of " : "destructor of " );
		scopes_write_name ( t, t.symbols [ callee.symbol ].scope, called );

	} else
		called.add ( letters );

	if ( best == OVERLOADS_TIE )
		message.add ( "the call to " ).add ( called.get ( ), called.size ( ) ).add ( " is ambiguous" );
	else if ( callee.symbol < 0 && set.considered == 0 )
		message.add ( letters ).add ( " is not declared" );
	else {

		message.add ( "no " ).add ( called.get ( ), called.size ( ) ).add ( set.considered > 0 ? " takes these arguments: (" : " can be called here: (" );
		overloads_write_arguments ( t, arguments.data ( ), arguments.count ( ), message );
		message.add ( ")" );

	}

	read_problem ( t, place, message );

	return -1;

}

code::operand code::calls_default ( translation& t, int32_t function_index, int32_t index, int32_t place ) {

	const function& one = t.functions [ function_index ];
	int32_t first = one.defaults_first [ index ];
	int32_t end = one.defaults_end [ index ];
	int32_t called_at = t.called_at;
	replay_state before;

	templates_save ( t, before );
	t.current = one.defaults_context >= 0 ? one.defaults_context : one.context;
	t.at = first;
	t.owner.kind = owner_kind::ARGUMENT;
	t.owner.index = function_index;
	t.called_at = called_at >= 0 ? called_at : place;

	operand value;

	if ( read_mark ( t, "{" ) ) {

		int32_t type = t.types.lists [ types_at ( t.types, one.type ).first + index ];

		value = calls_braced ( t, expressions_braced ( t ), types_is_reference ( t.types, type ) ? types_at ( t.types, type ).base : type, place );

	} else {

		value = expressions_assignment ( t );

	}

	if ( t.at != end && !expressions_is_bad ( value ) )
		read_problem ( t, first, "this default argument does not end where expected" );

	templates_restore ( t, before );
	t.called_at = called_at;

	return value;

}

code::operand code::calls_braced ( translation& t, const operand& value, int32_t type, int32_t place ) {

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry shape = types_at ( t.types, plain );
	stock::list < operand > values;

	if ( shape.kind == type_kind::ARRAY && shape.length < 0 && lists_values ( t, value, values ) )
		plain = types_array ( t.types, shape.base, values.count ( ) );

	if ( !scopes_complete ( t, plain, place ) )
		return expressions_bad ( );

	int64_t size = scopes_size ( t, plain );
	init_place at;
	operand made;

	at.address = lower_slot ( t, size > 0 ? size : 1, scopes_align ( t, plain ) );

	{

		braced_view inside ( t, value );

		aggregates_braced ( t, at, plain, place );

	}

	cleanup_temporary ( t, at.address, plain );
	made.kind = operand_kind::ADDRESS;
	made.type = shape.kind == type_kind::ARRAY ? types_unqualified ( t.types, type ) : plain;
	made.value = at.address;
	made.fresh = true;
	made.place = place;

	return made;

}

void code::calls_pass_rest ( translation& t, passing_call& call, const operand& given, bool open, int32_t place ) {

	if ( given.kind == operand_kind::BRACED || given.kind == operand_kind::OVERLOADS ) {

		read_problem ( t, place, "an argument for ... needs a type of its own" );

		return;

	}

	operand value = bitfields_promoted ( t, given );

	if ( types_is_record ( t.types, value.type ) )
		return passing_give ( t, call, passing_shape ( t, value.type ), calls_pass ( t, value, types_unqualified ( t.types, value.type ), place ) );

	bool floating = types_is_floating ( t.types, value.type );

	if ( floating && types_kind ( t.types, value.type ) == type_kind::FLOAT )
		value = convert_arithmetic ( t, value, types_builtin ( type_kind::DOUBLE ) );
	else if ( floating )
		value = convert_arithmetic ( t, value, value.type );
	else if ( types_is_arithmetic ( t.types, value.type ) || types_kind ( t.types, value.type ) == type_kind::ENUM )
		value = convert_arithmetic ( t, value, convert_promote ( t, value.type ) );

	int32_t passed = passing_by_address ( t, value.type ) ? convert_address ( t, value ).value : convert_materialize ( t, value );

	if ( floating && !open && t.module.system == os::system_kind::WINDOWS && !passing_is_arm ( t ) )
		passing_give ( t, call, passed_shape ( ), lower_add ( t, ir_op::BITS, ir_type::I64, passed ) );
	else
		passing_give ( t, call, passing_shape ( t, value.type ), passed );

}

bool code::calls_bind ( translation& t, int32_t function_index, const operand& given, operand& out, int32_t place ) {

	int32_t taken = t.types.lists [ types_at ( t.types, t.functions [ function_index ].type ).first ];

	out.kind = operand_kind::ADDRESS;
	out.lvalue = true;
	out.type = types_referred ( t.types, taken );
	out.value = calls_pass ( t, given, types_is_reference ( t.types, taken ) ? taken : types_reference ( t.types, taken ), place );
	out.place = place;

	return out.value >= 0 || !lower_live ( t );

}

int32_t code::calls_pass ( translation& t, const operand& given, int32_t type, int32_t place ) {

	operand value = given;

	if ( given.kind == operand_kind::BRACED ) {

		value = calls_braced ( t, given, types_is_reference ( t.types, type ) ? types_at ( t.types, type ).base : type, place );

		if ( expressions_is_bad ( value ) )
			return -1;

		if ( !types_is_record ( t.types, value.type ) && types_kind ( t.types, value.type ) != type_kind::ARRAY && !types_is_reference ( t.types, type ) )
			value = convert_value ( t, value );

	}

	value = conversions_refer ( t, value, type, place );

	int32_t wanted = types_is_reference ( t.types, type ) ? types_at ( t.types, type ).base : type;
	int64_t slice = 0;
	int32_t plain = types_unqualified ( t.types, wanted );
	int32_t constructors = types_is_record ( t.types, type ) && value.kind == operand_kind::ADDRESS && types_is_record ( t.types, value.type ) ? initialize_constructors ( t, wanted ) : -1;
	bool same = constructors >= 0 && convert_same_unqualified ( t, value.type, wanted );
	bool built = same ? initialize_greedy ( t, constructors, plain, value, false, place ) : constructors >= 0 && convert_base_offset ( t, value.type, wanted, false, slice ) && initialize_nearer ( t, constructors, plain, value, false, place );

	if ( !built && !types_is_reference ( t.types, type ) && types_is_record ( t.types, wanted ) && value.kind == operand_kind::ADDRESS && convert_base_offset ( t, value.type, wanted, false, slice ) ) {

		value.value = convert_base_address ( t, value.value, value.type, wanted );
		value.type = types_qualified ( t.types, types_unqualified ( t.types, wanted ), types_at ( t.types, value.type ).qualifiers );
		value.lvalue = true;

	}

	if ( broad_vectors_as_value ( t, wanted ) && !convert_same_unqualified ( t, value.type, wanted ) )
		value = convert_to ( t, value, wanted, place, false );
	else if ( types_is_record ( t.types, type ) && initialize_constructors ( t, wanted ) < 0 )
		value = initialize_as_class ( t, wanted, value, false, place );

	if ( built || ( types_is_record ( t.types, wanted ) && !convert_same_unqualified ( t, value.type, wanted ) && !convert_base_offset ( t, value.type, wanted, false, slice ) && initialize_constructors ( t, wanted ) >= 0 ) ) {

		operand made = expressions_temporary ( t, types_unqualified ( t.types, wanted ), place );
		stock::list < operand > arguments;

		arguments.push ( value );

		if ( expressions_is_bad ( made ) || !initialize_construct ( t, made.value, made.type, arguments, true, place ) )
			return -1;

		cleanup_temporary ( t, made.value, made.type );
		value = made;

	}

	if ( types_is_reference ( t.types, type ) ) {

		return initialize_reference ( t, type, value, false, place );

	}

	if ( types_is_record ( t.types, type ) ) {

		if ( !convert_same_unqualified ( t, value.type, type ) ) {

			read_problem ( t, place, "this value cannot be passed as that class" );

			return -1;

		}

		operand source = convert_address ( t, value );
		passed_shape shape = passing_shape ( t, type );
		bool by_words = shape.kind == passed_kind::WORDS && passing_held ( shape ) == shape.size;

		if ( by_words || shape.kind == passed_kind::NOTHING || ( shape.kind == passed_kind::STACK && value.fresh ) ) {

			if ( value.fresh )
				cleanup_release ( t, source.value );

			return source.value;

		}

		if ( value.fresh && shape.kind == passed_kind::ADDRESS && t.module.system == os::system_kind::LINUX )
			return source.value;

		int32_t copy = lower_slot ( t, passing_held ( shape ), scopes_align ( t, type ) );

		initialize_copy ( t, copy, value, type, place );

		if ( t.module.system == os::system_kind::LINUX )
			cleanup_temporary ( t, copy, type );

		return copy;

	}

	operand converted = convert_to ( t, value, type, place, false );

	return passing_by_address ( t, type ) ? convert_address ( t, converted ).value : convert_materialize ( t, converted );

}

int64_t code::calls_argument_bytes ( translation& t, int32_t function_type ) {

	const type_entry type = types_at ( t.types, function_type );
	int64_t bytes = 0;

	for ( int32_t i = 0; i < type.count; i++ )
		bytes += ( scopes_size ( t, t.types.lists [ type.first + i ] ) + 7 ) / 8 * 8;

	return bytes;

}

bool code::calls_only_floats ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return calls_only_floats ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return types_is_floating ( t.types, type );

	const record whole = t.records [ one.entity ];
	bool floats = !whole.bases.empty ( ) || !whole.fields.empty ( );

	for ( int32_t base : whole.bases )
		floats = floats && calls_only_floats ( t, t.records [ base ].type );

	for ( int32_t field : whole.fields )
		floats = floats && calls_only_floats ( t, t.fields [ field ].type );

	return floats;

}

void code::calls_check_vector ( translation& t, int32_t function_type, bool member, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );

	if ( ( type.qualifiers & TYPES_VECTOR_CALL ) == 0 )
		return;

	bool fits = !types_is_record ( t.types, type.base ) || !calls_only_floats ( t, type.base );

	for ( int32_t i = 0; i < type.count; i++ ) {

		int32_t given = t.types.lists [ type.first + i ];

		fits = fits && !( calls_only_floats ( t, given ) && ( types_is_record ( t.types, given ) || i + ( member ? 1 : 0 ) >= 4 ) );

	}

	if ( !fits )
		read_problem ( t, place, "__vectorcall with classes of floats or floats past the fourth parameter is not supported" );

}

bool code::calls_returns_twice ( const translation& t, int32_t symbol ) {

	const char* const names [ ] = { "_setjmp", "_setjmpex", "setjmp", "sigsetjmp", "__sigsetjmp", "getcontext", "vfork" };

	for ( const char* name : names )
		if ( symbol >= 0 && t.module.symbols [ symbol ].name == name )
			return true;

	return false;

}

code::operand code::calls_emit ( translation& t, int32_t function_type, bool member, int32_t this_value, int32_t callee_value, int32_t symbol, stock::list < operand >& arguments, int32_t hidden, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );
	int32_t result = type.base;
	bool unmade = t.discard && types_is_record ( t.types, result );
	int32_t sret = -1;

	if ( types_is_record ( t.types, result ) && !unmade && !scopes_complete ( t, result, place ) )
		return expressions_bad ( );

	bool memory = !unmade && passing_in_memory ( t, result, member );
	bool linux = t.module.system == os::system_kind::LINUX;
	bool open = c_open_parameters ( t, function_type );
	passing_call call;

	calls_check_vector ( t, function_type, member, place );

	call.state.system = t.module.system;
	call.state.processor = t.module.processor;
	call.state.open = type.variadic;

	if ( memory )
		sret = lower_slot ( t, scopes_size ( t, result ), scopes_align ( t, result ) );

	if ( memory && linux )
		passing_give ( t, call, passing_result_place ( t, result, member ), sret );

	if ( member )
		passing_give ( t, call, passed_shape ( ), this_value );

	if ( hidden >= 0 && ( linux || type.variadic ) )
		passing_give ( t, call, linux ? passed_shape ( ) : passing_flag ( ), hidden );

	if ( memory && !linux )
		passing_give ( t, call, passing_result_place ( t, result, member ), sret );

	int32_t depth = cleanup_depth ( t );

	for ( int32_t i = 0; i < arguments.count ( ) && i < type.count; i++ ) {

		int32_t wanted = t.types.lists [ type.first + i ];
		int32_t value = calls_pass ( t, arguments [ i ], wanted, place );

		if ( types_is_record ( t.types, wanted ) && !linux )
			cleanup_hold ( t, value, wanted, false, -1 );

		if ( !unmade )
			passing_give ( t, call, passing_shape ( t, wanted ), value );

	}

	for ( int32_t i = type.count; i < arguments.count ( ); i++ )
		calls_pass_rest ( t, call, arguments [ i ], open, place );

	operand made;

	made.place = place;
	made.type = types_referred ( t.types, result );

	if ( unmade ) {

		made.kind = operand_kind::ADDRESS;
		made.fresh = true;

		return made;

	}

	if ( hidden >= 0 && !linux && !type.variadic )
		passing_give ( t, call, passing_flag ( ), hidden );

	passing_finish ( t, call );
	cleanup_let_go ( t, depth );

	if ( lower_function ( t ) && calls_returns_twice ( t, symbol ) ) {

		lower_function ( t )->pinned = true;

		if ( !linux && call.values.count ( ) == 1 )
			call.values.push ( ir_outgoing ( *lower_function ( t ), 0, 0 ) );

	}

	int32_t called = lower_call ( t, passing_result ( t, result, member ), callee_value, callee_value >= 0 ? -1 : symbol, call.values.data ( ), call.values.count ( ) );

	if ( called >= 0 && ( linux ? type.variadic : open ) )
		lower_function ( t )->values [ called ].flags |= IR_COUNTED;

	if ( called >= 0 && memory && passing_placed ( t, result, member ) )
		lower_function ( t )->values [ called ].flags |= IR_PLACED;

	if ( ( type.qualifiers & TYPES_NOEXCEPT ) == 0 )
		pads_guard ( t, called );

	if ( types_kind ( t.types, result ) == type_kind::VOID )
		return made;

	if ( types_is_reference ( t.types, result ) ) {

		made.kind = operand_kind::ADDRESS;
		made.lvalue = types_kind ( t.types, result ) == type_kind::REFERENCE;
		made.acted = true;
		made.value = called;

		return made;

	}

	if ( memory ) {

		made.kind = operand_kind::ADDRESS;
		made.value = sret;
		made.fresh = true;
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	if ( types_is_record ( t.types, result ) ) {

		made.kind = operand_kind::ADDRESS;
		made.value = passing_keep ( t, result, called );
		made.fresh = true;
		cleanup_temporary ( t, made.value, made.type );

		return made;

	}

	made.kind = operand_kind::VALUE;
	made.type = types_unqualified ( t.types, result );
	made.value = called;

	return sized_is ( t, result ) ? sized_settled ( t, made ) : made;

}

int32_t code::calls_forward ( translation& t, int32_t callee, int32_t symbol, int32_t self, int32_t hidden, int32_t sret ) {

	const type_entry type = types_at ( t.types, t.functions [ t.emissions [ t.emit ].function ].type );
	const stock::list < int32_t > arrived = t.emissions [ t.emit ].arrived;
	bool linux = t.module.system == os::system_kind::LINUX;
	passing_call call;

	call.state.system = t.module.system;
	call.state.processor = t.module.processor;

	if ( sret >= 0 && linux )
		passing_give ( t, call, passing_result_place ( t, type.base, true ), sret );

	passing_give ( t, call, passed_shape ( ), self );

	if ( hidden >= 0 )
		passing_give ( t, call, passed_shape ( ), hidden );

	if ( sret >= 0 && !linux )
		passing_give ( t, call, passed_shape ( ), sret );

	for ( int32_t i = 0; i < arrived.count ( ); i++ )
		passing_give ( t, call, passing_shape ( t, t.types.lists [ type.first + i ] ), arrived [ i ] );

	passing_finish ( t, call );

	int32_t called = lower_call ( t, passing_result ( t, type.base, true ), callee, symbol, call.values.data ( ), call.values.count ( ) );

	if ( called >= 0 && sret >= 0 && passing_placed ( t, type.base, true ) )
		lower_function ( t )->values [ called ].flags |= IR_PLACED;

	if ( !passing_in_memory ( t, type.base, true ) && passing_result_flags ( t, type.base ) != 0 )
		return passing_keep ( t, type.base, called );

	return passing_result ( t, type.base, true ) == ir_type::NONE ? -1 : called;

}

int32_t code::calls_vtable ( translation& t, int32_t record_index ) {

	if ( t.records [ record_index ].vtable >= 0 )
		return t.records [ record_index ].vtable;

	stock::writer name;
	stock::writer shown;

	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.add ( "::(vtable)" );
	mangle_table ( t, record_index, t.records [ record_index ].vfptr, "??_7", '6', name );

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	stock::list < int32_t > slots = t.records [ record_index ].slots;
	bool internal = linkage_internal_record ( t, record_index );

	t.records [ record_index ].vtable = symbol;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].shared = !internal;
	t.module.symbols [ symbol ].local = internal;
	t.module.symbols [ symbol ].align = 8;
	t.module.symbols [ symbol ].head = 8;
	t.module.symbols [ symbol ].size = slots.count ( ) * 8 + 8;
	t.module.symbols [ symbol ].bytes.fill ( slots.count ( ) * 8 + 8, 0 );

	ir_relocation located;

	located.symbol = rtti_locator ( t, record_index, -1 );
	t.module.symbols [ symbol ].relocations.push ( located );

	t.tabling++;

	for ( int32_t s = 0; s < slots.count ( ); s++ ) {

		if ( t.functions [ slots [ s ] ].flags & FUNCTION_PURE )
			continue;

		ir_relocation moved;

		moved.offset = s * 8 + 8;
		moved.symbol = dynamic_entry_symbol ( t, ( t.functions [ slots [ s ] ].flags & FUNCTION_DESTRUCTOR ) ? dynamic_deleting ( t, record_index ) : slots [ s ], 0, hidden_reach ( ) );
		t.module.symbols [ symbol ].relocations.push ( moved );

	}

	t.tabling--;

	return symbol;

}

void code::calls_store_vfptr ( translation& t, int32_t address, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || address < 0 || !lower_live ( t ) )
		return;

	int32_t record_index = one.entity;

	if ( t.module.system == os::system_kind::LINUX ) {

		shared_store ( t, address, record_index );

		return;

	}

	if ( t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR ) {

		int32_t place = lower_offset ( t, address, t.records [ record_index ].vfptr );

		lower_store ( t, place, lower_symbol ( t, calls_vtable ( t, record_index ) ) );

	}

	for ( int32_t k = 0; k < t.records [ record_index ].table_offsets.count ( ); k++ ) {

		int32_t place = calls_table_address ( t, address, record_index, k );

		lower_store ( t, place, lower_symbol ( t, dynamic_secondary_vtable ( t, record_index, k ) ) );

	}

	hidden_offsets_store ( t, address, record_index );

}

int32_t code::calls_table_address ( translation& t, int32_t address, int32_t record_index, int32_t k ) {

	if ( k < 0 )
		return lower_offset ( t, address, t.records [ record_index ].vfptr );

	int32_t vbase = t.records [ record_index ].table_vbases [ k ];
	int64_t offset = t.records [ record_index ].table_offsets [ k ];

	if ( vbase < 0 )
		return lower_offset ( t, address, offset );

	return lower_offset ( t, bases_vbase_address ( t, address, record_index, vbase ), offset - bases_vbase_offset ( t, record_index, vbase ) );

}

int64_t code::calls_this_offset ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.this_table < 0 || one.record < 0 )
		return 0;

	return t.records [ one.record ].table_offsets [ one.this_table ];

}

bool code::calls_has_vbases ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return t.module.system == os::system_kind::WINDOWS && ( one.flags & FUNCTION_CONSTRUCTOR ) && one.record >= 0 && !t.records [ one.record ].vbases.empty ( );

}

code::operand code::calls_function ( translation& t, int32_t function_index, int32_t object, int32_t object_type, stock::list < operand >& arguments, int32_t place ) {

	bool direct = t.direct;
	bool part = t.part_next;
	int32_t flag = t.flag_next;

	t.direct = false;
	t.part_next = false;
	t.flag_next = -1;

	if ( t.functions [ function_index ].flags & FUNCTION_DELETED ) {

		const stock::text& reason = t.functions [ function_index ].reason;
		stock::writer message;

		message.add ( "this function is deleted" );

		if ( !reason.empty ( ) )
			message.add ( ": " ).add ( reason );

		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( !permission_function ( t, function_index, object_type, part, place ) )
		return expressions_bad ( );

	if ( !calls_settle ( t, function_index, place ) )
		return expressions_bad ( );

	if ( t.asks_throws && !t.throws )
		t.throws = throws_function ( t, function_index );

	bool member = calls_is_member ( t, function_index );

	if ( member && object < 0 && lower_live ( t ) ) {

		stock::writer message;

		message.add ( names_letters ( t.names, t.functions [ function_index ].name ) ).add ( " is a member function and needs an object" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	int32_t type = t.functions [ function_index ].type;
	int32_t wanted = types_at ( t.types, type ).count;

	if ( t.exceptions && !throws_function ( t, function_index ) )
		type = types_function_as ( t.types, type, types_at ( t.types, type ).qualifiers | TYPES_NOEXCEPT );

	for ( int32_t i = arguments.count ( ); i < wanted; i++ ) {

		operand value = calls_default ( t, function_index, i, place );

		if ( expressions_is_bad ( value ) )
			return value;

		arguments.push ( value );

	}

	int32_t owner = t.functions [ function_index ].record;
	operand folded;

	if ( ( t.functions [ function_index ].flags & FUNCTION_CONSTEXPR ) && !member && constants_call ( t, function_index, arguments, place, folded ) )
		return folded;

	if ( immediate_refused ( t, function_index, arguments, place ) )
		return expressions_bad ( );

	if ( immediate_applies ( t, function_index, arguments ) )
		return immediate_call ( t, function_index, object, object_type, arguments, place );

	const type_entry holder = types_at ( t.types, object_type );

	if ( member && owner >= 0 && holder.kind == type_kind::RECORD && holder.entity >= 0 && holder.entity != owner && scopes_is_base ( t, holder.entity, owner ) && lower_live ( t ) )
		object = bases_address ( t, object, holder.entity, owner );
	if ( member && owner >= 0 && ( t.functions [ function_index ].flags & FUNCTION_DEFAULTED ) && t.functions [ function_index ].name == names_intern ( t.names, "operator=" ) ) {

		operand target;
		operand source;

		target.kind = operand_kind::ADDRESS;
		target.lvalue = true;
		target.type = t.records [ owner ].type;
		target.value = object;
		target.place = place;

		if ( !calls_bind ( t, function_index, arguments [ 0 ], source, place ) )
			return expressions_bad ( );

		source.lvalue = types_kind ( t.types, t.types.lists [ types_at ( t.types, t.functions [ function_index ].type ).first ] ) != type_kind::RVALUE;
		initialize_assign_members ( t, target, source, owner, place );

		return target;

	}

	if ( thrown_asked ( t, function_index ) ) {

		operand info;

		info.kind = operand_kind::VALUE;
		info.type = types_at ( t.types, type ).base;
		info.value = t.discard ? -1 : lower_symbol ( t, thrown_info ( t, arguments [ 0 ].type, place ) );

		return info;

	}

	int32_t slot = owner >= 0 ? t.records [ owner ].slots.find ( function_index ) : -1;
	int32_t hidden = -1;
	int32_t called = function_index;

	if ( structors_takes_tables ( t, function_index ) ) {

		if ( flag < 0 && ( t.functions [ function_index ].flags & FUNCTION_CONSTRUCTOR ) )
			called = structors_build ( t, function_index, part ? structor_form::PART : structor_form::WHOLE );
		else if ( !part && flag < 0 )
			called = structors_destroy ( t, owner, structor_form::WHOLE );

		if ( lower_live ( t ) )
			hidden = flag >= 0 ? flag : part ? shared_value ( t, owner, object ) : -1;

	} else if ( calls_has_vbases ( t, function_index ) && lower_live ( t ) ) {

		hidden = flag >= 0 ? flag : lower_constant ( t, ir_type::I32, part ? 0 : 1 );

	}

	if ( const lanes_function* packed = lanes_named ( t, function_index ) )
		return lanes_call ( t, *packed, type, arguments, place );

	if ( const wide_function* wide = wide_of ( t, function_index ) )
		return wide_call ( t, *wide, type, arguments, place );

	int32_t symbol = t.discard ? -1 : calls_symbol ( t, called, place );

	if ( member && !direct && slot >= 0 && ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) ) {

		int32_t table = lower_load ( t, ir_type::I64, lower_offset ( t, object, t.records [ owner ].vfptr ) );
		int32_t target = lower_load ( t, ir_type::I64, lower_offset ( t, table, static_cast < int64_t > ( slot ) * 8 ) );

		if ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) {

			bool linux = t.module.system == os::system_kind::LINUX;
			int32_t values [ 2 ] = { object, linux ? -1 : lower_constant ( t, ir_type::I32, 0 ) };
			operand made;

			lower_call ( t, linux ? ir_type::NONE : ir_type::I64, target, -1, values, linux ? 1 : 2 );
			made.type = types_builtin ( type_kind::VOID );
			made.place = place;

			return made;

		}

		return calls_emit ( t, type, member, object, target, -1, arguments, -1, place );

	}

	if ( member && !direct && slot < 0 && owner >= 0 && ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) && lower_live ( t ) ) {

		for ( int32_t k = 0; k < t.records [ owner ].table_offsets.count ( ); k++ ) {

			int32_t first = t.records [ owner ].table_firsts [ k ];
			int32_t end = scopes_table_end ( t.records [ owner ], k );

			for ( int32_t e = first; e < end; e++ ) {

				if ( t.records [ owner ].table_slots [ e ] != function_index )
					continue;

				int32_t moved = calls_table_address ( t, object, owner, k );
				int32_t table = lower_load ( t, ir_type::I64, moved );
				int32_t target = lower_load ( t, ir_type::I64, lower_offset ( t, table, static_cast < int64_t > ( e - first ) * 8 ) );

				return calls_emit ( t, type, member, moved, target, -1, arguments, -1, place );

			}

		}

	}

	if ( member && owner >= 0 && t.functions [ function_index ].this_table >= 0 && lower_live ( t ) )
		object = lower_offset ( t, object, calls_this_offset ( t, function_index ) );

	int32_t target = ( t.functions [ function_index ].flags & FUNCTION_IMPORT ) && lower_live ( t ) ? calls_imported ( t, symbol ) : -1;

	return calls_emit ( t, type, member, object, target, symbol, arguments, hidden, place );

}

code::operand code::calls_through ( translation& t, int32_t function_type, int32_t object, int32_t callee, stock::list < operand >& arguments, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );

	if ( arguments.count ( ) < type.count || ( arguments.count ( ) > type.count && !type.variadic ) ) {

		stock::writer message;

		message.add ( "this function pointer takes " ).number ( type.count ).add ( " arguments but " ).number ( arguments.count ( ) ).add ( " were given" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	t.throws = t.throws || ( t.asks_throws && !( type.qualifiers & TYPES_NOEXCEPT ) );

	return calls_emit ( t, function_type, object >= 0, object, callee, -1, arguments, -1, place );

}

code::operand code::calls_self ( int32_t object, int32_t object_type, bool lvalue, int32_t place ) {

	operand made;

	made.kind = operand_kind::ADDRESS;
	made.type = object_type;
	made.value = object;
	made.lvalue = lvalue;
	made.place = place;

	return made;

}

code::operand code::calls_invoke ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place ) {

	for ( const operand& one : arguments )
		if ( expressions_is_bad ( one ) )
			return expressions_bad ( );

	if ( callee.kind == operand_kind::OVERLOADS ) {

		int32_t chosen = t.c_year > 0 ? c_called ( t, callee, arguments.count ( ), place ) : calls_resolve ( t, callee, arguments, place );

		if ( chosen < 0 )
			return expressions_bad ( );

		int32_t object = callee.object;
		int32_t object_type = callee.object_type;

		int32_t this_value = -1;
		int32_t this_type = 0;

		bool listed = ( t.functions [ chosen ].flags & FUNCTION_SELF ) != 0;

		if ( ( listed || calls_is_member ( t, chosen ) ) && object_type == 0 && t.emit >= 0 && t.emissions [ t.emit ].closure_record != t.functions [ chosen ].record && expressions_current_this ( t, place, this_value, this_type ) ) {

			int32_t record_type = types_at ( t.types, this_type ).base;
			int32_t here = types_at ( t.types, types_unqualified ( t.types, record_type ) ).entity;

			if ( here == t.functions [ chosen ].record || ( here >= 0 && t.functions [ chosen ].record >= 0 && scopes_is_base ( t, here, t.functions [ chosen ].record ) ) ) {

				object = this_value;
				object_type = record_type;

			}

		}

		if ( listed && object_type != 0 )
			arguments.insert ( 0, calls_self ( object, object_type, callee.object_type == 0 || callee.lvalue, place ) );

		t.direct = callee.condition;

		return calls_function ( t, chosen, object, object_type, arguments, place );

	}

	if ( callee.kind == operand_kind::ADDRESS && types_is_record ( t.types, callee.type ) )
		return calls_object ( t, callee, "operator()", arguments, place );

	if ( callee.kind == operand_kind::BOUND )
		return member_pointers_call ( t, callee, arguments, place );

	operand value = convert_value ( t, callee );

	if ( types_is_pointer ( t.types, value.type ) && types_kind ( t.types, types_at ( t.types, value.type ).base ) == type_kind::FUNCTION )
		return calls_through ( t, types_at ( t.types, value.type ).base, -1, convert_materialize ( t, value ), arguments, place );

	if ( !expressions_is_bad ( callee ) )
		read_problem ( t, place, "this is not a function" );

	return expressions_bad ( );

}

code::operand code::calls_object ( translation& t, const operand& object, const char* name, stock::list < operand >& arguments, int32_t place ) {

	int32_t record_index = types_at ( t.types, types_unqualified ( t.types, object.type ) ).entity;
	int32_t found = scopes_find_here ( t, t.records [ record_index ].members, names_intern ( t.names, name ) );

	int32_t surrogate = found < 0 && stock::equal ( name, "operator()" ) ? conversions_called ( t, record_index, arguments.count ( ) ) : -1;

	if ( surrogate >= 0 )
		return calls_invoke ( t, conversions_call ( t, object, surrogate, place ), arguments, place );

	if ( found < 0 ) {

		stock::writer message;

		scopes_write_type ( t, types_unqualified ( t.types, object.type ), message );
		message.add ( " has no " ).add ( name );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	operand member;

	member.kind = operand_kind::OVERLOADS;
	member.symbol = found;
	member.object = object.value;
	member.object_type = object.type;
	member.lvalue = object.lvalue;
	member.type = types_builtin ( type_kind::VOID );

	return calls_invoke ( t, member, arguments, place );

}

void code::calls_mangle ( translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	if ( ( ( one.flags & FUNCTION_EXTERN_C ) && one.record < 0 ) || ( one.record < 0 && one.scope == ENTITIES_GLOBAL_SCOPE && stock::equal ( names_letters ( t.names, one.name ), "main" ) ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		return;

	}

	int32_t owner = one.record >= 0 ? t.records [ one.record ].members : one.scope;

	if ( owner > 0 ) {

		stock::writer qualified;

		scopes_write_name ( t, owner, qualified );

		if ( !qualified.empty ( ) )
			out.add ( qualified.get ( ), qualified.size ( ) ).add ( "::" );

	}

	out.add ( names_letters ( t.names, one.name ) );

	if ( one.template_index >= 0 ) {

		out.letter ( '<' );
		scopes_write_arguments ( t, t.types.arguments.data ( ) + one.arguments_first, one.arguments_count, out );
		out.letter ( '>' );

	}

	const type_entry type = types_at ( t.types, one.type );

	out.letter ( '(' );

	for ( int32_t i = 0; i < type.count; i++ ) {

		if ( i > 0 )
			out.letter ( ',' );

		scopes_write_type ( t, t.types.lists [ type.first + i ], out );

	}

	out.letter ( ')' );

	if ( one.flags & FUNCTION_CONST )
		out.add ( " const" );

	if ( one.flags & FUNCTION_VOLATILE )
		out.add ( " volatile" );

	if ( one.flags & ( FUNCTION_ON_LVALUE | FUNCTION_ON_TEMPORARY ) )
		out.add ( ( one.flags & FUNCTION_ON_LVALUE ) ? " &" : " &&" );

}

bool code::calls_twice_named ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return t.module.system == os::system_kind::LINUX && one.made == function_made::WRITTEN && ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) && ( one.flags & FUNCTION_INTERNAL ) == 0 && t.records [ one.record ].vbases.empty ( );

}

void code::calls_link_name ( translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	if ( !one.label.empty ( ) ) {

		out.add ( one.label );

		return;

	}

	if ( mangle_plain ( t, function_index ) ) {

		out.add ( names_letters ( t.names, one.name ) );

		if ( types_at ( t.types, one.type ).qualifiers & TYPES_VECTOR_CALL )
			out.add ( "@@" ).number ( calls_argument_bytes ( t, one.type ) );

		return;

	}

	if ( ( one.flags & FUNCTION_INTERNAL ) || one.made == function_made::STATIC_DESTROY || one.made == function_made::GLOBAL_START ) {

		calls_mangle ( t, function_index, out );

		return;

	}

	if ( t.module.system == os::system_kind::LINUX && one.made != function_made::THUNK ) {

		linked_function ( t, function_index, structors_form ( t, function_index ), out.add ( "_Z" ) );

		if ( ( one.flags & FUNCTION_CONSTRUCTOR ) && structors_takes_tables ( t, function_index ) && one.made == function_made::WRITTEN )
			out.add ( CALLS_SHARED_BODY );

		return;

	}

	if ( one.made == function_made::THUNK ) {

		mangle_thunk ( t, one.target, one.type, one.adjust, one.hidden, out );

		return;

	}

	mangle_function ( t, function_index, out );
	attached_ending ( t, attached_function ( t, function_index ), out );

}

bool code::calls_settle ( translation& t, int32_t function_index, int32_t place ) {

	if ( comparisons_mark ( t, function_index ) != 0 && !comparisons_settle ( t, function_index ) ) {

		comparisons_refuse ( t, function_index, place );

		return false;

	}

	const function one = t.functions [ function_index ];

	if ( !closures_has_auto ( t, types_at ( t.types, one.type ).base ) )
		return true;

	if ( !one.emitted && one.body_first >= 0 )
		statements_function ( t, function_index );

	if ( !closures_has_auto ( t, types_at ( t.types, t.functions [ function_index ].type ).base ) )
		return true;

	stock::writer message;

	message.add ( names_letters ( t.names, one.name ) ).add ( " is used before its result type is known" );
	read_problem ( t, place, message );

	return false;

}

int32_t code::calls_imported ( translation& t, int32_t symbol ) {

	if ( t.module.symbols [ symbol ].weak )
		return lower_load ( t, ir_type::I64, lower_symbol ( t, extras_slot ( t, symbol ) ) );

	stock::writer name;

	name.add ( "__imp_" ).add ( t.module.symbols [ symbol ].name );

	int32_t entry = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( entry < 0 )
		entry = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::DATA );

	return lower_load ( t, ir_type::I64, lower_symbol ( t, entry ) );

}

int32_t code::calls_symbol ( translation& t, int32_t function_index, int32_t place ) {

	if ( t.functions [ function_index ].symbol >= 0 ) {

		if ( !t.soft )
			t.module.symbols [ t.functions [ function_index ].symbol ].firm = true;

		calls_need ( t, function_index, place >= 0 ? place : t.at );

		return t.functions [ function_index ].symbol;

	}

	stock::writer name;
	stock::writer shown;

	calls_mangle ( t, function_index, shown );
	calls_link_name ( t, function_index, name );

	ir_memory memory = dynamic_memory ( t, function_index );
	const function& one = t.functions [ function_index ];
	int32_t symbol = ( one.flags & FUNCTION_INTERNAL ) ? -1 : ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		if ( one.flags & FUNCTION_INTERNAL ) {

			name.add ( "@" ).number ( t.strings );
			shown.add ( "@" ).number ( t.strings++ );

		}

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	while ( t.symbol_functions.count ( ) <= symbol )
		t.symbol_functions.push ( -1 );

	t.symbol_functions [ symbol ] = function_index;

	ir_symbol& made = t.module.symbols [ symbol ];

	made.memory = memory;
	made.local = ( one.flags & FUNCTION_INTERNAL ) != 0;
	made.shared = ( one.flags & FUNCTION_INLINE ) != 0 && !made.local;
	made.firm = made.firm || !t.soft;
	made.exported = ( one.flags & FUNCTION_EXPORT ) != 0;
	made.kept = ( one.flags & FUNCTION_USED ) != 0;
	made.file = t.tokens [ one.place ].file;
	made.line = t.tokens [ one.place ].line;
	t.functions [ function_index ].symbol = symbol;

	if ( calls_twice_named ( t, function_index ) ) {

		stock::writer part;

		linked_function ( t, function_index, structor_form::PART, part.add ( "_Z" ) );
		t.module.symbols [ symbol ].second_name = part.take ( );

	}

	calls_need ( t, function_index, place >= 0 ? place : t.at );

	return symbol;

}

bool code::calls_has_body ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( t.module.system == os::system_kind::LINUX && ( structors_wraps ( one.made ) || one.made == function_made::THUNK ) && one.target >= 0 )
		return calls_has_body ( t, one.target );

	if ( t.module.system == os::system_kind::LINUX && one.made == function_made::VIRTUAL_ENTRY )
		return false;

	return one.body_first >= 0 || one.made != function_made::WRITTEN || comparisons_mark ( t, function_index ) != 0 || defaulted_has_body ( t, function_index );

}

void code::calls_ask ( translation& t, int32_t function_index, int32_t place ) {

	function& one = t.functions [ function_index ];

	if ( one.asked_at != 0 )
		return;

	one.asked_by = t.emit >= 0 ? t.emissions [ t.emit ].function : -1;
	one.asked_at = place;

}

void code::calls_need ( translation& t, int32_t function_index, int32_t place ) {

	bool evaluating = t.tabling == 0 && t.emit >= 0 && t.emissions [ t.emit ].trial && t.emissions [ t.emit ].closure_record < 0;

	if ( evaluating )
		calls_ask ( t, function_index, place );
	else
		calls_request ( t, function_index, place );

}

void code::calls_request ( translation& t, int32_t function_index, int32_t place ) {

	function& one = t.functions [ function_index ];

	if ( one.requested )
		return;

	calls_ask ( t, function_index, place );

	if ( !calls_has_body ( t, function_index ) )
		return;

	one.requested = true;
	t.queue.push ( function_index );

}

int32_t code::calls_named ( translation& t, const operand& overloads, int32_t symbol, int32_t function_type ) {

	const symbol_kind kind = t.symbols [ symbol ].kind;
	int32_t entity = t.symbols [ symbol ].entity;

	if ( kind == symbol_kind::FUNCTION )
		return overloads.explicit_count >= 0 || ( calls_is_member ( t, entity ) && !overloads.through ) ? -1 : entity;

	if ( kind != symbol_kind::TEMPLATE || !t.templates [ entity ].is_function )
		return -1;

	stock::list < operand > arguments;

	if ( function_type != 0 )
		calls_parameters ( t, function_type, arguments );

	int32_t made = overloads_from_template ( t, entity, overloads, arguments.data ( ), arguments.count ( ), t.at );

	if ( made < 0 && function_type != 0 )
		made = deduction_by_type ( t, entity, overloads.explicit_count > 0 ? t.types.arguments.data ( ) + overloads.explicit_first : nullptr, overloads.explicit_count, arguments.data ( ), arguments.count ( ), function_type, t.at );

	return made >= 0 && calls_is_member ( t, made ) && !overloads.through ? -1 : made;

}

void code::calls_parameters ( const translation& t, int32_t function_type, stock::list < operand >& out ) {

	const type_entry& shape = types_at ( t.types, function_type );

	for ( int32_t i = 0; i < shape.count; i++ ) {

		int32_t type = t.types.lists [ shape.first + i ];
		operand& made = out.emplace ( );

		made.kind = operand_kind::ADDRESS;
		made.type = types_referred ( t.types, type );
		made.lvalue = types_kind ( t.types, type ) == type_kind::REFERENCE;

	}

}

int32_t code::calls_type ( translation& t, int32_t function_index ) {

	int32_t type = t.functions [ function_index ].type;
	uint8_t qualifiers = scopes_object_qualifiers ( t.functions [ function_index ].flags ) | ( types_at ( t.types, type ).qualifiers & TYPES_VECTOR_CALL );

	if ( !throws_function ( t, function_index ) )
		qualifiers |= TYPES_NOEXCEPT;

	return types_function_as ( t.types, type, qualifiers );

}

bool code::calls_fits ( translation& t, int32_t function_index, int32_t function_type ) {

	int32_t type = calls_type ( t, function_index );

	return type == function_type || types_throwing ( t.types, type ) == function_type;

}

int32_t code::calls_matching ( translation& t, const operand& overloads, int32_t function_type ) {

	for ( int32_t head : reached_heads ( t, overloads ) ) {

		for ( int32_t walk = head; walk >= 0; walk = attached_next ( t, walk ) ) {

			int32_t made = calls_named ( t, overloads, walk, function_type );

			if ( made >= 0 && calls_fits ( t, made, function_type ) )
				return made;

		}

	}

	return -1;

}

code::operand code::calls_only ( translation& t, const operand& overloads ) {

	int32_t only = -1;

	for ( int32_t head : reached_heads ( t, overloads ) ) {

		for ( int32_t walk = head; walk >= 0; walk = attached_next ( t, walk ) ) {

			bool open = t.symbols [ walk ].kind == symbol_kind::TEMPLATE && overloads.explicit_count < 0;
			int32_t made = open ? -1 : calls_named ( t, overloads, walk, 0 );

			if ( open || ( made >= 0 && only >= 0 && made != only ) )
				return overloads;

			only = made >= 0 ? made : only;

		}

	}

	return only < 0 || !calls_settle ( t, only, t.at ) ? overloads : calls_pointer ( t, only );

}

code::operand code::calls_pointer ( translation& t, int32_t function_index ) {

	if ( calls_is_member ( t, function_index ) )
		return member_pointers_function ( t, function_index, t.at );

	int32_t symbol = calls_symbol ( t, function_index );
	bool imported = ( ( t.functions [ function_index ].flags & FUNCTION_IMPORT ) != 0 || extras_may_lack ( t, symbol ) ) && lower_live ( t );
	operand made;

	made.kind = imported ? operand_kind::VALUE : operand_kind::CONSTANT;
	made.type = types_pointer ( t.types, calls_type ( t, function_index ) );
	made.global = imported ? -1 : symbol;
	made.value = imported ? calls_imported ( t, symbol ) : -1;
	made.place = t.at;

	return made;

}