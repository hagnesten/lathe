#include "code/compile/front/system_rtti/system_rtti.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/types/types.h"

int32_t code::system_rtti_type ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, types_referred ( t.types, type ) );
	const type_entry one = types_at ( t.types, plain );
	stock::writer name;
	stock::writer shown;

	linked_type ( t, plain, "_ZTI", name );
	scopes_write_type ( t, plain, shown );
	shown.add ( "::(type information)" );

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol >= 0 && t.module.symbols [ symbol ].defined )
		return symbol;

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ symbol ].shown = shown.take ( );

	}

	bool unfinished = system_rtti_unfinished ( t, plain );
	bool local = unfinished || linkage_internal_type ( t, plain );

	if ( one.kind == type_kind::RECORD && !unfinished ) {

		if ( !images_define ( t, one.entity, symbol, 2 * TABLES_ENTRY ) )
			return symbol;

		local = t.module.symbols [ symbol ].local;

	} else {

		system_rtti_start ( t, symbol, 2 * TABLES_ENTRY, local );

	}

	images_aim ( t, symbol, 0, images_outside ( t, system_rtti_kind ( t, plain ), ir_symbol_kind::READ_ONLY ), SYSTEM_RTTI_SKIP );
	images_aim ( t, symbol, TABLES_ENTRY, system_rtti_name ( t, plain, local ), 0 );

	if ( one.kind == type_kind::RECORD && !unfinished )
		system_rtti_class ( t, symbol, one.entity );
	else if ( one.kind == type_kind::POINTER || one.kind == type_kind::MEMBER )
		system_rtti_pointer ( t, symbol, plain );

	return symbol;

}

bool code::system_rtti_unfinished ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::RECORD )
		return !t.records [ one.entity ].complete;

	if ( one.kind == type_kind::MEMBER && !t.records [ types_at ( t.types, one.entity ).entity ].complete )
		return true;

	return ( one.kind == type_kind::POINTER || one.kind == type_kind::MEMBER ) && system_rtti_unfinished ( t, types_unqualified ( t.types, one.base ) );

}

const char* code::system_rtti_kind ( const translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::POINTER: return "_ZTVN10__cxxabiv119__pointer_type_infoE";
		case type_kind::MEMBER: return "_ZTVN10__cxxabiv129__pointer_to_member_type_infoE";
		case type_kind::ARRAY: return "_ZTVN10__cxxabiv117__array_type_infoE";
		case type_kind::FUNCTION: return "_ZTVN10__cxxabiv120__function_type_infoE";
		case type_kind::ENUM: return "_ZTVN10__cxxabiv116__enum_type_infoE";
		case type_kind::RECORD: break;
		default: return "_ZTVN10__cxxabiv123__fundamental_type_infoE";

	}

	if ( t.records [ one.entity ].bases.empty ( ) )
		return "_ZTVN10__cxxabiv117__class_type_infoE";

	return system_rtti_single ( t, one.entity ) ? "_ZTVN10__cxxabiv120__si_class_type_infoE" : "_ZTVN10__cxxabiv121__vmi_class_type_infoE";

}

bool code::system_rtti_single ( const translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];

	if ( one.bases.count ( ) != 1 || one.base_virtual [ 0 ] || one.base_access [ 0 ] != ENTITIES_PUBLIC || one.base_offsets [ 0 ] != 0 )
		return false;

	bool inner = t.records [ one.bases [ 0 ] ].vfptr != ENTITIES_NO_VFPTR;

	return scopes_empty ( t, one.bases [ 0 ] ) || inner == ( one.vfptr != ENTITIES_NO_VFPTR );

}

void code::system_rtti_shape ( const translation& t, int32_t record_index, system_rtti_paths& out ) {

	const record& one = t.records [ record_index ];

	for ( int32_t i = 0; i < one.bases.count ( ); i++ ) {

		int32_t base = one.bases [ i ];

		if ( one.base_virtual [ i ] ) {

			if ( out.shared.has ( base ) )
				out.flags |= SYSTEM_RTTI_SHARES;
			else if ( out.plain.has ( base ) )
				out.flags |= SYSTEM_RTTI_REPEATS;

			out.shared.push ( base );

		} else {

			if ( out.plain.has ( base ) || out.shared.has ( base ) )
				out.flags |= SYSTEM_RTTI_REPEATS;

			out.plain.push ( base );

		}

		system_rtti_shape ( t, base, out );

	}

}

void code::system_rtti_class ( translation& t, int32_t symbol, int32_t record_index ) {

	const record one = t.records [ record_index ];
	int64_t at = 2 * TABLES_ENTRY;

	if ( one.bases.empty ( ) )
		return;

	if ( system_rtti_single ( t, record_index ) ) {

		t.module.symbols [ symbol ].size = at + TABLES_ENTRY;
		t.module.symbols [ symbol ].bytes.fill ( static_cast < int32_t > ( at + TABLES_ENTRY ), 0 );
		images_aim ( t, symbol, at, system_rtti_type ( t, t.records [ one.bases [ 0 ] ].type ), 0 );

		return;

	}

	int64_t size = at + ( 1 + 2 * static_cast < int64_t > ( one.bases.count ( ) ) ) * TABLES_ENTRY;
	system_rtti_paths paths;

	system_rtti_shape ( t, record_index, paths );
	t.module.symbols [ symbol ].size = size;
	t.module.symbols [ symbol ].bytes.fill ( static_cast < int32_t > ( size ), 0 );
	system_rtti_number ( t, symbol, at, paths.flags );
	system_rtti_number ( t, symbol, at + 4, static_cast < uint32_t > ( one.bases.count ( ) ) );
	at += TABLES_ENTRY;

	for ( int32_t i = 0; i < one.bases.count ( ); i++ ) {

		bool is_virtual = one.base_virtual [ i ] != 0;
		int64_t offset = is_virtual ? tables_vbase_position ( t, record_index, one.bases [ i ] ) : one.base_offsets [ i ];
		int64_t marks = ( is_virtual ? SYSTEM_RTTI_VIRTUAL : 0 ) | ( one.base_access [ i ] == ENTITIES_PUBLIC ? SYSTEM_RTTI_PUBLIC : 0 );

		images_aim ( t, symbol, at, system_rtti_type ( t, t.records [ one.bases [ i ] ].type ), 0 );
		images_number ( t, symbol, at + TABLES_ENTRY, offset * 256 + marks );
		at += 2 * TABLES_ENTRY;

	}

}

void code::system_rtti_pointer ( translation& t, int32_t symbol, int32_t type ) {

	const type_entry one = types_at ( t.types, type );
	bool member = one.kind == type_kind::MEMBER;
	int32_t inner = types_unqualified ( t.types, one.base );
	uint8_t qualifiers = types_at ( t.types, one.base ).qualifiers;
	int64_t size = ( member ? 5 : 4 ) * TABLES_ENTRY;
	uint32_t flags = 0;

	if ( qualifiers & TYPES_CONST )
		flags |= SYSTEM_RTTI_CONST;

	if ( qualifiers & TYPES_VOLATILE )
		flags |= SYSTEM_RTTI_VOLATILE;

	if ( system_rtti_unfinished ( t, inner ) )
		flags |= SYSTEM_RTTI_UNFINISHED;

	if ( member && !t.records [ types_at ( t.types, one.entity ).entity ].complete )
		flags |= SYSTEM_RTTI_UNFINISHED_CLASS;

	if ( types_kind ( t.types, inner ) == type_kind::FUNCTION && ( qualifiers & TYPES_NOEXCEPT ) ) {

		flags |= SYSTEM_RTTI_NOEXCEPT;
		inner = types_function_as ( t.types, inner, qualifiers & ~TYPES_NOEXCEPT );

	}

	t.module.symbols [ symbol ].size = size;
	t.module.symbols [ symbol ].bytes.fill ( static_cast < int32_t > ( size ), 0 );
	system_rtti_number ( t, symbol, 2 * TABLES_ENTRY, flags );
	images_aim ( t, symbol, 3 * TABLES_ENTRY, system_rtti_type ( t, inner ), 0 );

	if ( member )
		images_aim ( t, symbol, 4 * TABLES_ENTRY, system_rtti_type ( t, one.entity ), 0 );

}

void code::system_rtti_start ( translation& t, int32_t symbol, int64_t size, bool local ) {

	ir_symbol& made = t.module.symbols [ symbol ];

	made.defined = true;
	made.local = local;
	made.shared = !local;
	made.align = TABLES_ENTRY;
	made.size = size;
	made.bytes.fill ( static_cast < int32_t > ( size ), 0 );

}

int32_t code::system_rtti_name ( translation& t, int32_t type, bool local ) {

	stock::writer name;

	linked_type ( t, type, "_ZTS", name );

	int32_t symbol = images_outside ( t, name.get ( ), ir_symbol_kind::READ_ONLY );
	const char* letters = name.get ( ) + stock::length ( "_ZTS" );
	int32_t star = local ? 1 : 0;
	int32_t length = stock::length ( letters );

	system_rtti_start ( t, symbol, static_cast < int64_t > ( star ) + length + 1, local );

	ir_symbol& made = t.module.symbols [ symbol ];

	made.align = 1;

	if ( local )
		made.bytes [ 0 ] = '*';

	stock::bytes_copy ( made.bytes.data ( ) + star, letters, length );

	return symbol;

}

void code::system_rtti_number ( translation& t, int32_t symbol, int64_t at, uint32_t value ) {

	stock::bytes_copy ( t.module.symbols [ symbol ].bytes.data ( ) + at, &value, 4 );

}

int32_t code::system_rtti_of ( translation& t, int32_t address ) {

	return lower_load ( t, ir_type::I64, lower_offset ( t, lower_load ( t, ir_type::I64, address ), -TABLES_ENTRY ) );

}

int32_t code::system_rtti_whole ( translation& t, int32_t address ) {

	int32_t table = lower_load ( t, ir_type::I64, address );

	return lower_add ( t, ir_op::ADD, ir_type::I64, address, lower_load ( t, ir_type::I64, lower_offset ( t, table, -TABLES_BEFORE * TABLES_ENTRY ) ) );

}

int32_t code::system_rtti_cast ( translation& t, int32_t address, int32_t source, int32_t target ) {

	int32_t from = lower_symbol ( t, system_rtti_type ( t, source ) );
	int32_t to = lower_symbol ( t, system_rtti_type ( t, target ) );
	int32_t values [ 4 ] = { address, from, to, lower_constant ( t, ir_type::I64, -1 ) };

	return lower_call ( t, ir_type::I64, -1, images_outside ( t, SYSTEM_RTTI_CAST, ir_symbol_kind::FUNCTION ), values, 4 );

}