#include "code/compile/back/registers/joining/joining.h"
#include "stock/essentials/basics/basics.h"

int32_t code::joining_owner ( stock::list < int32_t >& owners, int32_t value ) {

	while ( owners [ value ] != value ) {

		owners [ value ] = owners [ owners [ value ] ];
		value = owners [ value ];

	}

	return value;

}

bool code::joining_fits ( const register_state& s, int32_t a, int32_t b ) {

	if ( a == b || s.into->classes [ a ] != s.into->classes [ b ] || s.traits [ a ].part == register_part::USE || s.traits [ b ].part == register_part::USE )
		return false;

	int32_t left = s.first_span [ a ];
	int32_t right = s.first_span [ b ];

	while ( left >= 0 && right >= 0 ) {

		if ( s.spans [ left ].end < s.spans [ right ].start )
			left = s.spans [ left ].next;
		else if ( s.spans [ right ].end < s.spans [ left ].start )
			right = s.spans [ right ].next;
		else
			return false;

	}

	return true;

}

void code::joining_merge ( register_state& s, int32_t into, int32_t from ) {

	int32_t left = s.first_span [ into ];
	int32_t right = s.first_span [ from ];
	int32_t last = -1;

	while ( left >= 0 || right >= 0 ) {

		bool first = right < 0 || ( left >= 0 && s.spans [ left ].start < s.spans [ right ].start );
		int32_t taken = first ? left : right;

		( first ? left : right ) = s.spans [ taken ].next;

		if ( last >= 0 && s.spans [ last ].end + 1 == s.spans [ taken ].start ) {

			s.spans [ last ].end = s.spans [ taken ].end;
			s.spans [ last ].next = -1;

			continue;

		}

		( last < 0 ? s.first_span [ into ] : s.spans [ last ].next ) = taken;
		s.spans [ taken ].next = -1;
		last = taken;

	}

	s.first_span [ from ] = -1;
	s.traits [ into ] = register_traits ( );
	s.wishes [ into ].heat += s.wishes [ from ].heat;
	ranges_hint ( s.wishes [ into ], s.wishes [ from ].hint, s.wishes [ from ].hint_heat );

	if ( s.crossing [ from ] < 0 )
		return;

	if ( s.crossing [ into ] < 0 ) {

		stock::swap ( s.crossing [ into ], s.crossing [ from ] );

		return;

	}

	int32_t word = s.crossing [ into ] / 64;
	uint64_t bit = 1ull << ( s.crossing [ into ] % 64 );

	for ( int32_t b = 0; b < s.into->blocks.count ( ); b++ ) {

		if ( ranges_live ( s, s.entering, b, from ) )
			s.entering [ b * s.words + word ] |= bit;

		if ( ranges_live ( s, s.leaving, b, from ) )
			s.leaving [ b * s.words + word ] |= bit;

	}

	s.crossing [ from ] = -1;

}

void code::joining_run ( register_state& s ) {

	machine_function& f = *s.into;

	s.owners.clear ( );

	for ( int32_t v = 0; v < f.classes.count ( ); v++ )
		s.owners.push ( v );

	for ( int32_t depth = s.loops.loops.empty ( ) ? 0 : RANGES_DEEPEST; depth >= 0; depth-- ) {

		for ( int32_t b = 0; b < f.blocks.count ( ); b++ ) {

			if ( stock::min ( graph_depth ( s.loops, b ), RANGES_DEEPEST ) != depth )
				continue;

			for ( const machine_instruction& one : f.blocks [ b ].code ) {

				if ( !accesses_is_copy ( one ) || !machine_is_virtual ( one.a.reg ) || !machine_is_virtual ( one.b.reg ) )
					continue;

				int32_t to = joining_owner ( s.owners, one.a.reg - MACHINE_FIRST_VIRTUAL );
				int32_t from = joining_owner ( s.owners, one.b.reg - MACHINE_FIRST_VIRTUAL );

				if ( !joining_fits ( s, to, from ) )
					continue;

				joining_merge ( s, to, from );
				s.wishes [ to ].heat -= 2.0 * s.heat [ b ];
				s.owners [ from ] = to;

			}

		}

	}

	for ( int32_t v = 0; v < s.owners.count ( ); v++ )
		s.owners [ v ] = joining_owner ( s.owners, v );

}

void code::joining_rename ( register_state& s ) {

	for ( int32_t& owner : s.owners )
		owner += MACHINE_FIRST_VIRTUAL;

	if ( !s.owners.empty ( ) )
		accesses_rename_all ( *s.into, s.owners );

	s.owners.clear ( );

}

void code::joining_share ( register_state& s ) {

	for ( int32_t v = 0; v < s.owners.count ( ); v++ )
		s.places [ v ] = s.places [ s.owners [ v ] ];

}