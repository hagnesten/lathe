#include "code/compile/front/implied/implied.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::implied_function ( translation& t, int32_t record_index, int32_t name, bool moves, int32_t next ) {

	int32_t own = t.records [ record_index ].type;
	int32_t given = moves ? types_rvalue ( t.types, own ) : types_reference ( t.types, types_qualified ( t.types, own, TYPES_CONST ) );
	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = name;
	made.scope = t.records [ record_index ].members;
	made.context = made.scope;
	made.record = record_index;
	made.type = types_function ( t.types, types_reference ( t.types, own ), &given, 1, false );
	made.flags = FUNCTION_INLINE | FUNCTION_DEFAULTED | FUNCTION_IMPLICIT | FUNCTION_OPERATOR;
	made.place = t.records [ record_index ].place;

	int32_t declared = t.symbols.count ( );
	symbol& shown = t.symbols.emplace ( );

	shown.kind = symbol_kind::FUNCTION;
	shown.name = name;
	shown.scope = made.scope;
	shown.entity = index;
	shown.type = made.type;
	shown.next = next;

	return declared;

}

int32_t code::implied_assign ( translation& t, int32_t scope, int32_t name, int32_t found ) {

	if ( scope < 0 || name < 0 || t.scopes [ scope ].kind != scope_kind::RECORD || t.c_year > 0 || !stock::equal ( names_letters ( t.names, name ), "operator=" ) )
		return found;

	int32_t record_index = t.scopes [ scope ].entity;
	int32_t type = t.records [ record_index ].type;

	if ( t.records [ record_index ].implied >= 0 )
		return t.records [ record_index ].implied;

	if ( !t.records [ record_index ].complete || types_is_dependent ( t.types, type ) )
		return found;

	int32_t head = scopes_head ( t, scope, name );
	own_kinds assigned = possible_declared ( t, record_index, head );
	own_kinds constructed = possible_declared ( t, record_index, initialize_constructors ( t, type ) );
	operand given = possible_value ( t, types_qualified ( t.types, type, TYPES_CONST ) );

	given.lvalue = true;

	if ( assigned.copies || assigned.moves || !possible_copy ( t, type, given, true, t.at ).holds )
		return found;

	int32_t made = implied_function ( t, record_index, name, false, head );

	if ( !constructed.copies && cleanup_destructor ( t, record_index ) < 0 )
		made = implied_function ( t, record_index, name, true, made );

	t.records [ record_index ].implied = made;

	return made;

}