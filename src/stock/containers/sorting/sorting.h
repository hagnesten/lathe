#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace stock {

	bool keys_in_order ( const list < uint64_t >& keys );

	void sort_by_keys ( list < uint64_t >& keys, list < int32_t >& values );

	template < typename type, typename below_rule >
	int32_t count_below ( const list < type >& sorted, const below_rule& below ) {

		int32_t low = 0;
		int32_t high = sorted.count ( );

		while ( low < high ) {

			int32_t middle = low + ( high - low ) / 2;

			if ( below ( sorted [ middle ] ) )
				low = middle + 1;
			else
				high = middle;

		}

		return low;

	}

	template < typename type, typename before_rule >
	void sort_in_place ( list < type >& items, const before_rule& before ) {

		type* all = items.data ( );
		int32_t count = items.count ( );

		for ( int32_t step = count / 2 + count; step > 1; step-- ) {

			int32_t end = step > count ? count : step - 1;
			int32_t at = step > count ? step - count - 1 : 0;

			if ( step <= count ) {

				type last = all [ end ];

				all [ end ] = all [ 0 ];
				all [ 0 ] = last;

			}

			type moving = all [ at ];

			for ( int32_t next = at * 2 + 1; next < end; next = at * 2 + 1 ) {

				if ( next + 1 < end && before ( all [ next ], all [ next + 1 ] ) )
					next++;

				if ( !before ( moving, all [ next ] ) )
					break;

				all [ at ] = all [ next ];
				at = next;

			}

			all [ at ] = moving;

		}

	}

	template < typename type, typename before_rule >
	void sort_stable ( list < type >& items, const before_rule& before ) {

		int32_t count = items.count ( );
		int32_t sorted = 1;

		while ( sorted < count && !before ( items [ sorted ], items [ sorted - 1 ] ) )
			sorted++;

		if ( sorted >= count )
			return;

		list < type > spare;

		spare.resize ( count );

		type* from = items.data ( );
		type* into = spare.data ( );

		for ( int32_t start = 0; start < count; start += 16 ) {

			int32_t end = start + 16 < count ? start + 16 : count;

			for ( int32_t i = start + 1; i < end; i++ ) {

				type moving = from [ i ];
				int32_t k = i;

				for ( ; k > start && before ( moving, from [ k - 1 ] ); k-- )
					from [ k ] = from [ k - 1 ];

				from [ k ] = moving;

			}

		}

		for ( int32_t width = 16; width < count; width *= 2 ) {

			for ( int32_t left = 0; left < count; left += width * 2 ) {

				int32_t middle = left + width < count ? left + width : count;
				int32_t right = left + width * 2 < count ? left + width * 2 : count;
				int32_t a = left;
				int32_t b = middle;
				int32_t out = left;

				while ( a < middle && b < right )
					into [ out++ ] = before ( from [ b ], from [ a ] ) ? from [ b++ ] : from [ a++ ];

				while ( a < middle )
					into [ out++ ] = from [ a++ ];

				while ( b < right )
					into [ out++ ] = from [ b++ ];

			}

			type* swapped = from;

			from = into;
			into = swapped;

		}

		if ( from != items.data ( ) )
			for ( int32_t i = 0; i < count; i++ )
				items [ i ] = from [ i ];

	}

}