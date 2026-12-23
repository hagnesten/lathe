#include "code/compile/front/bases/bases.h"
#include "code/compile/front/hidden_offsets/hidden_offsets.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/system_layout/tables/tables.h"

void code::bases_collect ( translation& t, int32_t record_index ) {

	stock::list < int32_t > found;
	stock::list < int32_t > order;
	const stock::list < int32_t > direct = t.records [ record_index ].bases;
	const stock::list < uint8_t > virtuals = t.records [ record_index ].base_virtual;
	int32_t shared = -1;

	for ( int32_t b = 0; b < direct.count ( ); b++ ) {

		for ( int32_t one : t.records [ direct [ b ] ].vbases )
			if ( !found.has ( one ) )
				found.push ( one );

		if ( virtuals [ b ] && !found.has ( direct [ b ] ) )
			found.push ( direct [ b ] );

		if ( shared < 0 && !virtuals [ b ] && t.records [ direct [ b ] ].vbptr != ENTITIES_NO_VFPTR )
			shared = b;

	}

	if ( shared >= 0 )
		order = t.records [ direct [ shared ] ].vbtable_order;

	for ( int32_t one : found )
		if ( !order.has ( one ) )
			order.push ( one );

	record& made = t.records [ record_index ];

	made.vbases = found;
	made.vbtable_order = order;
	made.vbptr_base = shared;
	made.vbase_offsets.clear ( );
	made.vbptr_offsets.clear ( );
	made.vbptr_classes.clear ( );
	made.vbptr_symbols.clear ( );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		made.vbase_offsets.push ( 0 );

}

void code::bases_place ( translation& t, int32_t record_index, int64_t& size, int32_t& align ) {

	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	int32_t room = scopes_placed_align ( t.records [ record_index ], BASES_ENTRY, t.records [ record_index ].required );
	int32_t previous = -1;

	hidden_offsets_find ( t, record_index );

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		const record& one = t.records [ vbases [ i ] ];

		int32_t base_align = scopes_placed_align ( t.records [ record_index ], one.align, one.required );

		if ( t.records [ record_index ].vbase_hidden [ i ] || ( previous >= 0 && t.records [ previous ].ends_zero && one.leads_zero ) ) {

			size = ( size + room - 1 ) / room * room + BASES_ENTRY;
			align = stock::max ( align, room );

		}

		align = stock::max ( align, base_align );
		size = ( size + base_align - 1 ) / base_align * base_align;
		t.records [ record_index ].vbase_offsets [ i ] = size;
		t.records [ record_index ].ends_zero = one.ends_zero;
		size += one.nv_size;
		previous = vbases [ i ];

	}

}

void code::bases_find_vbptrs ( translation& t, int32_t record_index, int32_t holder, int64_t offset ) {

	const record& inner = t.records [ holder ];

	if ( inner.vbptr != ENTITIES_NO_VFPTR && !t.records [ record_index ].vbptr_offsets.has ( offset + inner.vbptr ) ) {

		t.records [ record_index ].vbptr_offsets.push ( offset + inner.vbptr );
		t.records [ record_index ].vbptr_classes.push ( holder );
		t.records [ record_index ].vbptr_symbols.push ( -1 );

	}

	for ( int32_t b = 0; b < inner.bases.count ( ); b++ )
		if ( !inner.base_virtual [ b ] )
			bases_find_vbptrs ( t, record_index, inner.bases [ b ], offset + inner.base_offsets [ b ] );

}

int64_t code::bases_vbase_offset ( const translation& t, int32_t record_index, int32_t vbase ) {

	int32_t at = t.records [ record_index ].vbases.find ( vbase );

	return at >= 0 ? t.records [ record_index ].vbase_offsets [ at ] : 0;

}

int32_t code::bases_vbtable ( translation& t, int32_t record_index, int32_t k ) {

	if ( t.records [ record_index ].vbptr_symbols [ k ] >= 0 )
		return t.records [ record_index ].vbptr_symbols [ k ];

	stock::writer name;
	stock::writer shown;
	int64_t location = t.records [ record_index ].vbptr_offsets [ k ];
	int32_t holder = t.records [ record_index ].vbptr_classes [ k ];
	const stock::list < int32_t > order = t.records [ holder ].vbtable_order;
	stock::list < int64_t > entries;
	bool internal = linkage_internal_record ( t, record_index );

	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.add ( "::(vbtable at " ).number ( location ).letter ( ')' );
	mangle_table ( t, record_index, location, "??_8", '7', name );
	entries.push ( -t.records [ holder ].vbptr );

	for ( int32_t one : order )
		entries.push ( bases_vbase_offset ( t, record_index, one ) - location );

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	ir_symbol& made = t.module.symbols [ symbol ];

	made.defined = true;
	made.shared = !internal;
	made.local = internal;
	made.align = BASES_ENTRY;
	made.size = entries.count ( ) * BASES_ENTRY;
	made.bytes.fill ( entries.count ( ) * BASES_ENTRY, 0 );

	for ( int32_t i = 0; i < entries.count ( ); i++ )
		for ( int32_t b = 0; b < BASES_ENTRY; b++ )
			made.bytes [ i * BASES_ENTRY + b ] = static_cast < uint8_t > ( static_cast < uint64_t > ( entries [ i ] ) >> ( b * 8 ) );

	t.records [ record_index ].vbptr_symbols [ k ] = symbol;

	return symbol;

}

int32_t code::bases_vbase_distance ( translation& t, int32_t address, int32_t holder, int32_t vbase ) {

	const record& one = t.records [ holder ];
	int64_t index = one.vbtable_order.find ( vbase ) + 1;
	int32_t table = lower_load ( t, ir_type::I64, lower_offset ( t, address, one.vbptr ) );

	return lower_load ( t, ir_type::I32, lower_offset ( t, table, index * BASES_ENTRY ) );

}

int32_t code::bases_vbase_address ( translation& t, int32_t address, int32_t holder, int32_t vbase ) {

	if ( t.module.system == os::system_kind::LINUX )
		return lower_add ( t, ir_op::ADD, ir_type::I64, address, lower_load ( t, ir_type::I64, lower_offset ( t, lower_load ( t, ir_type::I64, address ), tables_vbase_position ( t, holder, vbase ) ) ) );

	int32_t delta = lower_add ( t, ir_op::EXTEND_S, ir_type::I64, bases_vbase_distance ( t, address, holder, vbase ) );

	return lower_add ( t, ir_op::ADD, ir_type::I64, lower_offset ( t, address, t.records [ holder ].vbptr ), delta );

}

int32_t code::bases_address ( translation& t, int32_t address, int32_t derived, int32_t base ) {

	int32_t vbase = -1;
	int64_t offset = 0;

	if ( derived == base || !scopes_base_path ( t, derived, base, vbase, offset ) )
		return address;

	int32_t moved = vbase >= 0 ? bases_vbase_address ( t, address, derived, vbase ) : address;

	return lower_offset ( t, moved, offset );

}

void code::bases_store_vbptrs ( translation& t, int32_t address, int32_t record_index ) {

	if ( address < 0 || !lower_live ( t ) )
		return;

	for ( int32_t k = 0; k < t.records [ record_index ].vbptr_offsets.count ( ); k++ ) {

		int32_t place = lower_offset ( t, address, t.records [ record_index ].vbptr_offsets [ k ] );

		lower_store ( t, place, lower_symbol ( t, bases_vbtable ( t, record_index, k ) ) );

	}

}