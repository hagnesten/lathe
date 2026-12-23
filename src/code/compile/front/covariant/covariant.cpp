#include "code/compile/front/covariant/covariant.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/system_layout/overriding/overriding.h"
#include "code/compile/front/types/types.h"

bool code::covariant_place ( translation& t, int32_t function_index, stock::list < int32_t >& slots ) {

	stock::list < int32_t > taken;
	bool moves = false;
	bool placed = false;

	for ( int32_t s = 0; s < slots.count ( ); s++ ) {

		returned_move moved;

		if ( !overriding_same ( t, slots [ s ], function_index ) )
			continue;

		overriding_returns ( t, function_index, slots [ s ], moved );
		moves = moves || moved.vbase >= 0 || moved.offset != 0 || t.functions [ slots [ s ] ].made == function_made::MOVED_RESULT;
		taken.push ( s );

	}

	for ( int32_t s : taken ) {

		bool same = t.functions [ slots [ s ] ].made != function_made::MOVED_RESULT && t.functions [ slots [ s ] ].type == t.functions [ function_index ].type;

		placed = placed || !moves || same;
		slots [ s ] = moves && !same ? covariant_entry ( t, function_index, slots [ s ] ) : function_index;

	}

	if ( moves && !placed )
		slots.push ( function_index );

	return !taken.empty ( );

}

int32_t code::covariant_entry ( translation& t, int32_t function_index, int32_t overridden ) {

	function made;

	made.name = t.functions [ function_index ].name;
	made.scope = t.functions [ function_index ].scope;
	made.context = t.functions [ function_index ].context;
	made.record = t.functions [ function_index ].record;
	made.type = t.functions [ overridden ].type;
	made.flags = t.functions [ function_index ].flags;
	made.place = t.functions [ function_index ].place;
	made.access = t.functions [ function_index ].access;
	made.made = function_made::MOVED_RESULT;
	made.target = function_index;
	t.functions.push ( made );

	return t.functions.count ( ) - 1;

}

int32_t code::covariant_called ( const translation& t, int32_t entry ) {

	return t.functions [ entry ].made == function_made::MOVED_RESULT ? t.functions [ entry ].target : entry;

}

int32_t code::covariant_result ( translation& t, int32_t result, int32_t function_index, int32_t entry ) {

	returned_move moved;
	int32_t returned = types_at ( t.types, t.functions [ entry ].type ).base;

	overriding_returns ( t, function_index, entry, moved );

	if ( moved.vbase < 0 && moved.offset == 0 )
		return result;

	int32_t to = types_at ( t.types, types_unqualified ( t.types, types_at ( t.types, returned ).base ) ).entity;

	if ( !types_is_pointer ( t.types, returned ) )
		return bases_address ( t, result, moved.from, to );

	int32_t start = lower_here ( t );
	int32_t change = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t zero = lower_constant ( t, ir_type::I64, 0 );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, result, zero ), change, done );
	lower_enter ( t, change );

	int32_t address = bases_address ( t, result, moved.from, to );
	int32_t end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, done );

	int32_t joined = lower_phi ( t, ir_type::I64 );

	lower_phi_add ( t, joined, start, zero );
	lower_phi_add ( t, joined, end, address );

	return joined;

}