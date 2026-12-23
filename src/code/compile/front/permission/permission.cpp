#include "code/compile/front/permission/permission.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

code::permission_view::permission_view ( translation& of, int32_t record_index ) : t ( of ), current ( of.current ), part_of ( of.part_of ) {

	t.current = t.records [ record_index ].members;
	t.part_of = -1;

}

code::permission_view::~permission_view ( ) {

	t.current = current;
	t.part_of = part_of;

}

void code::permission_befriend ( translation& t, int32_t record_index, int32_t scope, int32_t name, int32_t type, bool is_class ) {

	if ( record_index < 0 )
		return;

	befriended& made = t.records [ record_index ].friends.emplace ( );

	made.scope = scope;
	made.name = name;
	made.type = type;
	made.is_class = is_class;

}

bool code::permission_is ( const translation& t, int32_t derived, int32_t base ) {

	return derived == base || scopes_is_base ( t, derived, base );

}

bool code::permission_befriends_class ( const translation& t, int32_t record_index, int32_t other ) {

	const record& given = t.records [ other ];

	for ( const befriended& one : t.records [ record_index ].friends )
		if ( one.record == other || ( one.is_class && one.name == given.name && one.scope == given.scope ) )
			return true;

	return false;

}

bool code::permission_befriends_function ( const translation& t, int32_t record_index, int32_t function_index ) {

	const function& other = t.functions [ function_index ];

	for ( const befriended& one : t.records [ record_index ].friends )
		if ( !one.is_class && one.name >= 0 && one.name == other.name && one.scope == other.scope && ( one.type == 0 || one.type == other.type ) )
			return true;

	return false;

}

bool code::permission_inside ( const translation& t, int32_t record_index ) {

	for ( int32_t walk = t.current; walk >= 0; walk = t.scopes [ walk ].parent ) {

		const scope& one = t.scopes [ walk ];

		if ( one.kind == scope_kind::RECORD && ( one.entity == record_index || permission_befriends_class ( t, record_index, one.entity ) ) )
			return true;

		if ( one.kind == scope_kind::PARAMETERS && permission_befriends_function ( t, record_index, one.entity ) )
			return true;

	}

	return false;

}

bool code::permission_derived ( const translation& t, int32_t record_index, int32_t object ) {

	for ( int32_t walk = t.current; walk >= 0; walk = t.scopes [ walk ].parent ) {

		if ( t.scopes [ walk ].kind != scope_kind::RECORD )
			continue;

		int32_t own = t.scopes [ walk ].entity;

		if ( scopes_is_base ( t, own, record_index ) && ( object < 0 || permission_is ( t, object, own ) ) )
			return true;

	}

	return false;

}

bool code::permission_allows ( const translation& t, int32_t record_index, uint8_t level, int32_t object ) {

	if ( level == ENTITIES_PUBLIC || level == PERMISSION_NONE )
		return level == ENTITIES_PUBLIC;

	return permission_inside ( t, record_index ) || ( level == ENTITIES_PROTECTED && permission_derived ( t, record_index, object ) );

}

bool code::permission_reaches ( const translation& t, int32_t naming, int32_t holder, uint8_t access, int32_t object, uint8_t& level ) {

	const record& one = t.records [ naming ];

	level = access;

	if ( naming == holder )
		return permission_allows ( t, naming, level, object );

	level = PERMISSION_NONE;

	for ( int32_t i = 0; i < one.bases.count ( ); i++ ) {

		uint8_t inner = PERMISSION_NONE;

		if ( !permission_is ( t, one.bases [ i ], holder ) )
			continue;

		if ( permission_reaches ( t, one.bases [ i ], holder, access, object, inner ) && permission_allows ( t, naming, one.base_access [ i ], -1 ) )
			return true;

		if ( inner < ENTITIES_PRIVATE )
			level = stock::min ( level, stock::max ( inner, one.base_access [ i ] ) );

	}

	return permission_allows ( t, naming, level, object );

}

void code::permission_refuse ( translation& t, const stock::text& name, int32_t naming, int32_t holder, uint8_t access, int32_t place ) {

	stock::writer message;

	message.add ( name );

	if ( access == ENTITIES_PUBLIC ) {

		message.add ( " of " );
		scopes_write_type ( t, t.records [ holder ].type, message );
		message.add ( " cannot be reached through " );
		scopes_write_type ( t, t.records [ naming ].type, message );
		message.add ( " here" );

	} else {

		message.add ( access == ENTITIES_PRIVATE ? " is private in " : " is protected in " );
		scopes_write_type ( t, t.records [ holder ].type, message );

	}

	read_problem ( t, place, message );

}

bool code::permission_symbol ( translation& t, int32_t symbol_index, int32_t naming, int32_t place ) {

	const symbol one = t.symbols [ symbol_index ];
	int32_t holder = one.scope >= 0 && t.scopes [ one.scope ].kind == scope_kind::RECORD ? t.scopes [ one.scope ].entity : -1;
	int32_t object = one.kind == symbol_kind::FIELD ? naming : -1;
	uint8_t level = PERMISSION_NONE;

	if ( holder < 0 )
		return true;

	for ( int32_t walk = t.current; naming < 0 && walk >= 0; walk = t.scopes [ walk ].parent )
		if ( t.scopes [ walk ].kind == scope_kind::RECORD && permission_is ( t, t.scopes [ walk ].entity, holder ) )
			naming = t.scopes [ walk ].entity;

	if ( naming < 0 )
		naming = holder;

	if ( permission_reaches ( t, naming, holder, one.access, object, level ) )
		return true;

	permission_refuse ( t, stock::text ( names_letters ( t.names, one.name ) ), naming, holder, one.access, place );

	return false;

}

void code::permission_type ( translation& t, const resolved& found ) {

	if ( !found.qualified || found.symbol < 0 || found.scope < 0 || t.scopes [ found.scope ].kind != scope_kind::RECORD || t.pattern || t.refused_at == found.place )
		return;

	int32_t naming = t.scopes [ found.scope ].entity;

	if ( t.withholds_in == t.current ) {

		withheld_use& made = t.withheld.emplace ( );

		made.symbol = found.symbol;
		made.naming = naming;
		made.place = found.place;

	} else if ( !permission_symbol ( t, found.symbol, naming, found.place ) && t.quiet == 0 ) {

		t.refused_at = found.place;

	}

}

void code::permission_settle ( translation& t, int32_t scope, int32_t name ) {

	int32_t saved = t.current;
	int32_t written = -1;

	if ( t.withholds_in != saved )
		return;

	t.withholds_in = -1;
	t.current = scope >= 0 ? scope : saved;

	for ( const withheld_use& one : t.withheld ) {

		bool known = false;

		for ( const befriended& other : t.records [ one.naming ].friends )
			known = known || ( name >= 0 && !other.is_class && other.name == name && other.scope == t.current );

		if ( !known && one.place != written && !permission_symbol ( t, one.symbol, one.naming, one.place ) )
			written = one.place;

	}

	t.withheld.clear ( );
	t.current = saved;

}

bool code::permission_function ( translation& t, int32_t function_index, int32_t object_type, bool part, int32_t place ) {

	const function& one = t.functions [ function_index ];
	const type_entry given = types_at ( t.types, object_type );
	bool builds = ( one.flags & FUNCTION_CONSTRUCTOR ) != 0;
	bool ends = ( one.flags & FUNCTION_DESTRUCTOR ) != 0;
	stock::writer name;
	int32_t holder = one.record;
	bool inside = part || t.part_of == holder;
	int32_t naming = holder;
	int32_t object = -1;
	uint8_t access = one.access;
	uint8_t level = PERMISSION_NONE;

	if ( holder < 0 )
		return true;

	if ( builds ) {

		object = inside ? -1 : holder;

	} else if ( given.kind == type_kind::RECORD && given.entity >= 0 && permission_is ( t, given.entity, holder ) ) {

		naming = given.entity;
		object = inside || ( one.flags & FUNCTION_STATIC ) ? -1 : naming;

		for ( int32_t walk = naming == holder ? -1 : scopes_find_here ( t, t.records [ naming ].members, one.name ); walk >= 0; walk = t.symbols [ walk ].next ) {

			const symbol& shown = t.symbols [ walk ];
			int32_t shown_in = t.scopes [ shown.scope ].entity;

			if ( shown_in == holder || shown.entity != ( shown.kind == symbol_kind::TEMPLATE ? one.template_index : function_index ) )
				continue;

			holder = shown_in;
			access = shown.access;

			break;

		}

	}

	if ( permission_reaches ( t, naming, holder, access, object, level ) )
		return true;

	name.add ( ends ? "~" : "" ).add ( names_letters ( t.names, builds || ends ? t.records [ holder ].name : one.name ) );
	permission_refuse ( t, stock::text ( name.get ( ), name.size ( ) ), naming, holder, access, place );

	return false;

}