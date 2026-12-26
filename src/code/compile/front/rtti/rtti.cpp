#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/system_rtti/system_rtti.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/tries/tries.h"

void code::rtti_put32 ( translation& t, int32_t symbol, int64_t at, int64_t value ) {

	for ( int32_t b = 0; b < 4; b++ )
		t.module.symbols [ symbol ].bytes [ static_cast < int32_t > ( at + b ) ] = static_cast < uint8_t > ( static_cast < uint64_t > ( value ) >> ( b * 8 ) );

}

void code::rtti_image ( translation& t, int32_t symbol, int64_t at, int32_t target ) {

	ir_relocation moved;

	moved.offset = at;
	moved.symbol = target;
	moved.kind = IR_RELOCATION_IMAGE;
	t.module.symbols [ symbol ].relocations.push ( moved );

}

int32_t code::rtti_data ( translation& t, const stock::writer& name, const stock::writer& shown, ir_symbol_kind kind, int64_t size, bool internal, bool& fresh ) {

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	fresh = symbol < 0 || !t.module.symbols [ symbol ].defined;

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), kind );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	if ( !fresh )
		return symbol;

	ir_symbol& made = t.module.symbols [ symbol ];

	made.kind = kind;
	made.defined = true;
	made.shared = !internal;
	made.local = internal;
	made.align = 4;
	made.size = size;
	made.bytes.fill ( static_cast < int32_t > ( size ), 0 );
	made.relocations.clear ( );

	return symbol;

}

int32_t code::rtti_info_table ( translation& t ) {

	const char* name = "??_7type_info@@6B@";
	const char* spare = "(no type_info table)";
	int32_t found = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( found >= 0 )
		return found;

	int32_t fallback = ir_symbol_find ( t.module, spare, stock::length ( spare ) );

	if ( fallback < 0 ) {

		fallback = ir_symbol_add ( t.module, spare, stock::length ( spare ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ fallback ].defined = true;
		t.module.symbols [ fallback ].shared = true;
		t.module.symbols [ fallback ].align = 8;
		t.module.symbols [ fallback ].size = 8;
		t.module.symbols [ fallback ].bytes.fill ( 8, 0 );

	}

	int32_t symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::READ_ONLY );

	t.module.symbols [ symbol ].fallback = fallback;
	t.module.symbols [ symbol ].shown = stock::text ( "type_info::(vtable)" );

	return symbol;

}

int32_t code::rtti_descriptor ( translation& t, int32_t type ) {

	if ( t.module.system == os::system_kind::LINUX )
		return system_rtti_type ( t, type );

	int32_t plain = types_unqualified ( t.types, types_referred ( t.types, type ) );
	stock::writer inner;
	stock::writer name;
	stock::writer shown;
	bool fresh = false;
	bool internal = linkage_internal_type ( t, plain );

	mangle_descriptor_name ( t, plain, inner );
	name.add ( "??_R0" ).add ( inner.get ( ), inner.size ( ) ).add ( "@8" );
	shown.add ( "(type descriptor for " );
	scopes_write_type ( t, plain, shown );
	shown.letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::DATA, RTTI_DESCRIPTOR_NAME + inner.size ( ) + 2, internal, fresh );

	if ( !fresh )
		return symbol;

	int32_t table = rtti_info_table ( t );
	ir_relocation moved;

	moved.symbol = table;
	t.module.symbols [ symbol ].align = 8;
	t.module.symbols [ symbol ].relocations.push ( moved );
	t.module.symbols [ symbol ].bytes [ RTTI_DESCRIPTOR_NAME ] = '.';

	for ( int32_t i = 0; i < inner.size ( ); i++ )
		t.module.symbols [ symbol ].bytes [ RTTI_DESCRIPTOR_NAME + 1 + i ] = static_cast < uint8_t > ( inner.get ( ) [ i ] );

	return symbol;

}

int32_t code::rtti_serialize ( translation& t, int32_t record_index, int32_t parent, bool virtual_edge, uint8_t access, int64_t offset, stock::list < rtti_class >& out ) {

	int32_t index = out.count ( );
	rtti_class made;

	made.record = record_index;
	made.flags = RTTI_HAS_HIERARCHY;

	if ( parent >= 0 ) {

		if ( access != ENTITIES_PUBLIC )
			made.flags |= RTTI_PRIVATE | RTTI_PRIVATE_PATH;

		if ( virtual_edge ) {

			made.flags |= RTTI_VIRTUAL;
			made.virtual_root = record_index;

		} else {

			if ( out [ parent ].flags & RTTI_PRIVATE_PATH )
				made.flags |= RTTI_PRIVATE_PATH;

			made.virtual_root = out [ parent ].virtual_root;
			made.displacement = out [ parent ].displacement + offset;

		}

	}

	out.push ( made );

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	const stock::list < int64_t > offsets = t.records [ record_index ].base_offsets;
	const stock::list < uint8_t > virtuals = t.records [ record_index ].base_virtual;
	const stock::list < uint8_t > accesses = t.records [ record_index ].base_access;
	int32_t contained = 0;

	for ( int32_t b = 0; b < bases.count ( ); b++ )
		contained += rtti_serialize ( t, bases [ b ], index, virtuals [ b ] != 0, accesses [ b ], offsets [ b ], out ) + 1;

	out [ index ].contained = contained;

	return contained;

}

int32_t code::rtti_hierarchy ( translation& t, int32_t record_index ) {

	stock::writer type_name;
	stock::writer name;
	stock::writer shown;
	bool fresh = false;
	bool internal = linkage_internal_record ( t, record_index );

	mangle_class ( t, record_index, type_name );
	name.add ( "??_R3" ).add ( type_name.get ( ), type_name.size ( ) ).letter ( '8' );
	shown.add ( "(hierarchy of " );
	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::READ_ONLY, RTTI_HIERARCHY_SIZE, internal, fresh );

	if ( !fresh )
		return symbol;

	stock::list < rtti_class > classes;
	stock::list < int32_t > virtuals;
	stock::list < int32_t > unique;
	stock::list < int32_t > ambiguous;
	uint32_t attributes = 0;

	rtti_serialize ( t, record_index, -1, false, ENTITIES_PUBLIC, 0, classes );

	for ( int32_t i = 0; i < classes.count ( ); ) {

		if ( ( classes [ i ].flags & RTTI_VIRTUAL ) && virtuals.has ( classes [ i ].record ) ) {

			i += classes [ i ].contained + 1;

			continue;

		}

		if ( classes [ i ].flags & RTTI_VIRTUAL )
			virtuals.push ( classes [ i ].record );

		if ( unique.has ( classes [ i ].record ) )
			ambiguous.push ( classes [ i ].record );
		else
			unique.push ( classes [ i ].record );

		i++;

	}

	for ( rtti_class& one : classes ) {

		if ( ambiguous.has ( one.record ) ) {

			one.flags |= RTTI_AMBIGUOUS;
			attributes |= RTTI_AMBIGUOUS_BASES;

		}

		if ( t.records [ one.record ].bases.count ( ) > 1 )
			attributes |= RTTI_BRANCHING;

	}

	if ( ( attributes & RTTI_BRANCHING ) && !t.records [ record_index ].vbases.empty ( ) )
		attributes |= RTTI_VIRTUAL_BRANCHING;

	stock::writer array_name;
	stock::writer array_shown;
	bool array_fresh = false;

	array_name.add ( "??_R2" ).add ( type_name.get ( ), type_name.size ( ) ).letter ( '8' );
	array_shown.add ( "(base array of " );
	scopes_write_type ( t, t.records [ record_index ].type, array_shown );
	array_shown.letter ( ')' );

	int32_t array = rtti_data ( t, array_name, array_shown, ir_symbol_kind::READ_ONLY, ( classes.count ( ) + 1 ) * 4, internal, array_fresh );

	rtti_put32 ( t, symbol, 4, attributes );
	rtti_put32 ( t, symbol, RTTI_HIERARCHY_COUNT, classes.count ( ) );
	rtti_image ( t, symbol, RTTI_HIERARCHY_ARRAY, array );

	if ( !array_fresh )
		return symbol;

	for ( int32_t i = 0; i < classes.count ( ); i++ )
		rtti_image ( t, array, i * 4, rtti_base ( t, classes [ i ], record_index ) );

	return symbol;

}

int32_t code::rtti_base ( translation& t, const rtti_class& one, int32_t holder ) {

	int64_t vbptr = one.virtual_root >= 0 ? t.records [ holder ].vbptr : -1;
	int64_t vbtable = one.virtual_root >= 0 ? static_cast < int64_t > ( t.records [ holder ].vbtable_order.find ( one.virtual_root ) + 1 ) * 4 : 0;
	stock::writer type_name;
	stock::writer name;
	stock::writer shown;
	bool fresh = false;
	bool internal = linkage_internal_record ( t, one.record );

	mangle_class ( t, one.record, type_name );
	name.add ( "??_R1" );
	mangle_number ( one.displacement, name );
	mangle_number ( vbptr, name );
	mangle_number ( vbtable, name );
	mangle_number ( one.flags, name );
	name.add ( type_name.get ( ), type_name.size ( ) ).letter ( '8' );
	shown.add ( "(base descriptor for " );
	scopes_write_type ( t, t.records [ one.record ].type, shown );
	shown.letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::READ_ONLY, RTTI_BASE_SIZE, internal, fresh );

	if ( !fresh )
		return symbol;

	rtti_put32 ( t, symbol, 4, one.contained );
	rtti_put32 ( t, symbol, RTTI_BASE_MEMBER, one.displacement );
	rtti_put32 ( t, symbol, RTTI_BASE_VBPTR, vbptr );
	rtti_put32 ( t, symbol, RTTI_BASE_VBTABLE, vbtable );
	rtti_put32 ( t, symbol, RTTI_BASE_ATTRIBUTES, one.flags );

	int32_t descriptor = rtti_descriptor ( t, t.records [ one.record ].type );
	int32_t hierarchy = rtti_hierarchy ( t, one.record );

	rtti_image ( t, symbol, 0, descriptor );
	rtti_image ( t, symbol, RTTI_BASE_SIZE - 4, hierarchy );

	return symbol;

}

int32_t code::rtti_locator ( translation& t, int32_t record_index, int32_t k ) {

	stock::writer name;
	stock::writer shown;
	bool fresh = false;
	bool internal = linkage_internal_record ( t, record_index );
	int64_t offset = k >= 0 ? t.records [ record_index ].table_offsets [ k ] : t.records [ record_index ].vfptr;

	mangle_table ( t, record_index, offset, "??_R4", '6', name );
	shown.add ( "(locator for " );
	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.add ( " at " ).number ( offset ).letter ( ')' );

	int32_t symbol = rtti_data ( t, name, shown, ir_symbol_kind::READ_ONLY, RTTI_LOCATOR_SIZE, internal, fresh );

	if ( !fresh )
		return symbol;

	rtti_put32 ( t, symbol, 0, 1 );
	rtti_put32 ( t, symbol, RTTI_LOCATOR_OFFSET, offset );

	int32_t descriptor = rtti_descriptor ( t, t.records [ record_index ].type );
	int32_t hierarchy = rtti_hierarchy ( t, record_index );

	rtti_image ( t, symbol, RTTI_LOCATOR_DESCRIPTOR, descriptor );
	rtti_image ( t, symbol, RTTI_LOCATOR_HIERARCHY, hierarchy );
	rtti_image ( t, symbol, RTTI_LOCATOR_SELF, symbol );

	return symbol;

}

bool code::rtti_polymorphic ( const translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];

	if ( t.module.system == os::system_kind::WINDOWS )
		return one.vfptr != ENTITIES_NO_VFPTR || !one.table_offsets.empty ( );

	bool inherited = false;

	for ( int32_t base : one.bases )
		inherited = inherited || rtti_polymorphic ( t, base );

	return inherited || !one.virtuals.empty ( );

}

int32_t code::rtti_vfptr_address ( translation& t, int32_t address, int32_t record_index ) {

	if ( t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR )
		return lower_offset ( t, address, t.records [ record_index ].vfptr );

	return calls_table_address ( t, address, record_index, 0 );

}

int32_t code::rtti_image_value ( translation& t, int32_t base, int32_t address ) {

	return lower_add ( t, ir_op::ADD, ir_type::I64, base, lower_add ( t, ir_op::EXTEND_S, ir_type::I64, lower_load ( t, ir_type::I32, address ) ) );

}

int32_t code::rtti_dynamic_descriptor ( translation& t, int32_t vfptr_address ) {

	if ( t.module.system == os::system_kind::LINUX )
		return system_rtti_of ( t, vfptr_address );

	int32_t table = lower_load ( t, ir_type::I64, vfptr_address );
	int32_t locator = lower_load ( t, ir_type::I64, lower_offset ( t, table, -8 ) );
	int32_t self = lower_add ( t, ir_op::EXTEND_S, ir_type::I64, lower_load ( t, ir_type::I32, lower_offset ( t, locator, RTTI_LOCATOR_SELF ) ) );
	int32_t base = lower_add ( t, ir_op::SUB, ir_type::I64, locator, self );

	return rtti_image_value ( t, base, lower_offset ( t, locator, RTTI_LOCATOR_DESCRIPTOR ) );

}

int32_t code::rtti_complete_object ( translation& t, int32_t vfptr_address ) {

	if ( t.module.system == os::system_kind::LINUX )
		return system_rtti_whole ( t, vfptr_address );

	int32_t table = lower_load ( t, ir_type::I64, vfptr_address );
	int32_t locator = lower_load ( t, ir_type::I64, lower_offset ( t, table, -8 ) );
	int32_t offset = lower_add ( t, ir_op::EXTEND_U, ir_type::I64, lower_load ( t, ir_type::I32, lower_offset ( t, locator, RTTI_LOCATOR_OFFSET ) ) );

	return lower_add ( t, ir_op::SUB, ir_type::I64, vfptr_address, offset );

}

void code::rtti_refuse ( translation& t, const char* name, int32_t first, int32_t second ) {

	if ( t.exceptions )
		tries_raise ( t, name, first, second );
	else
		lower_add ( t, ir_op::TRAP, ir_type::NONE );

}

int32_t code::rtti_cast_helper ( translation& t ) {

	const char* name = "(dynamic cast)";
	int32_t found = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( found >= 0 )
		return found;

	int32_t ir = t.module.functions.count ( );

	t.module.functions.emplace ( );

	int32_t symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );
	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].local = true;
	t.module.symbols [ symbol ].firm = true;
	made.symbol = symbol;
	made.result = ir_type::I64;
	made.parameters.push ( ir_type::I64 );
	made.parameters.push ( ir_type::I64 );
	made.parameters.push ( ir_type::I64 );
	made.parameters.push ( ir_type::I64 );
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );

	int32_t object = ir_parameter ( made, 0 );
	int32_t target = ir_parameter ( made, 1 );
	int32_t from = ir_parameter ( made, 2 );
	int32_t source = ir_parameter ( made, 3 );
	int32_t zero = ir_constant ( made, ir_type::I64, 0 );
	int32_t start = ir_block_add ( made );
	int32_t seek = ir_block_add ( made );
	int32_t seek_body = ir_block_add ( made );
	int32_t seek_check = ir_block_add ( made );
	int32_t seek_next = ir_block_add ( made );
	int32_t seek_hit = ir_block_add ( made );
	int32_t reset = ir_block_add ( made );
	int32_t head = ir_block_add ( made );
	int32_t body = ir_block_add ( made );
	int32_t check = ir_block_add ( made );
	int32_t next = ir_block_add ( made );
	int32_t hit = ir_block_add ( made );
	int32_t fail = ir_block_add ( made );

	ir_branch ( made, ir_add ( made, ir_op::NE, ir_type::B, object, zero ), start, fail );
	ir_block_enter ( made, start );

	int32_t table = ir_load ( made, ir_type::I64, object );
	int32_t locator = ir_load ( made, ir_type::I64, ir_offset ( made, table, -8 ) );
	int32_t self = ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, locator, RTTI_LOCATOR_SELF ) ) );
	int32_t base = ir_add ( made, ir_op::SUB, ir_type::I64, locator, self );
	int32_t offset = ir_add ( made, ir_op::EXTEND_U, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, locator, RTTI_LOCATOR_OFFSET ) ) );
	int32_t complete = ir_add ( made, ir_op::SUB, ir_type::I64, object, offset );
	int32_t hierarchy = ir_add ( made, ir_op::ADD, ir_type::I64, base, ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, locator, RTTI_LOCATOR_HIERARCHY ) ) ) );
	int32_t count = ir_add ( made, ir_op::EXTEND_U, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, hierarchy, RTTI_HIERARCHY_COUNT ) ) );
	int32_t array = ir_add ( made, ir_op::ADD, ir_type::I64, base, ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, hierarchy, RTTI_HIERARCHY_ARRAY ) ) ) );
	int32_t counter = ir_slot ( made, 8, 8 );

	ir_store ( made, counter, zero );
	ir_jump ( made, seek );
	ir_block_enter ( made, seek );

	int32_t seek_index = ir_load ( made, ir_type::I64, counter );

	ir_branch ( made, ir_add ( made, ir_op::LT_U, ir_type::B, seek_index, count ), seek_body, reset );
	ir_block_enter ( made, reset );
	ir_store ( made, counter, zero );
	ir_jump ( made, head );
	ir_block_enter ( made, seek_body );

	int32_t seek_entry = rtti_helper_entry ( made, base, array, seek_index );

	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, rtti_helper_descriptor ( made, base, seek_entry ), source ), seek_check, seek_next );
	ir_block_enter ( made, seek_check );
	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, rtti_helper_address ( made, complete, seek_entry ), from ), seek_hit, seek_next );
	ir_block_enter ( made, seek_hit );
	ir_store ( made, counter, zero );
	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, rtti_helper_hidden ( made, seek_entry ), ir_constant ( made, ir_type::I32, 0 ) ), head, fail );
	ir_block_enter ( made, seek_next );
	ir_store ( made, counter, ir_add ( made, ir_op::ADD, ir_type::I64, seek_index, ir_constant ( made, ir_type::I64, 1 ) ) );
	ir_jump ( made, seek );
	ir_block_enter ( made, head );

	int32_t index = ir_load ( made, ir_type::I64, counter );

	ir_branch ( made, ir_add ( made, ir_op::LT_U, ir_type::B, index, count ), body, fail );
	ir_block_enter ( made, body );

	int32_t entry = rtti_helper_entry ( made, base, array, index );

	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, rtti_helper_descriptor ( made, base, entry ), target ), check, next );
	ir_block_enter ( made, check );
	ir_branch ( made, ir_add ( made, ir_op::EQ, ir_type::B, rtti_helper_hidden ( made, entry ), ir_constant ( made, ir_type::I32, 0 ) ), hit, next );
	ir_block_enter ( made, next );
	ir_store ( made, counter, ir_add ( made, ir_op::ADD, ir_type::I64, index, ir_constant ( made, ir_type::I64, 1 ) ) );
	ir_jump ( made, head );
	ir_block_enter ( made, hit );
	ir_return ( made, rtti_helper_address ( made, complete, entry ) );
	ir_block_enter ( made, fail );
	ir_return ( made, ir_constant ( made, ir_type::I64, 0 ) );

	return symbol;

}

int32_t code::rtti_helper_entry ( ir_function& made, int32_t base, int32_t array, int32_t index ) {

	int32_t at = ir_add ( made, ir_op::ADD, ir_type::I64, array, ir_add ( made, ir_op::MUL, ir_type::I64, index, ir_constant ( made, ir_type::I64, 4 ) ) );

	return ir_add ( made, ir_op::ADD, ir_type::I64, base, ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, at ) ) );

}

int32_t code::rtti_helper_descriptor ( ir_function& made, int32_t base, int32_t entry ) {

	return ir_add ( made, ir_op::ADD, ir_type::I64, base, ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, entry ) ) );

}

int32_t code::rtti_helper_hidden ( ir_function& made, int32_t entry ) {

	return ir_add ( made, ir_op::AND, ir_type::I32, ir_load ( made, ir_type::I32, ir_offset ( made, entry, RTTI_BASE_ATTRIBUTES ) ), ir_constant ( made, ir_type::I32, RTTI_PRIVATE_PATH | RTTI_AMBIGUOUS ) );

}

int32_t code::rtti_helper_address ( ir_function& made, int32_t complete, int32_t entry ) {

	int32_t member = ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, entry, RTTI_BASE_MEMBER ) ) );
	int32_t vbptr = ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, entry, RTTI_BASE_VBPTR ) ) );
	int32_t vbtable = ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_offset ( made, entry, RTTI_BASE_VBTABLE ) ) );
	int32_t plain = ir_block_add ( made );
	int32_t through = ir_block_add ( made );
	int32_t done = ir_block_add ( made );
	int32_t zero = ir_constant ( made, ir_type::I64, 0 );

	ir_branch ( made, ir_add ( made, ir_op::LT_S, ir_type::B, vbptr, zero ), plain, through );
	ir_block_enter ( made, plain );

	int32_t direct = ir_add ( made, ir_op::ADD, ir_type::I64, complete, member );

	ir_jump ( made, done );
	ir_block_enter ( made, through );

	int32_t pointer = ir_add ( made, ir_op::ADD, ir_type::I64, complete, vbptr );
	int32_t shift = ir_add ( made, ir_op::EXTEND_S, ir_type::I64, ir_load ( made, ir_type::I32, ir_add ( made, ir_op::ADD, ir_type::I64, ir_load ( made, ir_type::I64, pointer ), vbtable ) ) );
	int32_t moved = ir_add ( made, ir_op::ADD, ir_type::I64, ir_add ( made, ir_op::ADD, ir_type::I64, pointer, shift ), member );

	ir_jump ( made, done );
	ir_block_enter ( made, done );

	int32_t joined = ir_phi ( made, ir_type::I64 );

	ir_phi_add ( made, joined, plain, direct );
	ir_phi_add ( made, joined, through, moved );

	return joined;

}

int32_t code::rtti_type_info ( translation& t, int32_t place ) {

	int32_t space = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, "std" ) );
	int32_t found = -1;

	if ( space >= 0 && t.symbols [ space ].kind == symbol_kind::NAMESPACE )
		found = scopes_find_here ( t, t.symbols [ space ].entity, names_intern ( t.names, "type_info" ) );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE || !types_is_record ( t.types, t.symbols [ found ].type ) ) {

		read_problem ( t, place, "typeid needs std::type_info; include <typeinfo>" );

		return 0;

	}

	return t.symbols [ found ].type;

}

code::operand code::rtti_typeid ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	int32_t info = rtti_type_info ( t, place );
	int32_t type = 0;
	int32_t address = -1;
	bool angle = t.in_angle;

	t.in_angle = false;

	int32_t start = t.at;

	type = declarations_try_type ( t );

	if ( type == 0 || !read_mark ( t, ")" ) ) {

		t.at = start;

		operand value = expressions_parse ( t );

		if ( expressions_is_bad ( value ) ) {

			t.in_angle = angle;

			return value;

		}

		if ( value.kind == operand_kind::OVERLOADS && value.symbol >= 0 ) {

			value = calls_only ( t, value );

			if ( expressions_is_bad ( value ) || value.kind == operand_kind::OVERLOADS ) {

				t.in_angle = angle;

				return expressions_bad ( );

			}

			value.type = types_at ( t.types, value.type ).base;

		}

		type = types_unqualified ( t.types, types_referred ( t.types, value.type ) );

		if ( types_is_record ( t.types, type ) && rtti_polymorphic ( t, types_at ( t.types, type ).entity ) && value.kind == operand_kind::ADDRESS && lower_live ( t ) ) {

			int32_t record_index = types_at ( t.types, type ).entity;
			int32_t yes = lower_block ( t );
			int32_t no = lower_block ( t );

			int32_t zero = lower_constant ( t, ir_type::I64, 0 );

			lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, value.value, zero ), yes, no );
			lower_enter ( t, no );
			rtti_refuse ( t, SUPPORT_BAD_TYPEID, zero, zero );
			lower_jump ( t, yes );
			lower_enter ( t, yes );
			address = rtti_dynamic_descriptor ( t, rtti_vfptr_address ( t, value.value, record_index ) );

		}

	}

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) || info == 0 || type == 0 )
		return expressions_bad ( );

	if ( types_is_record ( t.types, types_unqualified ( t.types, types_referred ( t.types, type ) ) ) && !scopes_complete ( t, types_unqualified ( t.types, types_referred ( t.types, type ) ), place ) )
		return expressions_bad ( );

	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_qualified ( t.types, info, TYPES_CONST );
	made.place = place;

	if ( address >= 0 ) {

		made.value = address;

		return made;

	}

	int32_t descriptor = rtti_descriptor ( t, type );

	made.value = lower_live ( t ) ? lower_symbol ( t, descriptor ) : -1;
	made.global = descriptor;
	made.number = 0;

	return made;

}

code::operand code::rtti_dynamic_cast ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "<" ) )
		return expressions_bad ( );

	bool angle = t.in_angle;

	t.in_angle = true;

	int32_t target = declarations_type_id ( t );

	t.in_angle = angle;

	if ( target == 0 || !templates_close ( t ) || !read_expect ( t, "(" ) )
		return expressions_bad ( );

	t.in_angle = false;

	operand value = expressions_parse ( t );

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) || expressions_is_bad ( value ) )
		return expressions_bad ( );

	const type_entry wanted = types_at ( t.types, target );
	bool reference = wanted.kind == type_kind::REFERENCE || wanted.kind == type_kind::RVALUE;
	int32_t pointee = wanted.kind == type_kind::POINTER || reference ? types_unqualified ( t.types, wanted.base ) : 0;
	bool to_void = wanted.kind == type_kind::POINTER && types_kind ( t.types, pointee ) == type_kind::VOID;

	if ( pointee == 0 || ( !to_void && !types_is_record ( t.types, pointee ) ) ) {

		read_problem ( t, place, "dynamic_cast goes to a pointer or reference to a class, or to void*" );

		return expressions_bad ( );

	}

	int32_t source = 0;
	int32_t address = -1;

	if ( reference ) {

		operand object = convert_address ( t, value );

		source = types_unqualified ( t.types, types_referred ( t.types, value.type ) );
		address = object.value;

	} else {

		operand pointer = convert_value ( t, value );

		if ( !types_is_pointer ( t.types, pointer.type ) ) {

			read_problem ( t, place, "dynamic_cast to a pointer needs a pointer" );

			return expressions_bad ( );

		}

		source = types_unqualified ( t.types, types_at ( t.types, pointer.type ).base );
		address = convert_materialize ( t, pointer );

	}

	if ( !types_is_record ( t.types, source ) || !scopes_complete ( t, source, place ) || ( !to_void && !scopes_complete ( t, pointee, place ) ) ) {

		if ( !types_is_record ( t.types, source ) )
			read_problem ( t, place, "dynamic_cast needs a class on the other side" );

		return expressions_bad ( );

	}

	int32_t from = types_at ( t.types, source ).entity;
	operand made;

	made.kind = reference ? operand_kind::ADDRESS : operand_kind::VALUE;
	made.lvalue = reference;
	made.type = reference ? types_qualified ( t.types, pointee, types_at ( t.types, wanted.base ).qualifiers ) : target;
	made.place = place;

	if ( !to_void && ( from == types_at ( t.types, pointee ).entity || scopes_is_base ( t, from, types_at ( t.types, pointee ).entity ) ) ) {

		made.value = reference ? convert_base_address ( t, address, source, pointee ) : convert_null_safe ( t, address, source, pointee );

		return made;

	}

	if ( !rtti_polymorphic ( t, from ) ) {

		read_problem ( t, place, "dynamic_cast down or across needs a class with virtual functions" );

		return expressions_bad ( );

	}

	if ( !lower_live ( t ) )
		return made;

	int32_t yes = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t zero = lower_constant ( t, ir_type::I64, 0 );
	int32_t start = lower_here ( t );

	if ( reference )
		lower_jump ( t, yes );
	else
		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, address, zero ), yes, done );

	lower_enter ( t, yes );

	int32_t vfptr = rtti_vfptr_address ( t, address, from );
	int32_t result = -1;

	if ( to_void ) {

		result = rtti_complete_object ( t, vfptr );

	} else if ( t.module.system == os::system_kind::LINUX ) {

		result = system_rtti_cast ( t, address, source, pointee );

	} else {

		int32_t values [ 4 ] = { vfptr, lower_symbol ( t, rtti_descriptor ( t, pointee ) ), address, lower_symbol ( t, rtti_descriptor ( t, source ) ) };

		result = lower_call ( t, ir_type::I64, -1, rtti_cast_helper ( t ), values, 4 );

	}

	if ( reference ) {

		int32_t failed = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, result, zero ), done, failed );
		lower_enter ( t, failed );
		rtti_refuse ( t, SUPPORT_BAD_CAST, vfptr, lower_symbol ( t, rtti_descriptor ( t, types_builtin ( type_kind::INT ) ) ) );
		lower_enter ( t, done );

		made.value = result;

		return made;

	}

	int32_t yes_end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, done );

	int32_t joined = lower_phi ( t, ir_type::I64 );

	lower_phi_add ( t, joined, start, zero );
	lower_phi_add ( t, joined, yes_end, result );

	made.value = joined;

	return made;

}