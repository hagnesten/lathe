#include "code/compile/back/registers/placing/placing.h"
#include "stock/containers/sorting/sorting.h"

void code::placing_order ( const register_state& s, stock::list < register_wish >& out ) {

	for ( int32_t v = 0; v < s.wishes.count ( ); v++ ) {

		int32_t length = 0;

		for ( int32_t at = s.first_span [ v ]; at >= 0; at = s.spans [ at ].next )
			length += s.spans [ at ].end - s.spans [ at ].start + 1;

		if ( length == 0 )
			continue;

		out.push ( s.wishes [ v ] );
		out.back ( ).value = v;
		out.back ( ).weight = s.wishes [ v ].heat / length;

	}

	stock::sort_stable ( out, [ & ] ( const register_wish& a, const register_wish& b ) {

		bool first = s.traits [ a.value ].part == register_part::USE;
		bool second = s.traits [ b.value ].part == register_part::USE;

		return first != second ? first : a.weight > b.weight;

	} );

}

bool code::placing_free ( const register_state& s, int32_t value, int32_t reg ) {

	const uint64_t* bits = &s.taken [ reg * s.stretch ];

	for ( int32_t at = s.first_span [ value ]; at >= 0; at = s.spans [ at ].next )
		if ( ranges_marked ( bits, s.spans [ at ].start, s.spans [ at ].end ) )
			return false;

	return true;

}

int32_t code::placing_choose ( const register_state& s, const register_wish& wish ) {

	const machine_rules& rules = s.into->rules;
	bool is_float = s.into->classes [ wish.value ] != 0;
	const int32_t* pool = is_float ? rules.float_pool : rules.integer_pool;
	int32_t size = is_float ? rules.float_pool_count : rules.integer_pool_count;
	int32_t unsaved = -1;
	uint64_t held = s.into->classes [ wish.value ] == MACHINE_LANES ? rules.halved : 0;

	if ( wish.hint >= 0 && ( rules.pooled & ~held & ( 1ull << wish.hint ) ) != 0 && ( wish.hint >= rules.first_float ) == is_float && placing_free ( s, wish.value, wish.hint ) )
		return wish.hint;

	for ( int32_t i = 0; i < size; i++ ) {

		bool costs = ( rules.saved & ~s.into->saved & ( 1ull << pool [ i ] ) ) != 0;

		if ( ( costs && unsaved >= 0 ) || ( held & ( 1ull << pool [ i ] ) ) != 0 || !placing_free ( s, wish.value, pool [ i ] ) )
			continue;

		if ( !costs )
			return pool [ i ];

		unsaved = pool [ i ];

	}

	return s.brief || wish.heat > PLACING_FIRST_USE || s.traits [ wish.value ].part == register_part::USE ? unsaved : -1;

}

void code::placing_take ( register_state& s, int32_t value, int32_t reg ) {

	for ( int32_t at = s.first_span [ value ]; at >= 0; at = s.spans [ at ].next )
		ranges_mark ( &s.taken [ reg * s.stretch ], s.spans [ at ].start, s.spans [ at ].end );

	s.places [ value ] = reg;

	if ( s.into->rules.saved & ( 1ull << reg ) )
		s.into->saved |= 1ull << reg;

}

void code::placing_run ( register_state& s ) {

	stock::list < register_wish > order;

	placing_order ( s, order );
	s.places.fill ( s.into->classes.count ( ), -1 );
	s.failed.clear ( );

	for ( const register_wish& wish : order ) {

		int32_t reg = placing_choose ( s, wish );

		if ( reg >= 0 )
			placing_take ( s, wish.value, reg );
		else
			s.failed.push ( wish.value );

	}

}