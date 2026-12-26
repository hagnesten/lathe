#include "code/compile/front/system_layout/placing/placing.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/tables/tables.h"
#include "code/compile/front/types/types.h"

int64_t code::placing_up ( int64_t value, int64_t align ) {

	return ( value + align - 1 ) / align * align;

}

void code::placing_record ( translation& t, int32_t record_index, const attribute_set& marks ) {

	placing_state state;
	stock::list < int32_t > seen;

	state.record = record_index;
	bases_collect ( t, record_index );
	placing_lead ( t, record_index );
	overriding_slots ( t, record_index );

	const record before = t.records [ record_index ];

	for ( int32_t i = 0; i < before.vbases.count ( ); i++ )
		t.records [ record_index ].vbase_offsets [ i ] = -1;

	placing_claims ( t, state, record_index, -1, 0, seen );

	if ( before.lead >= 0 && before.lead_virtual ) {

		placing_virtual ( t, state, before.lead, placing_base ( t, state, before.lead ) );

	} else if ( before.lead < 0 && before.vfptr != ENTITIES_NO_VFPTR ) {

		state.bits = PLACING_POINTER * 8;
		state.size = PLACING_POINTER;
		state.align = scopes_placed_align ( t.records [ record_index ], PLACING_POINTER, 1 );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t b = 0; b < before.bases.count ( ); b++ ) {

			if ( before.base_virtual [ b ] || ( b == before.primary ) != ( pass == 0 ) )
				continue;

			int64_t offset = placing_base ( t, state, before.bases [ b ] );

			t.records [ record_index ].base_offsets [ b ] = offset;
			placing_follow ( t, state, before.bases [ b ], -2 - b, 0, offset );

		}

	}

	overriding_order ( t, record_index );

	for ( int32_t index : before.placed )
		placing_field ( t, state, index );

	for ( int32_t index : before.aliases )
		t.fields [ index ].offset = t.fields [ t.fields [ index ].holder ].offset + t.fields [ t.fields [ index ].inner ].offset;

	record& made = t.records [ record_index ];

	made.empties = state.empties;
	made.own_empties = state.empties.count ( );
	made.nv_size = state.size;
	made.nv_align = state.align;
	placing_virtuals ( t, state, record_index );

	int32_t align = read_asked_align ( t, state.align, marks );
	record& whole = t.records [ record_index ];

	whole.empties = state.empties;
	whole.data_size = stock::max ( placing_up ( state.bits, 8 ) / 8, whole.nv_size );
	whole.size = placing_up ( stock::max < int64_t > ( state.size, 1 ), align );
	whole.align = align;
	whole.nv_align = stock::max ( whole.nv_align, marks.align );
	whole.complete = true;
	whole.defining = false;
	whole.leads_zero = scopes_empty ( t, record_index );
	whole.ends_zero = whole.leads_zero;
	whole.holds_offsets = scopes_holds_offsets ( t, record_index );

	if ( whole.leads_zero ) {

		whole.empties.push ( { record_index, 0 } );
		whole.own_empties = whole.empties.count ( );

	}

	if ( placing_plain ( t, whole.type ) ) {

		whole.nv_size = whole.size;
		whole.data_size = whole.size;

	}

	if ( whole.vfptr != ENTITIES_NO_VFPTR )
		placing_tables ( t, record_index );

}

void code::placing_tables ( translation& t, int32_t record_index ) {

	table_group group;
	stock::list < pointer_entry > pointers;
	record& made = t.records [ record_index ];

	tables_build ( t, record_index, { record_index, 0 }, group );
	tables_pointers ( t, { record_index, 0 }, record_index, false, pointers );

	for ( const table_point& one : group.tables ) {

		table_place& place = made.tables.emplace ( );

		place.offset = one.part.offset;
		place.point = one.offset;
		place.pointer = one.part.record == record_index ? pointers.empty ( ) ? -1 : 0 : tables_pointer_at ( pointers, one.part, record_index, false );

		if ( place.pointer < 0 )
			continue;

		place.vbase = pointers [ place.pointer ].vbase;
		place.inner = pointers [ place.pointer ].inner;

	}

	for ( const table_point& one : group.points ) {

		int32_t pointer = one.part.record != record_index && made.vbases.has ( one.part.record ) ? tables_pointer_at ( pointers, one.part, record_index, false ) : -1;
		bool known = pointer < 0;

		for ( const table_place& before : made.tables )
			known = known || before.pointer == pointer;

		if ( known )
			continue;

		table_place& place = made.tables.emplace ( );

		place.offset = one.part.offset;
		place.point = one.offset;
		place.pointer = pointer;
		place.vbase = pointers [ pointer ].vbase;
		place.inner = pointers [ pointer ].inner;
		place.twin = true;

	}

	for ( const table_item& item : group.items )
		made.abstract = made.abstract || ( item.kind == table_item_kind::CALL && ( t.functions [ item.chosen.function ].flags & FUNCTION_PURE ) != 0 );

	if ( group.tied < 0 )
		return;

	stock::writer said;

	said.add ( "two bases override " ).add ( names_letters ( t.names, t.functions [ group.tied ].name ) ).add ( ", so this class has to override it too" );
	read_problem ( t, made.place, said );

}

void code::placing_lead ( translation& t, int32_t record_index ) {

	record& made = t.records [ record_index ];

	made.lead = -1;
	made.lead_virtual = false;
	made.primary = -1;

	for ( int32_t b = 0; b < made.bases.count ( ); b++ ) {

		if ( made.base_virtual [ b ] || t.records [ made.bases [ b ] ].vfptr == ENTITIES_NO_VFPTR )
			continue;

		made.lead = made.bases [ b ];
		made.primary = b;

		return;

	}

	stock::list < int32_t > led;
	int32_t first = -1;

	for ( int32_t base : made.bases )
		placing_leads ( t, base, led );

	int32_t found = placing_nearest ( t, record_index, led, first );

	made.lead = found >= 0 ? found : first;
	made.lead_virtual = made.lead >= 0;

}

void code::placing_leads ( const translation& t, int32_t record_index, stock::list < int32_t >& out ) {

	const record& one = t.records [ record_index ];

	if ( one.lead_virtual && !out.has ( one.lead ) )
		out.push ( one.lead );

	for ( int32_t base : one.bases )
		placing_leads ( t, base, out );

}

bool code::placing_nearly_empty ( const translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];

	if ( one.vfptr == ENTITIES_NO_VFPTR || one.is_union )
		return false;

	for ( int32_t index : one.placed )
		if ( !t.fields [ index ].is_bits || t.fields [ index ].bits.count > 0 )
			return false;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( !one.base_virtual [ b ] && !scopes_empty ( t, one.bases [ b ] ) && !placing_nearly_empty ( t, one.bases [ b ] ) )
			return false;

	return one.nv_size == PLACING_POINTER;

}

int32_t code::placing_nearest ( const translation& t, int32_t record_index, const stock::list < int32_t >& led, int32_t& first ) {

	const record& one = t.records [ record_index ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];

		if ( one.base_virtual [ b ] && placing_nearly_empty ( t, base ) ) {

			if ( !led.has ( base ) )
				return base;

			if ( first < 0 )
				first = base;

		}

		int32_t found = placing_nearest ( t, base, led, first );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

void code::placing_claims ( const translation& t, placing_state& state, int32_t holder, int32_t root, int64_t offset, stock::list < int32_t >& seen ) {

	const record& one = t.records [ holder ];

	if ( one.lead_virtual ) {

		bool taken = false;

		for ( const placing_claim& before : state.claims )
			taken = taken || before.vbase == one.lead;

		if ( !taken )
			state.claims.push ( { one.lead, holder, root, offset } );

	}

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];

		if ( !one.base_virtual [ b ] ) {

			placing_claims ( t, state, base, holder == state.record ? -2 - b : root, holder == state.record ? 0 : offset + one.base_offsets [ b ], seen );

			continue;

		}

		if ( seen.has ( base ) )
			continue;

		seen.push ( base );
		placing_claims ( t, state, base, base, 0, seen );

	}

}

void code::placing_follow ( translation& t, placing_state& state, int32_t holder, int32_t root, int64_t inner, int64_t offset ) {

	const record one = t.records [ holder ];

	for ( const placing_claim& claim : state.claims )
		if ( one.lead_virtual && claim.vbase == one.lead && claim.holder == holder && claim.root == root && claim.offset == inner && !state.placed.has ( one.lead ) )
			placing_virtual ( t, state, one.lead, offset );

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( !one.base_virtual [ b ] )
			placing_follow ( t, state, one.bases [ b ], root, inner + one.base_offsets [ b ], offset + one.base_offsets [ b ] );

}

int64_t code::placing_base ( translation& t, placing_state& state, int32_t base ) {

	const record one = t.records [ base ];
	int32_t align = scopes_placed_align ( t.records [ state.record ], one.nv_align, one.required );
	bool empty = scopes_empty ( t, base );
	stock::list < empty_part > parts;
	int64_t data = placing_up ( state.bits, 8 ) / 8;
	int64_t offset = empty ? 0 : placing_up ( data, align );

	placing_parts ( t, one.type, true, parts );

	if ( empty && !placing_fits ( state, parts, 0 ) )
		offset = placing_up ( data, align );

	while ( !placing_fits ( state, parts, offset ) )
		offset += align;

	placing_keep ( state, parts, offset );
	state.align = stock::max ( state.align, align );
	state.size = stock::max ( state.size, offset + ( empty ? one.size : one.nv_size ) );

	if ( !empty )
		state.bits = ( offset + one.nv_size ) * 8;

	return offset;

}

void code::placing_virtual ( translation& t, placing_state& state, int32_t base, int64_t offset ) {

	int32_t at = t.records [ state.record ].vbases.find ( base );

	t.records [ state.record ].vbase_offsets [ at ] = offset;
	state.placed.push ( base );
	placing_follow ( t, state, base, base, 0, offset );

}

void code::placing_virtuals ( translation& t, placing_state& state, int32_t record_index ) {

	const record one = t.records [ record_index ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];
		bool claimed = false;

		for ( const placing_claim& claim : state.claims )
			claimed = claimed || claim.vbase == base;

		if ( one.base_virtual [ b ] && !claimed && !state.placed.has ( base ) )
			placing_virtual ( t, state, base, placing_base ( t, state, base ) );

		placing_virtuals ( t, state, base );

	}

}

void code::placing_field ( translation& t, placing_state& state, int32_t field_index ) {

	const field one = t.fields [ field_index ];
	int64_t size = types_is_reference ( t.types, one.type ) ? PLACING_POINTER : scopes_size ( t, one.type );
	const type_entry shape = types_at ( t.types, types_unqualified ( t.types, one.type ) );
	bool is_union = t.records [ state.record ].is_union;

	if ( size < 0 ) {

		read_problem ( t, one.place, "a field needs a complete type" );

		return;

	}

	if ( one.is_bits ) {

		placing_bits ( t, state, field_index );

		return;

	}

	int32_t align = scopes_placed_align ( t.records [ state.record ], scopes_field_align ( t, one ), one.required );
	bool overlaps = one.overlaps && shape.kind == type_kind::RECORD;
	bool empty = overlaps && scopes_empty ( t, shape.entity );
	int64_t data = is_union ? 0 : placing_up ( state.bits, 8 ) / 8;
	int64_t offset = empty ? 0 : placing_up ( data, align );
	stock::list < empty_part > parts;

	placing_parts ( t, one.type, false, parts );

	if ( empty && !placing_fits ( state, parts, 0 ) )
		offset = placing_up ( data, align );

	while ( !is_union && !placing_fits ( state, parts, offset ) )
		offset += align;

	placing_keep ( state, parts, offset );
	t.fields [ field_index ].offset = offset;
	state.align = stock::max ( state.align, align );

	if ( offset + size > UNIT_MOST_OBJECT ) {

		read_problem ( t, one.place, "this type is too large" );

		return;

	}

	state.size = stock::max ( state.size, offset + size );

	if ( !empty )
		state.bits = stock::max ( state.bits, ( offset + ( overlaps ? t.records [ shape.entity ].data_size : size ) ) * 8 );

}

void code::placing_bits ( translation& t, placing_state& state, int32_t field_index ) {

	const field one = t.fields [ field_index ];
	int64_t whole = scopes_size ( t, one.type ) * 8;
	int32_t align = scopes_placed_align ( t.records [ state.record ], scopes_field_align ( t, one ), one.required );
	int32_t width = one.bits.count;
	int64_t at = t.records [ state.record ].is_union ? 0 : state.bits;

	if ( width == 0 || one.required > 1 || at % ( align * 8 ) + width > whole )
		at = placing_up ( at, align * 8 );

	if ( one.name >= 0 )
		state.align = stock::max ( state.align, align );

	state.bits = stock::max ( state.bits, at + width );
	state.size = stock::max ( state.size, placing_up ( state.bits, 8 ) / 8 );

	field& made = t.fields [ field_index ];

	made.bits.bytes = 1;

	while ( width > 0 && made.bits.bytes <= PLACING_POINTER && at / ( made.bits.bytes * 8 ) != ( at + width - 1 ) / ( made.bits.bytes * 8 ) )
		made.bits.bytes *= 2;

	made.offset = at / ( made.bits.bytes * 8 ) * made.bits.bytes;

	if ( made.bits.bytes > PLACING_POINTER ) {

		made.offset = at / 8;
		made.bits.bytes = PLACING_POINTER;

	}

	made.bits.first = static_cast < int32_t > ( at - made.offset * 8 );

	if ( made.bits.first + width > PLACING_POINTER * 8 )
		read_problem ( t, one.place, "a packed bit-field cannot lie across more than eight bytes yet" );

}

void code::placing_parts ( translation& t, int32_t type, bool part, stock::list < empty_part >& out ) {

	int32_t element = types_unqualified ( t.types, type );
	int64_t count = 1;

	for ( ; types_kind ( t.types, element ) == type_kind::ARRAY; element = types_unqualified ( t.types, types_at ( t.types, element ).base ) )
		count *= types_at ( t.types, element ).length;

	if ( types_kind ( t.types, element ) != type_kind::RECORD )
		return;

	const record& holder = t.records [ types_at ( t.types, element ).entity ];

	for ( int64_t k = 0; k < count && k < PLACING_MOST_ELEMENTS; k++ )
		for ( int32_t i = 0; i < ( part ? holder.own_empties : holder.empties.count ( ) ); i++ )
			out.push ( { holder.empties [ i ].record, k * holder.size + holder.empties [ i ].offset } );

}

bool code::placing_fits ( const placing_state& state, const stock::list < empty_part >& parts, int64_t offset ) {

	for ( const empty_part& one : parts )
		for ( const empty_part& other : state.empties )
			if ( one.record == other.record && one.offset + offset == other.offset )
				return false;

	return true;

}

void code::placing_keep ( placing_state& state, const stock::list < empty_part >& parts, int64_t offset ) {

	for ( const empty_part& one : parts )
		state.empties.push ( { one.record, one.offset + offset } );

}

bool code::placing_plain ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return placing_plain ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return !types_is_reference ( t.types, type );

	const record& holder = t.records [ one.entity ];

	if ( holder.vfptr != ENTITIES_NO_VFPTR || !holder.bases.empty ( ) || holder.provided_constructor || holder.user_destructor || holder.user_copy || holder.user_assign || holder.is_lambda )
		return false;

	for ( int32_t index : holder.placed )
		if ( t.fields [ index ].access != ENTITIES_PUBLIC || t.fields [ index ].init_first >= 0 || !placing_plain ( t, t.fields [ index ].type ) )
			return false;

	return true;

}