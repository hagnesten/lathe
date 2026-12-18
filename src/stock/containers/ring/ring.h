#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/check/check.h"
#include "stock/memory/allocator/allocator.h"

#define RING_FIRST_ROOM 8

namespace stock {

	template < typename type >
	struct ring {

		type* items = nullptr;
		int32_t room = 0;
		int32_t first = 0;
		int32_t used = 0;

		ring ( ) = default;

		ring ( const ring& ) = delete;

		ring& operator = ( const ring& ) = delete;

		ring ( ring&& other ) : items ( other.items ), room ( other.room ), first ( other.first ), used ( other.used ) {

			other.items = nullptr;
			other.room = 0;
			other.first = 0;
			other.used = 0;

		}

		~ring ( ) {

			clear ( );
			release ( items );

		}

		int32_t count ( ) const {

			return used;

		}

		bool empty ( ) const {

			return used == 0;

		}

		type& operator [ ] ( int32_t at ) {

			LATHE_CHECK ( at >= 0 && at < used );

			return items [ ( first + at ) % room ];

		}

		const type& operator [ ] ( int32_t at ) const {

			LATHE_CHECK ( at >= 0 && at < used );

			return items [ ( first + at ) % room ];

		}

		type& front ( ) {

			return ( *this ) [ 0 ];

		}

		type& back ( ) {

			return ( *this ) [ used - 1 ];

		}

		void grow ( ) {

			int32_t wider = max ( RING_FIRST_ROOM, room * 2 );
			type* moved = static_cast < type* > ( allocate ( static_cast < int64_t > ( wider ) * sizeof ( type ), memory_tag::LIST ) );

			for ( int32_t i = 0; i < used; i++ ) {

				type& old = items [ ( first + i ) % room ];

				construct < type > ( moved + i, move ( old ) );
				destruct ( &old );

			}

			release ( items );
			items = moved;
			room = wider;
			first = 0;

		}

		type& push ( const type& value ) {

			if ( used == room ) {

				type kept = value;

				grow ( );

				return *construct < type > ( items + ( first + used++ ) % room, move ( kept ) );

			}

			return *construct < type > ( items + ( first + used++ ) % room, value );

		}

		type& push_front ( const type& value ) {

			if ( used == room ) {

				type kept = value;

				grow ( );
				first = ( first + room - 1 ) % room;
				used++;

				return *construct < type > ( items + first, move ( kept ) );

			}

			first = ( first + room - 1 ) % room;
			used++;

			return *construct < type > ( items + first, value );

		}

		type take ( ) {

			LATHE_CHECK ( used > 0 );

			type& at = items [ first ];
			type out = move ( at );

			destruct ( &at );
			first = ( first + 1 ) % room;
			used--;

			return out;

		}

		type take_back ( ) {

			LATHE_CHECK ( used > 0 );

			type& at = items [ ( first + used - 1 ) % room ];
			type out = move ( at );

			destruct ( &at );
			used--;

			return out;

		}

		void clear ( ) {

			for ( int32_t i = 0; i < used; i++ )
				destruct ( items + ( first + i ) % room );

			first = 0;
			used = 0;

		}

	};

}