#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/structors/structors.h"
#include "code/compile/front/system_layout/thunks/thunks.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/system_rtti/system_rtti.h"

int32_t code::images_key ( const translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];

	if ( one.template_index >= 0 )
		return -1;

	for ( int32_t own : one.virtuals )
		if ( t.functions [ own ].record == record_index && ( t.functions [ own ].flags & ( FUNCTION_PURE | FUNCTION_INLINE | FUNCTION_DEFAULTED | FUNCTION_DELETED ) ) == 0 )
			return own;

	return -1;

}

code::image_home code::images_home ( const translation& t, int32_t record_index ) {

	if ( linkage_internal_record ( t, record_index ) )
		return image_home::LOCAL;

	int32_t key = images_key ( t, record_index );

	if ( key < 0 )
		return image_home::SHARED;

	return calls_has_body ( t, key ) ? image_home::HERE : image_home::ELSEWHERE;

}

int32_t code::images_symbol ( translation& t, int32_t record_index, const stock::writer& name, const char* shown ) {

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol >= 0 )
		return symbol;

	stock::writer said;

	scopes_write_type ( t, t.records [ record_index ].type, said );
	said.add ( shown );
	symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	t.module.symbols [ symbol ].shown = said.take ( );

	return symbol;

}

int32_t code::images_table ( translation& t, int32_t record_index ) {

	if ( t.records [ record_index ].vtable >= 0 )
		return t.records [ record_index ].vtable;

	stock::writer name;
	table_group group;

	linked_type ( t, t.records [ record_index ].type, "_ZTV", name );

	int32_t symbol = images_symbol ( t, record_index, name, "::(vtable)" );

	t.records [ record_index ].vtable = symbol;
	tables_build ( t, record_index, { record_index, 0 }, group );

	if ( images_define ( t, record_index, symbol, static_cast < int64_t > ( group.items.count ( ) ) * TABLES_ENTRY ) )
		images_write ( t, symbol, group );

	return symbol;

}

int32_t code::images_pointers ( translation& t, int32_t record_index ) {

	if ( t.records [ record_index ].pointer_table >= 0 )
		return t.records [ record_index ].pointer_table;

	stock::writer name;
	stock::list < pointer_entry > pointers;
	stock::list < table_group > groups;
	stock::list < int32_t > symbols;

	linked_type ( t, t.records [ record_index ].type, "_ZTT", name );
	tables_pointers ( t, { record_index, 0 }, record_index, true, pointers );

	int32_t symbol = images_symbol ( t, record_index, name, "::(vtable pointers)" );

	t.records [ record_index ].pointer_table = symbol;

	if ( !images_define ( t, record_index, symbol, static_cast < int64_t > ( pointers.count ( ) ) * TABLES_ENTRY ) )
		return symbol;

	for ( int32_t i = 0; i < pointers.count ( ); i++ ) {

		const pointer_entry& one = pointers [ i ];
		int32_t at = 0;

		while ( at < groups.count ( ) && ( groups [ at ].record != one.record || groups [ at ].whole.start != one.start ) )
			at++;

		if ( at == groups.count ( ) ) {

			table_group made;

			symbols.push ( images_building ( t, record_index, one.record, one.start, made ) );
			groups.push ( stock::move ( made ) );

		}

		images_aim ( t, symbol, static_cast < int64_t > ( i ) * TABLES_ENTRY, symbols [ at ], tables_point ( groups [ at ], one.part ) );

	}

	return symbol;

}

int32_t code::images_building ( translation& t, int32_t record_index, int32_t base, int64_t start, table_group& group ) {

	tables_build ( t, base, { record_index, start }, group );

	if ( base == record_index )
		return images_table ( t, record_index );

	stock::writer name;

	linked_building ( t, t.records [ record_index ].type, start, t.records [ base ].type, name );

	int32_t symbol = images_symbol ( t, record_index, name, "::(vtable while it is built)" );

	if ( images_define ( t, record_index, symbol, static_cast < int64_t > ( group.items.count ( ) ) * TABLES_ENTRY ) )
		images_write ( t, symbol, group );

	return symbol;

}

bool code::images_define ( translation& t, int32_t record_index, int32_t symbol, int64_t size ) {

	image_home home = images_home ( t, record_index );
	ir_symbol& made = t.module.symbols [ symbol ];

	if ( home == image_home::ELSEWHERE ) {

		if ( !t.waiting_images.has ( record_index ) )
			t.waiting_images.push ( record_index );

		return false;

	}

	made.defined = true;
	made.local = home == image_home::LOCAL;
	made.shared = home == image_home::SHARED;
	made.align = TABLES_ENTRY;
	made.size = size;
	made.bytes.fill ( static_cast < int32_t > ( size ), 0 );

	return true;

}

void code::images_write ( translation& t, int32_t symbol, const table_group& group ) {

	t.tabling++;

	for ( int32_t i = 0; i < group.items.count ( ); i++ ) {

		const table_item& item = group.items [ i ];
		int64_t at = static_cast < int64_t > ( i ) * TABLES_ENTRY;

		if ( item.kind == table_item_kind::NUMBER )
			images_number ( t, symbol, at, item.number );
		else if ( item.kind == table_item_kind::INFO )
			images_aim ( t, symbol, at, system_rtti_type ( t, t.records [ group.record ].type ), 0 );
		else
			images_aim ( t, symbol, at, images_target ( t, item ), 0 );

	}

	t.tabling--;

}

void code::images_number ( translation& t, int32_t symbol, int64_t at, int64_t value ) {

	stock::bytes_copy ( t.module.symbols [ symbol ].bytes.data ( ) + at, &value, TABLES_ENTRY );

}

void code::images_aim ( translation& t, int32_t symbol, int64_t at, int32_t target, int64_t addend ) {

	ir_relocation moved;

	moved.offset = at;
	moved.symbol = target;
	moved.addend = addend;
	t.module.symbols [ symbol ].relocations.push ( moved );

}

int32_t code::images_target ( translation& t, const table_item& item ) {

	int32_t aimed = item.chosen.function;

	if ( t.functions [ aimed ].flags & ( FUNCTION_PURE | FUNCTION_DELETED ) )
		return images_outside ( t, IMAGES_PURE, ir_symbol_kind::FUNCTION );

	if ( t.functions [ aimed ].flags & FUNCTION_DESTRUCTOR )
		aimed = structors_destroy ( t, item.chosen.part.record, item.kind == table_item_kind::DELETE ? structor_form::DELETING : structor_form::WHOLE );

	return thunks_needed ( item.move ) ? thunks_symbol ( t, aimed, item.move ) : calls_symbol ( t, aimed );

}

int32_t code::images_outside ( translation& t, const char* name, ir_symbol_kind kind ) {

	int32_t symbol = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( symbol < 0 )
		symbol = ir_symbol_add ( t.module, name, stock::length ( name ), kind );

	return symbol;

}

void code::images_keep ( translation& t, int32_t function_index ) {

	int32_t record_index = t.functions [ function_index ].record;

	if ( record_index < 0 || images_key ( t, record_index ) != function_index )
		return;

	images_table ( t, record_index );
	system_rtti_type ( t, t.records [ record_index ].type );

	if ( !t.records [ record_index ].vbases.empty ( ) )
		images_pointers ( t, record_index );

}

void code::images_finish ( translation& t ) {

	for ( int32_t i = 0; i < t.waiting_images.count ( ); i++ ) {

		int32_t record_index = t.waiting_images [ i ];

		if ( images_home ( t, record_index ) == image_home::ELSEWHERE )
			continue;

		bool table = t.records [ record_index ].vtable >= 0;
		bool pointers = t.records [ record_index ].pointer_table >= 0;

		t.records [ record_index ].vtable = -1;
		t.records [ record_index ].pointer_table = -1;
		system_rtti_type ( t, t.records [ record_index ].type );

		if ( table )
			images_table ( t, record_index );

		if ( pointers )
			images_pointers ( t, record_index );

	}

}