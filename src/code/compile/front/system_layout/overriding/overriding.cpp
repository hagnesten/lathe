#include "code/compile/front/system_layout/overriding/overriding.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

bool code::overriding_same ( const translation& t, int32_t a, int32_t b ) {

	const function& one = t.functions [ a ];
	const function& other = t.functions [ b ];
	const type_entry& type = types_at ( t.types, one.type );
	const type_entry& with = types_at ( t.types, other.type );

	if ( ( one.flags & FUNCTION_DESTRUCTOR ) && ( other.flags & FUNCTION_DESTRUCTOR ) )
		return true;

	if ( one.name != other.name || ( one.flags & FUNCTION_OBJECT ) != ( other.flags & FUNCTION_OBJECT ) || type.count != with.count || type.variadic != with.variadic )
		return false;

	for ( int32_t i = 0; i < type.count; i++ )
		if ( t.types.lists [ type.first + i ] != t.types.lists [ with.first + i ] )
			return false;

	return true;

}

bool code::overriding_returns ( translation& t, int32_t function_index, int32_t overridden, returned_move& out ) {

	int32_t one = types_at ( t.types, t.functions [ function_index ].type ).base;
	int32_t other = types_at ( t.types, t.functions [ overridden ].type ).base;
	const type_entry& from = types_at ( t.types, one );
	const type_entry& to = types_at ( t.types, other );

	out = returned_move ( );

	if ( one == other || ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) )
		return true;

	if ( from.kind != to.kind || ( from.kind != type_kind::POINTER && from.kind != type_kind::REFERENCE && from.kind != type_kind::RVALUE ) )
		return false;

	int32_t derived = types_unqualified ( t.types, from.base );
	int32_t base = types_unqualified ( t.types, to.base );

	if ( ( types_qualifiers ( t.types, from.base ) & ~types_qualifiers ( t.types, to.base ) ) != 0 )
		return false;

	if ( derived == base )
		return true;

	if ( !types_is_record ( t.types, derived ) || !types_is_record ( t.types, base ) )
		return false;

	out.from = types_at ( t.types, derived ).entity;

	return scopes_base_path ( t, out.from, types_at ( t.types, base ).entity, out.vbase, out.offset );

}

int32_t code::overriding_in_bases ( const translation& t, int32_t record_index, int32_t function_index ) {

	for ( int32_t base : t.records [ record_index ].bases ) {

		for ( int32_t one : t.records [ base ].virtuals )
			if ( overriding_same ( t, one, function_index ) )
				return one;

		int32_t found = overriding_in_bases ( t, base, function_index );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

void code::overriding_slots ( translation& t, int32_t record_index ) {

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	int32_t lead = t.records [ record_index ].lead;
	stock::list < int32_t > own;
	int32_t inherited = -1;
	bool destroys = false;

	for ( int32_t f = 0; f < t.functions.count ( ); f++ ) {

		if ( t.functions [ f ].record != record_index || ( t.functions [ f ].flags & ( FUNCTION_STATIC | FUNCTION_CONSTRUCTOR ) ) || t.functions [ f ].made != function_made::WRITTEN )
			continue;

		int32_t overridden = overriding_in_bases ( t, record_index, f );
		returned_move moved;

		if ( overridden >= 0 )
			t.functions [ f ].flags |= FUNCTION_VIRTUAL;

		scopes_check_override ( t, f, overridden );

		if ( overridden >= 0 && !overriding_returns ( t, f, overridden, moved ) )
			read_problem ( t, t.functions [ f ].place, OVERRIDING_REFUSED );

		if ( ( t.functions [ f ].flags & FUNCTION_VIRTUAL ) == 0 )
			continue;

		own.push ( f );
		destroys = destroys || ( t.functions [ f ].flags & FUNCTION_DESTRUCTOR ) != 0;

	}

	for ( int32_t base : bases )
		for ( int32_t one : t.records [ base ].virtuals )
			if ( inherited < 0 && ( t.functions [ one ].flags & FUNCTION_DESTRUCTOR ) )
				inherited = one;

	if ( !destroys && inherited >= 0 )
		own.push ( inherited );

	record& made = t.records [ record_index ];
	bool dynamic = lead >= 0 || !own.empty ( ) || !made.vbases.empty ( );

	for ( int32_t base : bases )
		dynamic = dynamic || t.records [ base ].vfptr != ENTITIES_NO_VFPTR;

	made.virtuals = own;
	made.vfptr = dynamic ? 0 : ENTITIES_NO_VFPTR;

}

void code::overriding_order ( translation& t, int32_t record_index ) {

	int32_t lead = t.records [ record_index ].lead;
	stock::list < int32_t > slots;

	if ( lead >= 0 )
		slots = t.records [ lead ].slots;

	for ( int32_t one : t.records [ record_index ].virtuals )
		overriding_slot ( t, record_index, one, slots );

	t.records [ record_index ].slots = slots;

}

void code::overriding_slot ( translation& t, int32_t record_index, int32_t function_index, stock::list < int32_t >& slots ) {

	bool destroys = ( t.functions [ function_index ].flags & FUNCTION_DESTRUCTOR ) != 0;
	bool placed = false;

	for ( int32_t s = 0; s < slots.count ( ); s++ ) {

		returned_move moved;

		if ( !overriding_same ( t, slots [ s ], function_index ) || !overriding_returns ( t, function_index, slots [ s ], moved ) || moved.vbase >= 0 || moved.offset != 0 )
			continue;

		slots [ s ] = function_index;
		placed = true;

	}

	if ( placed )
		return;

	slots.push ( function_index );

	if ( destroys )
		slots.push ( function_index );

}

int64_t code::overriding_base_offset ( const translation& t, const whole_layout& whole, const inside_part& part, int32_t b ) {

	const record& one = t.records [ part.record ];
	const record& all = t.records [ whole.record ];

	return one.base_virtual [ b ] ? all.vbase_offsets [ all.vbases.find ( one.bases [ b ] ) ] : part.offset + one.base_offsets [ b ];

}

bool code::overriding_contains ( const translation& t, const whole_layout& whole, const inside_part& outer, const inside_part& inner ) {

	if ( outer.record == inner.record )
		return outer.offset == inner.offset;

	const record& one = t.records [ outer.record ];

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		if ( overriding_contains ( t, whole, { one.bases [ b ], overriding_base_offset ( t, whole, outer, b ) }, inner ) )
			return true;

	return false;

}

void code::overriding_candidates ( const translation& t, const whole_layout& whole, const inside_part& at, const overrider& aimed, stock::list < overrider >& out ) {

	if ( at.record == aimed.part.record && at.offset == aimed.part.offset ) {

		out.push ( aimed );

		return;

	}

	const record& one = t.records [ at.record ];
	stock::list < overrider > found;

	for ( int32_t b = 0; b < one.bases.count ( ); b++ )
		overriding_candidates ( t, whole, { one.bases [ b ], overriding_base_offset ( t, whole, at, b ) }, aimed, found );

	if ( found.empty ( ) )
		return;

	for ( int32_t own : one.virtuals ) {

		if ( overriding_same ( t, own, aimed.function ) ) {

			out.push ( { own, at } );

			return;

		}

	}

	out.add ( found.data ( ), found.count ( ) );

}

code::overrider code::overriding_final ( const translation& t, const whole_layout& whole, int32_t record_index, const overrider& aimed, bool& tied ) {

	stock::list < overrider > found;

	overriding_candidates ( t, whole, { record_index, whole.start }, aimed, found );

	overrider best = found.empty ( ) ? aimed : found [ 0 ];

	for ( const overrider& one : found )
		if ( overriding_contains ( t, whole, one.part, best.part ) )
			best = one;

	for ( const overrider& one : found )
		tied = tied || !overriding_contains ( t, whole, best.part, one.part );

	return best;

}