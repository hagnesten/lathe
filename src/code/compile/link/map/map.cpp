#include "code/compile/link/map/map.h"
#include "code/compile/link/layout/layout.h"
#include "stock/containers/sorting/sorting.h"

void code::map_write ( const link_state& s, stock::writer& out ) {

	stock::list < map_line > lines;

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		map_line one;
		bool absolute = false;

		if ( !link_defined ( s.globals [ g ] ) || !layout_global_address ( s, g, one.address, absolute, 0 ) || absolute )
			continue;

		one.global = g;
		lines.push ( one );

	}

	stock::sort_stable ( lines, [ ] ( const map_line& a, const map_line& b ) {

		return a.address < b.address;

	} );

	for ( const map_line& line : lines ) {

		const link_global& one = s.globals [ line.global ];

		out.hex ( s.base + static_cast < uint64_t > ( line.address ), 16 ).letter ( ' ' ).add ( one.name );

		if ( one.input >= 0 )
			out.letter ( ' ' ).add ( s.inputs [ one.input ]->from );

		out.letter ( '\n' );

	}

}