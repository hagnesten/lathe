#include "code/compile/front/exceptions/thrown/thrown.h"
#include "code/compile/front/exceptions/tries/tries.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::thrown_asked ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return one.template_index >= 0 && one.body_first < 0 && stock::equal ( names_letters ( t.names, one.name ), "__GetExceptionInfo" );

}

int32_t code::thrown_info ( translation& t, int32_t type, int32_t place ) {

	stock::list < thrown_kind > kinds;
	stock::writer inner;
	stock::writer name;
	stock::writer list_name;
	stock::writer shown;
	int32_t flags = 0;
	bool fresh = false;
	bool list_fresh = false;
	int32_t caught = tries_caught_type ( t, type, flags );
	bool internal = linkage_internal_type ( t, type );

	thrown_kinds ( t, caught, kinds );
	mangle_descriptor_name ( t, type, inner );
	name.add ( "_TI" ).add ( flags & IR_CATCH_CONST ? "C" : "" ).add ( flags & IR_CATCH_VOLATILE ? "V" : "" ).number ( kinds.count ( ) ).add ( inner.get ( ), inner.size ( ) );
	list_name.add ( "_CTA" ).number ( kinds.count ( ) ).add ( inner.get ( ), inner.size ( ) );
	shown.add ( "(what is thrown for " );
	scopes_write_type ( t, type, shown );
	shown.letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::READ_ONLY, THROWN_INFO_SIZE, internal, fresh );

	if ( !fresh )
		return symbol;

	int32_t list = rtti_data ( t, list_name, shown, ir_symbol_kind::READ_ONLY, 4 + 4 * kinds.count ( ), internal, list_fresh );

	rtti_put32 ( t, symbol, 0, flags );
	rtti_image ( t, symbol, THROWN_INFO_KINDS, list );

	if ( cleanup_needed ( t, caught ) )
		rtti_image ( t, symbol, THROWN_INFO_DESTROY, thrown_function ( t, caught, function_made::THROWN_DESTROY, place ) );

	rtti_put32 ( t, list, 0, kinds.count ( ) );

	for ( int32_t i = 0; i < kinds.count ( ) && list_fresh; i++ )
		rtti_image ( t, list, 4 + 4 * i, thrown_describe ( t, kinds [ i ], place ) );

	return symbol;

}

void code::thrown_kinds ( translation& t, int32_t type, stock::list < thrown_kind >& out ) {

	int32_t anything = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
	bool pointer = types_is_pointer ( t.types, type );
	int32_t pointee = pointer ? types_at ( t.types, type ).base : type;

	if ( types_is_record ( t.types, pointee ) && types_at ( t.types, pointee ).entity >= 0 && t.records [ types_at ( t.types, pointee ).entity ].complete )
		thrown_classes ( t, pointee, pointer, out );
	else
		out.push ( { type } );

	if ( ( pointer && type != anything && types_kind ( t.types, pointee ) != type_kind::FUNCTION ) || types_kind ( t.types, type ) == type_kind::NULLPTR )
		out.push ( { anything } );

}

void code::thrown_classes ( translation& t, int32_t type, bool pointer, stock::list < thrown_kind >& out ) {

	int32_t whole = types_at ( t.types, type ).entity;
	stock::list < rtti_class > classes;
	stock::list < int32_t > shared;

	rtti_serialize ( t, whole, -1, false, ENTITIES_PUBLIC, 0, classes );

	for ( int32_t i = 0; i < classes.count ( ); i++ ) {

		const rtti_class one = classes [ i ];
		int32_t same = 0;

		for ( const rtti_class& other : classes )
			same += other.record == one.record && !( ( other.flags & RTTI_VIRTUAL ) && ( one.flags & RTTI_VIRTUAL ) ) ? 1 : 0;

		if ( ( one.flags & RTTI_PRIVATE_PATH ) || same > ( ( one.flags & RTTI_VIRTUAL ) ? 0 : 1 ) || shared.has ( one.record ) )
			continue;

		thrown_kind made;
		int32_t root = one.virtual_root;

		shared.push ( one.record );
		made.type = t.records [ one.record ].type;
		made.member = one.displacement;

		if ( root >= 0 ) {

			made.table = t.records [ whole ].vbptr;
			made.entry = static_cast < int64_t > ( t.records [ whole ].vbtable_order.find ( root ) + 1 ) * 4;

		}

		if ( pointer )
			made.type = types_pointer ( t.types, made.type );

		out.push ( made );

	}

}

int32_t code::thrown_describe ( translation& t, const thrown_kind& one, int32_t place ) {

	bool whole = types_is_record ( t.types, one.type );
	bool copied = whole && initialize_copy_nontrivial ( t, one.type );
	bool copyable = !copied || thrown_copyable ( t, one.type, place );
	int64_t properties = whole ? 0 : THROWN_SIMPLE;
	int64_t size = scopes_size ( t, one.type );
	stock::writer inner;
	stock::writer name;
	stock::writer shown;
	bool fresh = false;

	if ( whole && !t.records [ types_at ( t.types, one.type ).entity ].vbases.empty ( ) )
		properties |= THROWN_VIRTUAL_BASE;

	if ( !copyable )
		properties |= THROWN_REFERENCE_ONLY;

	mangle_descriptor_name ( t, one.type, inner );
	name.add ( "_CT??_R0" ).add ( inner.get ( ), inner.size ( ) ).add ( "@8" ).add ( copied ? "copied" : "" ).number ( size );

	const int64_t moves [ 3 ] = { one.member, one.table, one.entry };

	for ( int64_t move : moves )
		if ( one.member != 0 || one.table >= 0 )
			name.letter ( '_' ).number ( move );

	shown.add ( "(how to catch " );
	scopes_write_type ( t, one.type, shown );
	shown.letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::READ_ONLY, THROWN_KIND_SIZE, linkage_internal_type ( t, one.type ), fresh );

	if ( !fresh )
		return symbol;

	rtti_put32 ( t, symbol, 0, properties );
	rtti_image ( t, symbol, THROWN_KIND_TYPE, rtti_descriptor ( t, one.type ) );

	for ( int32_t i = 0; i < 3; i++ )
		rtti_put32 ( t, symbol, THROWN_KIND_MOVE + 4 * i, moves [ i ] );

	rtti_put32 ( t, symbol, THROWN_KIND_BYTES, size );

	if ( copied && copyable )
		rtti_image ( t, symbol, THROWN_KIND_COPY, thrown_function ( t, one.type, function_made::THROWN_COPY, place ) );

	return symbol;

}

bool code::thrown_copyable ( translation& t, int32_t type, int32_t place ) {

	operand given = possible_value ( t, types_qualified ( t.types, type, TYPES_CONST ) );

	given.lvalue = true;

	return possible_copy ( t, type, given, false, place ).holds;

}

int32_t code::thrown_function ( translation& t, int32_t type, function_made made, int32_t place ) {

	int32_t pointer = types_pointer ( t.types, type );
	int32_t takes [ 2 ] = { pointer, pointer };
	int32_t index = t.functions.count ( );
	int32_t shape = types_function ( t.types, types_builtin ( type_kind::VOID ), takes, made == function_made::THROWN_COPY ? 2 : 1, false );
	int32_t name = names_intern ( t.names, made == function_made::THROWN_COPY ? "(copy thrown)" : "(destroy thrown)" );
	function& one = t.functions.emplace ( );

	one.name = name;
	one.scope = ENTITIES_GLOBAL_SCOPE;
	one.context = ENTITIES_GLOBAL_SCOPE;
	one.type = shape;
	one.flags = FUNCTION_INTERNAL;
	one.place = place;
	one.made = made;
	one.target = type;

	return calls_symbol ( t, index, place );

}

void code::thrown_emit ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;

	int32_t index = statements_begin ( t, function_index, -1 );
	int32_t object = t.emissions [ index ].arrived [ 0 ];

	if ( one.made == function_made::THROWN_COPY ) {

		operand from;

		from.kind = operand_kind::ADDRESS;
		from.lvalue = true;
		from.type = types_qualified ( t.types, one.target, TYPES_CONST );
		from.value = t.emissions [ index ].arrived [ 1 ];
		from.place = one.place;
		initialize_copy ( t, object, from, one.target, one.place );

	} else {

		cleanup_destroy ( t, object, one.target, one.place );

	}

	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}