#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/containers/list/list.h"

namespace stock {

	template < typename type >
	struct heap {

		list < type > items;

		int32_t count ( ) const {

			return items.count ( );

		}

		bool empty ( ) const {

			return items.empty ( );

		}

		void clear ( ) {

			items.clear ( );

		}

		const type& top ( ) const {

			return items [ 0 ];

		}

		template < typename before_rule >
		void push ( const type& value, const before_rule& before ) {

			items.push ( value );

			int32_t at = items.count ( ) - 1;

			while ( at > 0 ) {

				int32_t above = ( at - 1 ) / 2;

				if ( !before ( items [ at ], items [ above ] ) )
					break;

				swap ( items [ at ], items [ above ] );
				at = above;

			}

		}

		template < typename before_rule >
		type pop ( const before_rule& before ) {

			type first = items [ 0 ];
			int32_t last = items.count ( ) - 1;

			items [ 0 ] = items [ last ];
			items.pop ( );

			int32_t at = 0;
			int32_t total = items.count ( );

			while ( true ) {

				int32_t left = at * 2 + 1;
				int32_t right = left + 1;
				int32_t best = at;

				if ( left < total && before ( items [ left ], items [ best ] ) )
					best = left;

				if ( right < total && before ( items [ right ], items [ best ] ) )
					best = right;

				if ( best == at )
					break;

				swap ( items [ at ], items [ best ] );
				at = best;

			}

			return first;

		}

	};

}