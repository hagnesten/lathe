#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/templates/templates.h"
#include "stock/memory/bytes/bytes.h"

code::member_shape code::member_pointers_shape ( const translation& t, int32_t type ) {

	int32_t walk = types_at ( t.types, types_at ( t.types, type ).entity ).entity;

	if ( t.module.system == os::system_kind::LINUX )
		return member_shape::SEVERAL;

	if ( walk < 0 || walk >= t.records.count ( ) || !( t.records [ walk ].complete || t.records [ walk ].defining ) )
		return member_shape::UNKNOWN;

	if ( !t.records [ walk ].vbases.empty ( ) )
		return member_shape::SHARED;

	while ( !t.records [ walk ].bases.empty ( ) ) {

		int32_t base = t.records [ walk ].bases [ 0 ];

		if ( t.records [ walk ].bases.count ( ) > 1 || ( t.records [ walk ].vfptr != ENTITIES_NO_VFPTR && t.records [ base ].vfptr == ENTITIES_NO_VFPTR ) )
			return member_shape::SEVERAL;

		walk = base;

	}

	return member_shape::SINGLE;

}

bool code::member_pointers_calls ( const translation& t, int32_t type ) {

	return types_kind ( t.types, types_at ( t.types, type ).base ) == type_kind::FUNCTION;

}

bool code::member_pointers_known ( translation& t, int32_t type, int32_t place ) {

	int32_t holder = types_at ( t.types, type ).entity;

	instances_finish ( t, holder );

	if ( member_pointers_shape ( t, type ) != member_shape::UNKNOWN )
		return true;

	stock::writer message;

	message.add ( "a pointer to a member of " );
	scopes_write_type ( t, holder, message );
	message.add ( " needs the class defined first" );
	read_problem ( t, place, message );

	return false;

}

code::ir_type code::member_pointers_ir ( const translation& t, int32_t type ) {

	member_shape shape = member_pointers_shape ( t, type );

	if ( member_pointers_calls ( t, type ) )
		return shape == member_shape::SINGLE ? ir_type::I64 : ir_type::I128;

	return shape == member_shape::SHARED ? ir_type::I64 : member_pointers_width ( t );

}

int64_t code::member_pointers_table_start ( const translation& t, int32_t record_index ) {

	int64_t offset = 0;

	for ( int32_t walk = record_index; t.records [ walk ].vbptr_base >= 0; ) {

		int32_t b = t.records [ walk ].vbptr_base;

		offset += t.records [ walk ].base_offsets [ b ];
		walk = t.records [ walk ].bases [ b ];

	}

	return offset;

}

int64_t code::member_pointers_pack ( const translation& t, int64_t adjust, int64_t table ) {

	if ( t.module.system == os::system_kind::LINUX )
		return adjust;

	return static_cast < int64_t > ( static_cast < uint64_t > ( static_cast < uint32_t > ( adjust ) ) | static_cast < uint64_t > ( table ) << 32 );

}

int64_t code::member_pointers_adjust ( const translation& t, int64_t packed ) {

	return t.module.system == os::system_kind::LINUX ? packed : static_cast < int32_t > ( packed );

}

int64_t code::member_pointers_table ( const translation& t, int64_t packed ) {

	return t.module.system == os::system_kind::LINUX ? 0 : packed >> 32;

}

code::ir_type code::member_pointers_width ( const translation& t ) {

	return t.module.system == os::system_kind::LINUX ? ir_type::I64 : ir_type::I32;

}

bool code::member_pointers_doubled ( const translation& t ) {

	return t.module.system == os::system_kind::LINUX && t.module.processor == os::processor_kind::ARM64;

}

int64_t code::member_pointers_entry_word ( const translation& t, int32_t symbol ) {

	int32_t index = symbol < t.symbol_functions.count ( ) ? t.symbol_functions [ symbol ] : -1;

	if ( t.module.system != os::system_kind::LINUX || index < 0 || t.functions [ index ].made != function_made::VIRTUAL_ENTRY )
		return 0;

	return t.functions [ index ].adjust + 1;

}

int32_t code::member_pointers_aimed ( const translation& t, int32_t record_index, int64_t adjust, int64_t slot ) {

	const record& one = t.records [ record_index ];

	if ( adjust == 0 && slot < one.slots.count ( ) )
		return one.slots [ static_cast < int32_t > ( slot ) ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t found = one.base_virtual [ b ] || one.base_offsets [ b ] > adjust ? -1 : member_pointers_aimed ( t, one.bases [ b ], adjust - one.base_offsets [ b ], slot );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

void code::member_pointers_read ( translation& t, int32_t type, const uint8_t* bytes, int32_t symbol, int64_t& number, int32_t& global ) {

	int64_t size = scopes_size ( t, type );
	int64_t word = 0;

	number = 0;
	global = symbol;
	stock::bytes_copy ( &number, size == 16 ? bytes + 8 : bytes, size == 16 ? 8 : size );

	if ( size == 4 )
		number = static_cast < int32_t > ( number );

	bool aims = member_pointers_doubled ( t ) && size == 16 && ( number & 1 ) != 0;

	if ( member_pointers_doubled ( t ) && size == 16 )
		number >>= 1;

	if ( symbol >= 0 || size != 16 || t.module.system != os::system_kind::LINUX )
		return;

	stock::bytes_copy ( &word, bytes, 8 );

	int32_t aimed = word == 0 && !aims ? -1 : member_pointers_aimed ( t, types_at ( t.types, types_at ( t.types, type ).entity ).entity, number, word / 8 );

	if ( aimed >= 0 )
		global = member_pointers_entry ( t, aimed, word / 8 );

}

void code::member_pointers_settle ( translation& t ) {

	for ( ir_symbol& one : t.module.symbols ) {

		for ( int32_t r = one.relocations.count ( ) - 1; r >= 0; r-- ) {

			int64_t word = member_pointers_entry_word ( t, one.relocations [ r ].symbol );

			if ( word == 0 )
				continue;

			uint8_t* bytes = one.bytes.data ( ) + one.relocations [ r ].offset;

			if ( member_pointers_doubled ( t ) ) {

				word--;
				bytes [ 8 ] |= 1;

			}

			stock::bytes_copy ( bytes, &word, 8 );
			one.relocations.remove ( r );

		}

	}

}

code::operand code::member_pointers_null ( const translation& t, int32_t type ) {

	int64_t offsets = member_pointers_shape ( t, type ) == member_shape::SHARED ? member_pointers_pack ( t, 0, -1 ) : -1;
	bool zero = member_pointers_calls ( t, type ) || ( t.module.system == os::system_kind::WINDOWS && member_pointers_shape ( t, type ) != member_shape::SHARED && rtti_polymorphic ( t, types_at ( t.types, types_at ( t.types, type ).entity ).entity ) );

	return convert_constant ( type, zero ? 0 : offsets );

}

bool code::member_pointers_null_zero ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return member_pointers_null_zero ( t, one.base );

	if ( one.kind == type_kind::RECORD )
		return one.entity < 0 || !t.records [ one.entity ].holds_offsets;

	return one.kind != type_kind::MEMBER || member_pointers_calls ( t, type );

}

void code::member_pointers_store_nulls ( translation& t, const init_place& at, int32_t type, int64_t size ) {

	const type_entry one = types_at ( t.types, type );

	if ( member_pointers_null_zero ( t, type ) )
		return;

	if ( one.kind == type_kind::ARRAY ) {

		member_pointers_store_nulls ( t, at, one.base, size );

		return;

	}

	int64_t step = scopes_size ( t, type );

	for ( int64_t offset = 0; offset < size; offset += step ) {

		init_place here = initialize_at ( at, offset );

		if ( one.kind == type_kind::MEMBER ) {

			operand null = member_pointers_null ( t, types_unqualified ( t.types, type ) );

			if ( at.symbol >= 0 )
				stock::bytes_copy ( t.module.symbols [ at.symbol ].bytes.data ( ) + here.offset, &null.number, step );
			else
				lower_store ( t, initialize_address ( t, here ), convert_materialize ( t, null ) );

			continue;

		}

		const record holder = t.records [ one.entity ];

		for ( int32_t b = 0; b < holder.bases.count ( ); b++ )
			if ( !holder.base_virtual [ b ] )
				member_pointers_store_nulls ( t, initialize_at ( here, holder.base_offsets [ b ] ), t.records [ holder.bases [ b ] ].type, t.records [ holder.bases [ b ] ].nv_size );

		for ( int32_t f = 0; f < holder.fields.count ( ) && ( f == 0 || !holder.is_union ); f++ ) {

			const field part = t.fields [ holder.fields [ f ] ];

			member_pointers_store_nulls ( t, initialize_at ( here, part.offset ), part.type, scopes_size ( t, part.type ) );

		}

	}

}

bool code::member_pointers_name ( translation& t, operand& out ) {

	const piece& first = read_peek ( t );
	int32_t start = t.at;

	if ( !read_mark ( t, "::" ) && !( first.kind == token_kind::NAME && first.name >= KEYWORD_FINAL && ( read_mark ( t, "::", 1 ) || read_mark ( t, "<", 1 ) ) ) )
		return false;

	resolved found;
	bool fine = qualify_parse ( t, found, true ) && found.qualified;
	bool more = read_mark ( t, "(" ) || read_mark ( t, "." ) || read_mark ( t, "->" ) || read_mark ( t, "[" ) || read_mark ( t, "++" ) || read_mark ( t, "--" ) || read_mark ( t, "{" );

	if ( fine && !more && found.kind == symbol_kind::FIELD ) {

		out = member_pointers_field ( t, t.symbols [ found.symbol ].entity, start );

		return true;

	}

	if ( fine && !more && ( found.kind == symbol_kind::FUNCTION || found.kind == symbol_kind::TEMPLATE ) && t.scopes [ t.symbols [ found.symbol ].scope ].kind == scope_kind::RECORD ) {

		out = expressions_resolved ( t, found );
		out.through = true;

		return true;

	}

	t.at = start;

	return false;

}

code::operand code::member_pointers_field ( translation& t, int32_t field_index, int32_t place ) {

	const field one = t.fields [ field_index ];
	int32_t type = types_member ( t.types, t.records [ one.record ].type, one.type );

	if ( one.is_bits || types_is_reference ( t.types, one.type ) ) {

		read_problem ( t, place, one.is_bits ? "a bit-field has no address" : "no pointer can point to a reference member" );

		return expressions_bad ( );

	}

	bool shared = member_pointers_shape ( t, type ) == member_shape::SHARED;
	operand made = convert_constant ( type, shared ? member_pointers_pack ( t, one.offset - member_pointers_table_start ( t, one.record ), 0 ) : one.offset );

	made.place = place;

	return made;

}

code::operand code::member_pointers_function ( translation& t, int32_t function_index, int32_t place ) {

	int32_t owner = t.functions [ function_index ].record;
	int32_t type = types_member ( t.types, t.records [ owner ].type, calls_type ( t, function_index ) );
	int32_t symbol = -1;
	int64_t adjust = 0;
	int64_t table = 0;

	if ( !member_pointers_known ( t, type, place ) )
		return expressions_bad ( );

	const record holder = t.records [ owner ];

	if ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) {

		int32_t slot = holder.slots.find ( function_index );

		adjust = slot >= 0 ? holder.vfptr : 0;

		for ( int32_t k = 0; slot < 0 && k < holder.table_offsets.count ( ); k++ ) {

			for ( int32_t e = holder.table_firsts [ k ]; e < scopes_table_end ( holder, k ); e++ )
				if ( holder.table_slots [ e ] == function_index )
					slot = e - holder.table_firsts [ k ];

			adjust = holder.table_offsets [ k ];
			table = holder.table_vbases [ k ] < 0 ? 0 : ( holder.vbtable_order.find ( holder.table_vbases [ k ] ) + 1 ) * BASES_ENTRY;

			if ( table != 0 )
				adjust -= bases_vbase_offset ( t, owner, holder.table_vbases [ k ] );

		}

		symbol = member_pointers_entry ( t, function_index, slot );

	} else {

		symbol = calls_symbol ( t, function_index );

	}

	if ( table == 0 && member_pointers_shape ( t, type ) == member_shape::SHARED )
		adjust -= member_pointers_table_start ( t, owner );

	operand made = convert_constant ( type, member_pointers_pack ( t, adjust, table ) );

	made.global = symbol;
	made.place = place;

	if ( !( t.functions [ function_index ].flags & FUNCTION_IMPORT ) || !lower_live ( t ) )
		return made;

	member_parts parts;

	parts.first = calls_imported ( t, symbol );
	parts.adjust = lower_constant ( t, ir_type::I32, adjust );
	parts.table = lower_constant ( t, ir_type::I32, table );
	made.value = member_pointers_join ( t, type, parts );
	made.kind = operand_kind::VALUE;
	made.global = -1;

	return made;

}

void code::member_pointers_entry_name ( translation& t, mangle_state& state, int32_t function_index, int64_t offset, stock::writer& out ) {

	out.add ( "??_9" );
	mangle_scope ( t, state, t.records [ t.functions [ function_index ].record ].members, out );
	out.add ( "$B" );
	mangle_number ( offset, out );
	out.add ( "AA" );

}

int32_t code::member_pointers_entry ( translation& t, int32_t function_index, int64_t slot ) {

	stock::writer name;
	stock::writer shown;
	mangle_state state;

	member_pointers_entry_name ( t, state, function_index, slot * 8, name );
	scopes_write_type ( t, t.records [ t.functions [ function_index ].record ].type, shown );
	shown.add ( "::(virtual " ).number ( slot ).letter ( ')' );

	return dynamic_thunk_add ( t, function_index, name, shown, function_made::VIRTUAL_ENTRY, slot * 8 );

}

void code::member_pointers_emit_entry ( translation& t, int32_t function_index ) {

	const type_entry shape = types_at ( t.types, t.functions [ function_index ].type );

	if ( shape.variadic ) {

		read_problem ( t, t.functions [ function_index ].place, "no pointer can point to a virtual function that takes ..." );

		return;

	}

	dynamic_forward ( t, function_index );

}

int32_t code::member_pointers_materialize ( translation& t, const operand& from ) {

	member_parts parts;

	if ( member_pointers_ir ( t, from.type ) != ir_type::I128 )
		return from.global >= 0 ? lower_symbol ( t, from.global ) : lower_constant ( t, member_pointers_ir ( t, from.type ), from.number );

	int64_t word = from.global >= 0 ? member_pointers_entry_word ( t, from.global ) : 0;

	bool doubled = member_pointers_doubled ( t );
	int64_t adjust = member_pointers_adjust ( t, from.number );

	parts.first = from.global >= 0 && word == 0 ? lower_symbol ( t, from.global ) : lower_constant ( t, ir_type::I64, doubled && word != 0 ? word - 1 : word );
	parts.adjust = lower_constant ( t, member_pointers_width ( t ), doubled ? adjust * 2 + ( word != 0 ? 1 : 0 ) : adjust );
	parts.table = lower_constant ( t, ir_type::I32, member_pointers_table ( t, from.number ) );

	return member_pointers_join ( t, from.type, parts );

}

code::member_parts code::member_pointers_split ( translation& t, const operand& from ) {

	member_parts parts;
	bool shared = member_pointers_shape ( t, from.type ) == member_shape::SHARED;
	int32_t value = convert_materialize ( t, from );

	if ( !member_pointers_calls ( t, from.type ) ) {

		parts.adjust = shared ? lower_add ( t, ir_op::TRUNCATE, ir_type::I32, value ) : value;
		parts.table = shared ? lower_add ( t, ir_op::TRUNCATE, ir_type::I32, lower_add ( t, ir_op::SHR_U, ir_type::I64, value, lower_constant ( t, ir_type::I64, 32 ) ) ) : -1;

		return parts;

	}

	if ( member_pointers_ir ( t, from.type ) == ir_type::I64 ) {

		parts.first = value;

		return parts;

	}

	int32_t slot = lower_slot ( t, 16, 16 );

	lower_store ( t, slot, value );
	parts.first = lower_load ( t, ir_type::I64, slot );
	parts.adjust = lower_load ( t, member_pointers_width ( t ), lower_offset ( t, slot, 8 ) );
	parts.table = shared ? lower_load ( t, ir_type::I32, lower_offset ( t, slot, 12 ) ) : -1;

	return parts;

}

int32_t code::member_pointers_join ( translation& t, int32_t type, const member_parts& parts ) {

	bool shared = member_pointers_shape ( t, type ) == member_shape::SHARED;

	if ( member_pointers_ir ( t, type ) == ir_type::I128 ) {

		int32_t slot = lower_slot ( t, 16, 16 );

		lower_store ( t, slot, parts.first );
		lower_store ( t, lower_offset ( t, slot, 8 ), parts.adjust );

		if ( t.module.system == os::system_kind::WINDOWS )
			lower_store ( t, lower_offset ( t, slot, 12 ), shared ? parts.table : lower_constant ( t, ir_type::I32, 0 ) );

		return lower_load ( t, ir_type::I128, slot );

	}

	if ( member_pointers_calls ( t, type ) )
		return parts.first;

	if ( !shared )
		return parts.adjust;

	int32_t low = lower_add ( t, ir_op::EXTEND_U, ir_type::I64, parts.adjust );
	int32_t high = lower_add ( t, ir_op::EXTEND_U, ir_type::I64, parts.table );

	return lower_add ( t, ir_op::OR, ir_type::I64, low, lower_add ( t, ir_op::SHL, ir_type::I64, high, lower_constant ( t, ir_type::I64, 32 ) ) );

}

int32_t code::member_pointers_holds ( translation& t, const operand& from ) {

	if ( member_pointers_calls ( t, from.type ) ) {

		member_parts parts = member_pointers_split ( t, from );
		int32_t held = parts.first;

		if ( member_pointers_doubled ( t ) )
			held = lower_add ( t, ir_op::OR, ir_type::I64, held, lower_add ( t, ir_op::AND, ir_type::I64, parts.adjust, lower_constant ( t, ir_type::I64, 1 ) ) );

		return lower_add ( t, ir_op::NE, ir_type::B, held, lower_constant ( t, ir_type::I64, 0 ) );

	}

	int32_t held = convert_materialize ( t, from );

	return lower_add ( t, ir_op::NE, ir_type::B, held, convert_materialize ( t, member_pointers_null ( t, from.type ) ) );

}

int32_t code::member_pointers_rank ( translation& t, int32_t from, int32_t to ) {

	const type_entry source = types_at ( t.types, from );
	const type_entry target = types_at ( t.types, to );
	bool same = source.base == target.base || types_throwing ( t.types, source.base ) == target.base || convert_only_qualifies ( t, source.base, target.base );
	int64_t offset = 0;

	if ( !same )
		return CONVERT_NONE;

	if ( source.entity == target.entity )
		return CONVERT_EXACT;

	return convert_base_offset ( t, target.entity, source.entity, false, offset ) && !convert_virtual_path ( t, target.entity, source.entity ) ? CONVERT_STANDARD : CONVERT_NONE;

}

code::operand code::member_pointers_convert ( translation& t, const operand& from, int32_t to, bool cast, int32_t place ) {

	int32_t source = types_at ( t.types, from.type ).entity;
	int32_t target = types_at ( t.types, to ).entity;
	int64_t offset = 0;
	operand made = from;

	if ( !member_pointers_known ( t, from.type, place ) || !member_pointers_known ( t, to, place ) )
		return expressions_bad ( );

	bool related = convert_base_offset ( t, target, source, cast, offset );

	if ( related && ( convert_virtual_path ( t, target, source ) || convert_virtual_path ( t, source, target ) ) ) {

		read_problem ( t, place, "a pointer to a member cannot be converted across a virtual base" );

		return expressions_bad ( );

	}

	bool calls = member_pointers_calls ( t, from.type );
	bool from_shared = member_pointers_shape ( t, from.type ) == member_shape::SHARED;
	bool to_shared = member_pointers_shape ( t, to ) == member_shape::SHARED;

	if ( related && from_shared )
		offset += member_pointers_table_start ( t, types_at ( t.types, source ).entity );

	if ( related && to_shared )
		offset -= member_pointers_table_start ( t, types_at ( t.types, target ).entity );

	made.type = to;

	if ( source == target || ( member_pointers_ir ( t, from.type ) == member_pointers_ir ( t, to ) && offset == 0 && !from_shared ) )
		return made;

	if ( from.kind == operand_kind::CONSTANT && from.global < 0 && from.number == member_pointers_null ( t, from.type ).number )
		return member_pointers_null ( t, to );

	if ( from.kind == operand_kind::CONSTANT && ( !from_shared || member_pointers_table ( t, from.number ) == 0 ) ) {

		int64_t adjust = member_pointers_adjust ( t, from.number ) + offset;

		made.number = calls || to_shared ? member_pointers_pack ( t, adjust, 0 ) : adjust;

		return made;

	}

	member_parts parts = member_pointers_split ( t, from );
	ir_type width = member_pointers_width ( t );
	int32_t zero = lower_constant ( t, width, 0 );
	int32_t adjust = parts.adjust >= 0 ? parts.adjust : zero;
	int32_t moved = lower_add ( t, ir_op::ADD, width, adjust, lower_constant ( t, width, calls && member_pointers_doubled ( t ) ? offset * 2 : offset ) );

	parts.adjust = from_shared ? lower_add ( t, ir_op::SELECT, ir_type::I32, lower_add ( t, ir_op::EQ, ir_type::B, parts.table, zero ), moved, adjust ) : moved;
	parts.table = from_shared ? member_pointers_table_moved ( t, parts.table, types_at ( t.types, source ).entity, types_at ( t.types, target ).entity ) : zero;
	made.kind = operand_kind::VALUE;
	made.global = -1;
	made.value = member_pointers_join ( t, to, parts );

	if ( !calls )
		made.value = lower_add ( t, ir_op::SELECT, member_pointers_ir ( t, to ), member_pointers_holds ( t, from ), made.value, convert_materialize ( t, member_pointers_null ( t, to ) ) );

	return made;

}

int32_t code::member_pointers_table_moved ( translation& t, int32_t table, int32_t from, int32_t to ) {

	const stock::list < int32_t > before = t.records [ from ].vbtable_order;
	int32_t made = table;

	for ( int32_t i = 0; i < before.count ( ); i++ ) {

		int32_t now = t.records [ to ].vbtable_order.find ( before [ i ] );

		if ( now < 0 || now == i )
			continue;

		int32_t held = lower_add ( t, ir_op::EQ, ir_type::B, table, lower_constant ( t, ir_type::I32, ( i + 1 ) * BASES_ENTRY ) );

		made = lower_add ( t, ir_op::SELECT, ir_type::I32, held, lower_constant ( t, ir_type::I32, ( now + 1 ) * BASES_ENTRY ), made );

	}

	return made;

}

code::operand code::member_pointers_compare ( translation& t, bool equal, const operand& given_left, const operand& given_right, int32_t place ) {

	bool left_leads = types_is_member ( t.types, given_left.type ) && ( !types_is_member ( t.types, given_right.type ) || member_pointers_rank ( t, given_right.type, given_left.type ) != CONVERT_NONE );
	int32_t type = types_unqualified ( t.types, left_leads ? given_left.type : given_right.type );
	operand left = convert_to ( t, given_left, type, place, false );
	operand right = convert_to ( t, given_right, type, place, false );

	if ( expressions_is_bad ( left ) || expressions_is_bad ( right ) )
		return expressions_bad ( );

	bool constant = left.kind == operand_kind::CONSTANT && right.kind == operand_kind::CONSTANT;
	int64_t left_word = constant && left.global >= 0 ? member_pointers_entry_word ( t, left.global ) : 0;
	bool same = left.global == right.global || ( left_word != 0 && right.global >= 0 && left_word == member_pointers_entry_word ( t, right.global ) );

	if ( constant )
		return convert_bool ( ( same && ( left.number == right.number || ( member_pointers_calls ( t, type ) && left.global < 0 ) ) ) == equal );

	int32_t value = -1;

	if ( member_pointers_ir ( t, type ) != ir_type::I128 ) {

		int32_t held = convert_materialize ( t, left );

		value = lower_add ( t, ir_op::EQ, ir_type::B, held, convert_materialize ( t, right ) );

	} else {

		member_parts a = member_pointers_split ( t, left );
		member_parts b = member_pointers_split ( t, right );
		int32_t rest = lower_add ( t, ir_op::EQ, ir_type::B, a.adjust, b.adjust );

		if ( a.table >= 0 )
			rest = lower_add ( t, ir_op::AND, ir_type::B, rest, lower_add ( t, ir_op::EQ, ir_type::B, a.table, b.table ) );

		int32_t empty = a.first;

		if ( member_pointers_doubled ( t ) )
			empty = lower_add ( t, ir_op::OR, ir_type::I64, empty, lower_add ( t, ir_op::AND, ir_type::I64, lower_add ( t, ir_op::OR, ir_type::I64, a.adjust, b.adjust ), lower_constant ( t, ir_type::I64, 1 ) ) );

		rest = lower_add ( t, ir_op::OR, ir_type::B, rest, lower_add ( t, ir_op::EQ, ir_type::B, empty, lower_constant ( t, ir_type::I64, 0 ) ) );
		value = lower_add ( t, ir_op::AND, ir_type::B, lower_add ( t, ir_op::EQ, ir_type::B, a.first, b.first ), rest );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;
	made.value = equal ? value : lower_add ( t, ir_op::EQ, ir_type::B, value, lower_constant ( t, ir_type::B, 0 ) );

	return made;

}

code::operand code::member_pointers_apply ( translation& t, const operand& given, const operand& member, bool arrow, int32_t place ) {

	operand object = arrow ? expressions_dereference ( t, convert_value ( t, given ), place ) : given;
	operand pointer = convert_value ( t, member );

	if ( expressions_is_bad ( object ) || expressions_is_bad ( pointer ) )
		return expressions_bad ( );

	if ( object.kind == operand_kind::VALUE && types_is_record ( t.types, object.type ) )
		object = convert_address ( t, object );

	int32_t holder = types_unqualified ( t.types, object.type );
	const type_entry shape = types_at ( t.types, pointer.type );
	int64_t offset = 0;

	if ( shape.kind != type_kind::MEMBER || object.kind != operand_kind::ADDRESS || !types_is_record ( t.types, holder ) || ( holder != shape.entity && !convert_base_offset ( t, holder, shape.entity, false, offset ) ) ) {

		stock::writer message;

		message.add ( arrow ? "->* needs a pointer to an object and a pointer to one of its members, not " : ".* needs an object and a pointer to one of its members, not " );
		scopes_write_type ( t, arrow ? given.type : object.type, message );
		message.add ( " and " );
		scopes_write_type ( t, pointer.type, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( !member_pointers_known ( t, pointer.type, place ) )
		return expressions_bad ( );

	int32_t address = convert_base_address ( t, object.value, holder, shape.entity );
	operand made;

	made.place = place;
	made.lvalue = object.lvalue;

	if ( types_kind ( t.types, shape.base ) == type_kind::FUNCTION ) {

		member_parts parts = member_pointers_split ( t, pointer );

		int32_t marked = -1;

		if ( member_pointers_doubled ( t ) ) {

			marked = lower_add ( t, ir_op::AND, ir_type::I64, parts.adjust, lower_constant ( t, ir_type::I64, 1 ) );
			parts.adjust = lower_add ( t, ir_op::SHR_S, ir_type::I64, parts.adjust, lower_constant ( t, ir_type::I64, 1 ) );

		}

		made.kind = operand_kind::BOUND;
		made.type = shape.base;
		made.object = member_pointers_object ( t, address, shape.entity, parts );
		made.object_type = object.type;
		made.value = t.module.system == os::system_kind::LINUX ? member_pointers_called ( t, made.object, parts.first, marked ) : parts.first;

		return made;

	}

	made.kind = operand_kind::ADDRESS;
	made.type = types_qualified ( t.types, shape.base, types_at ( t.types, object.type ).qualifiers );
	made.value = member_pointers_object ( t, address, shape.entity, member_pointers_split ( t, pointer ) );

	return made;

}

int32_t code::member_pointers_called ( translation& t, int32_t object, int32_t first, int32_t marked ) {

	if ( !lower_live ( t ) )
		return first;

	int32_t start = lower_here ( t );
	int32_t look = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t one = lower_constant ( t, ir_type::I64, 1 );
	int32_t is_virtual = marked >= 0 ? marked : lower_add ( t, ir_op::AND, ir_type::I64, first, one );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, is_virtual, lower_constant ( t, ir_type::I64, 0 ) ), look, done );
	lower_enter ( t, look );

	int32_t entry = marked >= 0 ? first : lower_add ( t, ir_op::SUB, ir_type::I64, first, one );
	int32_t found = lower_load ( t, ir_type::I64, lower_add ( t, ir_op::ADD, ir_type::I64, lower_load ( t, ir_type::I64, object ), entry ) );

	lower_jump ( t, done );
	lower_enter ( t, done );

	int32_t called = lower_phi ( t, ir_type::I64 );

	lower_phi_add ( t, called, start, first );
	lower_phi_add ( t, called, look, found );

	return called;

}

int32_t code::member_pointers_object ( translation& t, int32_t address, int32_t holder, const member_parts& parts ) {

	int32_t start = address;

	if ( parts.table >= 0 ) {

		int32_t pointer = lower_offset ( t, address, t.records [ types_at ( t.types, holder ).entity ].vbptr );
		int32_t table = lower_load ( t, ir_type::I64, pointer );
		int32_t entry = lower_add ( t, ir_op::ADD, ir_type::I64, table, lower_add ( t, ir_op::EXTEND_S, ir_type::I64, parts.table ) );

		start = lower_add ( t, ir_op::ADD, ir_type::I64, pointer, lower_add ( t, ir_op::EXTEND_S, ir_type::I64, lower_load ( t, ir_type::I32, entry ) ) );

	}

	if ( parts.adjust < 0 )
		return start;

	int32_t adjust = member_pointers_width ( t ) == ir_type::I64 ? parts.adjust : lower_add ( t, ir_op::EXTEND_S, ir_type::I64, parts.adjust );

	return lower_add ( t, ir_op::ADD, ir_type::I64, start, adjust );

}

code::operand code::member_pointers_call ( translation& t, const operand& bound, stock::list < operand >& arguments, int32_t place ) {

	uint8_t held = types_qualifiers ( t.types, bound.object_type );
	uint8_t wanted = types_at ( t.types, bound.type ).qualifiers;

	if ( held & ~wanted ) {

		read_problem ( t, place, "this pointer points to a member function that may change the object, and the object is const" );

		return expressions_bad ( );

	}

	if ( ( wanted & TYPES_ON_LVALUE && !bound.lvalue && !( wanted & TYPES_CONST ) ) || ( wanted & TYPES_ON_TEMPORARY && bound.lvalue ) ) {

		read_problem ( t, place, bound.lvalue ? "this pointer points to a member function for temporaries only" : "this pointer points to a member function that needs a named object" );

		return expressions_bad ( );

	}

	return calls_through ( t, bound.type, bound.object, bound.value, arguments, place );

}