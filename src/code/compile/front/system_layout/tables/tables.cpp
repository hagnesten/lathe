#include "code/compile/front/system_layout/tables/tables.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::tables_build ( translation& t, int32_t record_index, const whole_layout& whole, table_group& out ) {

	stock::list < int32_t > seen;

	out.whole = whole;
	out.record = record_index;
	tables_one ( t, out, { record_index, whole.start }, false, false );
	tables_virtuals ( t, out, record_index, seen );

}

code::inside_part code::tables_lead ( const translation& t, const whole_layout& whole, const inside_part& part ) {

	const record& one = t.records [ part.record ];
	const record& all = t.records [ whole.record ];

	return { one.lead, one.lead_virtual ? all.vbase_offsets [ all.vbases.find ( one.lead ) ] : part.offset };

}

void code::tables_one ( translation& t, table_group& out, const inside_part& part, bool is_virtual, bool through ) {

	stock::list < table_number > numbers;
	stock::list < overrider > calls;

	tables_numbers ( t, out.whole, out.record, part, part.offset, is_virtual, numbers );
	tables_calls ( t, out.whole, part, calls );

	for ( int32_t i = numbers.count ( ) - 1; i >= 0; i-- ) {

		table_item& made = out.items.emplace ( );

		made.number = numbers [ i ].value;

	}

	out.items.emplace ( ).number = out.whole.start - part.offset;
	out.items.emplace ( ).kind = table_item_kind::INFO;

	int64_t point = static_cast < int64_t > ( out.items.count ( ) ) * TABLES_ENTRY;

	out.tables.push ( { part, point } );

	for ( inside_part walk = part; walk.record >= 0 && walk.offset == part.offset; walk = tables_lead ( t, out.whole, walk ) )
		out.points.push ( { walk, point } );

	for ( const overrider& slot : calls ) {

		bool tied = false;
		overrider chosen = overriding_final ( t, out.whole, out.record, slot, tied );
		table_item made;

		if ( tied )
			out.tied = slot.function;

		made.kind = table_item_kind::CALL;
		made.chosen = chosen;
		made.move = tables_move ( t, out, { slot.function, { slot.part.record, part.offset } }, chosen );
		out.items.push ( made );

		if ( ( t.functions [ slot.function ].flags & FUNCTION_DESTRUCTOR ) == 0 )
			continue;

		made.kind = table_item_kind::DELETE;
		out.items.push ( made );

	}

	tables_inside ( t, out, part, through );

}

void code::tables_inside ( translation& t, table_group& out, const inside_part& part, bool through ) {

	const record one = t.records [ part.record ];
	bool building = out.whole.record != out.record;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		const record& base = t.records [ one.bases [ b ] ];
		inside_part inner = { one.bases [ b ], part.offset + one.base_offsets [ b ] };

		if ( one.base_virtual [ b ] || base.vfptr == ENTITIES_NO_VFPTR || ( building && !through && base.vbases.empty ( ) ) )
			continue;

		if ( b == one.primary )
			tables_inside ( t, out, inner, through );
		else
			tables_one ( t, out, inner, false, through );

	}

}

void code::tables_virtuals ( translation& t, table_group& out, int32_t record_index, stock::list < int32_t >& seen ) {

	const record one = t.records [ record_index ];
	const record all = t.records [ out.whole.record ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];

		if ( one.base_virtual [ b ] && t.records [ base ].vfptr != ENTITIES_NO_VFPTR && !seen.has ( base ) ) {

			inside_part part = { base, all.vbase_offsets [ all.vbases.find ( base ) ] };

			seen.push ( base );

			if ( !tables_leads ( t, out, { out.record, out.whole.start }, part ) )
				tables_one ( t, out, part, true, true );

		}

		if ( !t.records [ base ].vbases.empty ( ) )
			tables_virtuals ( t, out, base, seen );

	}

}

bool code::tables_leads ( const translation& t, const table_group& group, const inside_part& at, const inside_part& part ) {

	const record& one = t.records [ at.record ];

	if ( one.lead_virtual && one.lead == part.record && at.offset == part.offset )
		return true;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( tables_leads ( t, group, { one.bases [ b ], overriding_base_offset ( t, group.whole, at, b ) }, part ) )
			return true;

	return false;

}

void code::tables_numbers ( translation& t, const whole_layout& whole, int32_t top, const inside_part& part, int64_t from, bool is_virtual, stock::list < table_number >& out ) {

	const record& one = t.records [ part.record ];

	if ( one.lead >= 0 )
		tables_numbers ( t, whole, top, tables_lead ( t, whole, part ), from, one.lead_virtual, out );

	tables_vbases ( t, whole, part.record, from, out );

	if ( is_virtual )
		tables_vcalls ( t, whole, top, part, from, out );

}

void code::tables_vbases ( const translation& t, const whole_layout& whole, int32_t record_index, int64_t from, stock::list < table_number >& out ) {

	const record& one = t.records [ record_index ];
	const record& all = t.records [ whole.record ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];
		bool known = false;

		for ( const table_number& before : out )
			known = known || before.vbase == base;

		if ( one.base_virtual [ b ] && !known )
			out.push ( { all.vbase_offsets [ all.vbases.find ( base ) ] - from, base, -1 } );

		tables_vbases ( t, whole, base, from, out );

	}

}

void code::tables_vcalls ( translation& t, const whole_layout& whole, int32_t top, const inside_part& part, int64_t from, stock::list < table_number >& out ) {

	const record one = t.records [ part.record ];

	if ( one.lead >= 0 && !one.lead_virtual )
		tables_vcalls ( t, whole, top, { one.lead, part.offset }, from, out );

	for ( int32_t own : one.virtuals ) {

		bool known = false;

		for ( const table_number& before : out )
			known = known || ( before.function >= 0 && overriding_same ( t, before.function, own ) );

		bool tied = false;

		if ( !known )
			out.push ( { overriding_final ( t, whole, top, { own, part }, tied ).part.offset - from, -1, own } );

	}

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( !one.base_virtual [ b ] && b != one.primary )
			tables_vcalls ( t, whole, top, { one.bases [ b ], part.offset + one.base_offsets [ b ] }, from, out );

}

void code::tables_calls ( translation& t, const whole_layout& whole, const inside_part& part, stock::list < overrider >& out ) {

	const record one = t.records [ part.record ];

	if ( one.lead >= 0 )
		tables_calls ( t, whole, tables_lead ( t, whole, part ), out );

	for ( int32_t own : one.virtuals ) {

		bool placed = false;

		for ( const overrider& before : out ) {

			returned_move moved;

			placed = placed || ( overriding_same ( t, before.function, own ) && overriding_returns ( t, own, before.function, moved ) && moved.vbase < 0 && moved.offset == 0 );

		}

		if ( !placed )
			out.push ( { own, part } );

	}

}

code::moved_call code::tables_move ( translation& t, const table_group& group, const overrider& slot, const overrider& chosen ) {

	moved_call made;
	returned_move back;
	int32_t vbase = -1;
	int64_t inner = 0;

	if ( t.functions [ chosen.function ].flags & FUNCTION_PURE )
		return made;

	overriding_returns ( t, chosen.function, slot.function, back );
	made.back = back.offset;
	made.back_from = back.vbase >= 0 ? tables_vbase_position ( t, back.from, back.vbase ) : 0;

	if ( chosen.part.offset == slot.part.offset && made.back == 0 && made.back_from == 0 )
		return made;

	if ( tables_path ( t, group.whole, chosen.part, slot.part, vbase, inner ) && vbase >= 0 ) {

		made.offset = -inner;
		made.from = tables_vcall_position ( t, vbase, slot.function );

	} else {

		made.offset = chosen.part.offset - slot.part.offset;

	}

	return made;

}

bool code::tables_path ( const translation& t, const whole_layout& whole, const inside_part& from, const inside_part& to, int32_t& vbase, int64_t& inner ) {

	const record& one = t.records [ from.record ];

	if ( from.record == to.record && from.offset == to.offset )
		return true;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		inside_part base = { one.bases [ b ], overriding_base_offset ( t, whole, from, b ) };

		if ( !tables_path ( t, whole, base, to, vbase, inner ) )
			continue;

		if ( vbase < 0 && one.base_virtual [ b ] ) {

			vbase = base.record;
			inner = to.offset - base.offset;

		}

		return true;

	}

	return false;

}

int64_t code::tables_vbase_position ( translation& t, int32_t record_index, int32_t vbase ) {

	stock::list < table_number > numbers;
	int32_t at = 0;

	tables_numbers ( t, { record_index, 0 }, record_index, { record_index, 0 }, 0, false, numbers );

	while ( numbers [ at ].vbase != vbase )
		at++;

	return -static_cast < int64_t > ( at + 1 + TABLES_BEFORE ) * TABLES_ENTRY;

}

int64_t code::tables_vcall_position ( translation& t, int32_t vbase, int32_t function_index ) {

	stock::list < table_number > numbers;
	int32_t at = 0;

	tables_numbers ( t, { vbase, 0 }, vbase, { vbase, 0 }, 0, true, numbers );

	while ( numbers [ at ].function < 0 || !overriding_same ( t, numbers [ at ].function, function_index ) )
		at++;

	return -static_cast < int64_t > ( at + 1 + TABLES_BEFORE ) * TABLES_ENTRY;

}

int64_t code::tables_point ( const table_group& group, const inside_part& part ) {

	for ( const table_point& one : group.points )
		if ( one.part.record == part.record && one.part.offset == part.offset )
			return one.offset;

	return -1;

}

void code::tables_pointers ( translation& t, const whole_layout& whole, int32_t record_index, bool top, stock::list < pointer_entry >& out ) {

	const record one = t.records [ record_index ];
	stock::list < int32_t > seen;
	stock::list < int32_t > seen_virtual;
	pointer_entry first;

	if ( one.vbases.empty ( ) )
		return;

	first.part = { record_index, whole.start };
	first.record = record_index;
	first.start = whole.start;
	first.sub_table = true;
	out.push ( first );

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( !one.base_virtual [ b ] )
			tables_pointers ( t, { whole.record, whole.start + one.base_offsets [ b ] }, one.bases [ b ], false, out );

	tables_inner_pointers ( t, whole, first, first.part, false, seen, out );

	if ( top )
		tables_virtual_pointers ( t, whole, record_index, seen_virtual, out );

}

void code::tables_inner_pointers ( translation& t, const whole_layout& whole, const pointer_entry& from, const inside_part& part, bool through, stock::list < int32_t >& seen, stock::list < pointer_entry >& out ) {

	const record one = t.records [ part.record ];

	if ( one.vbases.empty ( ) && !through )
		return;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		const record& base = t.records [ one.bases [ b ] ];
		bool reached = through || one.base_virtual [ b ];
		inside_part inner = { one.bases [ b ], overriding_base_offset ( t, whole, part, b ) };

		if ( base.vfptr == ENTITIES_NO_VFPTR || ( one.base_virtual [ b ] && seen.has ( inner.record ) ) )
			continue;

		if ( one.base_virtual [ b ] )
			seen.push ( inner.record );

		pointer_entry made = from;

		made.part = inner;
		made.sub_table = false;
		made.vbase = one.base_virtual [ b ] ? inner.record : from.vbase;
		made.inner = one.base_virtual [ b ] ? 0 : from.inner + one.base_offsets [ b ];

		if ( b != one.primary && ( reached || !base.vbases.empty ( ) ) )
			out.push ( made );

		tables_inner_pointers ( t, whole, made, inner, reached, seen, out );

	}

}

void code::tables_virtual_pointers ( translation& t, const whole_layout& whole, int32_t record_index, stock::list < int32_t >& seen, stock::list < pointer_entry >& out ) {

	const record one = t.records [ record_index ];
	const record all = t.records [ whole.record ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

		int32_t base = one.bases [ b ];

		if ( one.base_virtual [ b ] && !seen.has ( base ) ) {

			seen.push ( base );
			tables_pointers ( t, { whole.record, all.vbase_offsets [ all.vbases.find ( base ) ] }, base, false, out );

		}

		if ( !t.records [ base ].vbases.empty ( ) )
			tables_virtual_pointers ( t, whole, base, seen, out );

	}

}

int32_t code::tables_pointer_at ( const stock::list < pointer_entry >& pointers, const inside_part& part, int32_t record_index, bool sub_table ) {

	for ( int32_t i = 0; i < pointers.count ( ); i++ )
		if ( pointers [ i ].record == record_index && pointers [ i ].part.record == part.record && pointers [ i ].part.offset == part.offset && pointers [ i ].sub_table == sub_table )
			return i;

	return -1;

}