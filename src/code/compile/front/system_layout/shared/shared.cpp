#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/tables/tables.h"

void code::shared_root ( const translation& t, int32_t& value, int64_t& offset ) {

	const ir_function& made = t.module.functions [ t.emissions [ t.emit ].ir ];

	offset = 0;

	while ( made.values [ value ].op == ir_op::ADD && made.values [ made.values [ value ].b ].op == ir_op::CONSTANT ) {

		offset += made.values [ made.values [ value ].b ].number;
		value = made.values [ value ].a;

	}

}

code::shared_tables code::shared_now ( const translation& t ) {

	return t.emit >= 0 ? t.emissions [ t.emit ].shared : shared_tables ( );

}

bool code::shared_known ( const translation& t, int32_t record_index, int32_t address ) {

	const shared_tables& here = t.emissions [ t.emit ].shared;
	int64_t offset = 0;

	if ( here.record != record_index )
		return false;

	shared_root ( t, address, offset );

	return here.root == address && here.offset == offset;

}

int32_t code::shared_value ( translation& t, int32_t record_index, int32_t address ) {

	return shared_known ( t, record_index, address ) ? t.emissions [ t.emit ].shared.value : lower_symbol ( t, images_pointers ( t, record_index ) );

}

void code::shared_open ( translation& t, int32_t record_index, int32_t address, int32_t value ) {

	shared_tables& here = t.emissions [ t.emit ].shared;

	here.record = record_index;
	here.root = address;
	here.value = value;
	shared_root ( t, here.root, here.offset );

}

code::shared_tables code::shared_enter ( translation& t, int32_t owner, int32_t base, int32_t address, int64_t offset ) {

	const shared_tables before = shared_now ( t );

	if ( t.module.system != os::system_kind::LINUX || !lower_live ( t ) || address < 0 || t.records [ base ].vbases.empty ( ) )
		return before;

	stock::list < pointer_entry > pointers;

	tables_pointers ( t, { owner, 0 }, owner, true, pointers );

	int32_t place = tables_pointer_at ( pointers, { base, offset }, base, true );
	int32_t value = lower_offset ( t, shared_value ( t, owner, address ), static_cast < int64_t > ( place ) * TABLES_ENTRY );

	shared_open ( t, base, lower_offset ( t, address, offset ), value );

	return before;

}

void code::shared_leave ( translation& t, const shared_tables& before ) {

	if ( t.emit >= 0 )
		t.emissions [ t.emit ].shared = before;

}

void code::shared_store ( translation& t, int32_t address, int32_t record_index ) {

	const stock::list < table_place > tables = t.records [ record_index ].tables;
	int32_t value = shared_known ( t, record_index, address ) ? t.emissions [ t.emit ].shared.value : -1;

	for ( const table_place& one : tables ) {

		if ( one.twin && value < 0 )
			continue;

		int32_t at = value >= 0 && one.vbase >= 0 ? lower_offset ( t, bases_vbase_address ( t, address, record_index, one.vbase ), one.inner ) : lower_offset ( t, address, one.offset );
		int32_t point = -1;

		if ( value >= 0 && one.pointer >= 0 )
			point = lower_load ( t, ir_type::I64, lower_offset ( t, value, static_cast < int64_t > ( one.pointer ) * TABLES_ENTRY ) );
		else
			point = lower_offset ( t, lower_symbol ( t, images_table ( t, record_index ) ), one.point );

		lower_store ( t, at, point );

	}

}