#include "code/compile/front/hidden_offsets/hidden_offsets.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/pragmas/pragmas.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/overriding/overriding.h"

void code::hidden_offsets_find ( translation& t, int32_t record_index ) {

	const record& holder = t.records [ record_index ];
	stock::list < uint8_t > hidden;

	for ( int32_t vbase : holder.vbases ) {

		bool wanted = holder.hiding == PRAGMAS_HIDE_ALWAYS && t.records [ vbase ].vfptr != ENTITIES_NO_VFPTR;

		for ( int32_t b = 0; b < holder.bases.count ( ) && !wanted && holder.hiding != PRAGMAS_HIDE_ALWAYS; b++ ) {

			const record& base = t.records [ holder.bases [ b ] ];
			int32_t at = base.vbases.find ( vbase );

			wanted = at >= 0 && base.vbase_hidden [ at ];

		}

		if ( !wanted && holder.hiding == PRAGMAS_HIDE_OVERRIDDEN && ( holder.user_constructor || holder.user_destructor ) )
			wanted = hidden_offsets_overrides ( t, record_index, vbase );

		hidden.push ( wanted ? 1 : 0 );

	}

	t.records [ record_index ].vbase_hidden = hidden;

}

bool code::hidden_offsets_overrides ( const translation& t, int32_t record_index, int32_t vbase ) {

	if ( t.records [ vbase ].slots.empty ( ) && t.records [ vbase ].table_slots.empty ( ) )
		return false;

	for ( int32_t f : scopes_own_methods ( t, record_index ) ) {

		uint32_t flags = t.functions [ f ].flags;

		if ( ( flags & FUNCTION_VIRTUAL ) && ( flags & ( FUNCTION_DESTRUCTOR | FUNCTION_PURE ) ) == 0 && hidden_offsets_introduced ( t, vbase, f ) )
			return true;

	}

	return false;

}

bool code::hidden_offsets_introduced ( const translation& t, int32_t holder, int32_t function_index ) {

	const record& one = t.records [ holder ];

	for ( int32_t slot : one.slots )
		if ( t.functions [ slot ].record == holder && overriding_same ( t, slot, function_index ) && scopes_overridden ( t, holder, slot ) < 0 )
			return true;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( !one.base_virtual [ b ] && hidden_offsets_introduced ( t, one.bases [ b ], function_index ) )
			return true;

	return false;

}

void code::hidden_offsets_store ( translation& t, int32_t address, int32_t record_index ) {

	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < uint8_t > hidden = t.records [ record_index ].vbase_hidden;

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		if ( !hidden [ i ] )
			continue;

		int64_t expected = bases_vbase_offset ( t, record_index, vbases [ i ] ) - t.records [ record_index ].vbptr;
		int32_t wrong = lower_constant ( t, ir_type::I32, -expected );
		int32_t moved = lower_add ( t, ir_op::ADD, ir_type::I32, bases_vbase_distance ( t, address, record_index, vbases [ i ] ), wrong );

		lower_store ( t, lower_offset ( t, bases_vbase_address ( t, address, record_index, vbases [ i ] ), -HIDDEN_OFFSETS_SIZE ), moved );

	}

}

code::hidden_reach code::hidden_offsets_reach ( const translation& t, int32_t record_index, int32_t k, int32_t overrider, int64_t& adjust ) {

	const record& holder = t.records [ record_index ];
	hidden_reach reach;
	int32_t vbase = holder.table_vbases [ k ];

	if ( vbase < 0 || !holder.vbase_hidden [ holder.vbases.find ( vbase ) ] || overrider == vbase || scopes_is_base ( t, vbase, overrider ) )
		return reach;

	int32_t through = -1;
	int64_t inner = 0;

	reach.before = holder.table_offsets [ k ] - bases_vbase_offset ( t, record_index, vbase ) + HIDDEN_OFFSETS_SIZE;

	if ( overrider == record_index || !scopes_base_path ( t, record_index, overrider, through, inner ) || through < 0 )
		return reach;

	reach.pointer = holder.table_offsets [ k ] - holder.vbptr;
	reach.entry = ( holder.vbtable_order.find ( through ) + 1 ) * BASES_ENTRY;
	adjust += bases_vbase_offset ( t, record_index, through ) - holder.table_offsets [ k ];

	return reach;

}

int32_t code::hidden_offsets_moved ( translation& t, int32_t self, const hidden_reach& reach ) {

	if ( reach.before == 0 )
		return self;

	int32_t wrong = lower_add ( t, ir_op::EXTEND_S, ir_type::I64, lower_load ( t, ir_type::I32, lower_offset ( t, self, -reach.before ) ) );
	int32_t whole = lower_add ( t, ir_op::SUB, ir_type::I64, self, wrong );

	if ( reach.entry == 0 )
		return whole;

	int32_t pointer = lower_offset ( t, whole, -reach.pointer );
	int32_t table = lower_load ( t, ir_type::I64, pointer );
	int32_t distance = lower_add ( t, ir_op::EXTEND_S, ir_type::I64, lower_load ( t, ir_type::I32, lower_offset ( t, table, reach.entry ) ) );

	return lower_add ( t, ir_op::ADD, ir_type::I64, pointer, distance );

}