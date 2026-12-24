#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/check/check.h"
#include "stock/memory/allocator/allocator.h"

namespace stock {

	template < typename type >
	struct list {

		type* items = nullptr;
		int32_t used = 0;
		int32_t room = 0;

		list ( ) = default;

		list ( const list& other ) {

			add ( other.items, other.used );

		}

		list ( list&& other ) : items ( other.items ), used ( other.used ), room ( other.room ) {

			other.items = nullptr;
			other.used = 0;
			other.room = 0;

		}

		~list ( ) {

			clear ( );
			release ( items );

		}

		list& operator = ( const list& other ) {

			if ( this != &other ) {

				clear ( );
				add ( other.items, other.used );

			}

			return *this;

		}

		list& operator = ( list&& other ) {

			if ( this != &other ) {

				clear ( );
				release ( items );
				items = other.items;
				used = other.used;
				room = other.room;
				other.items = nullptr;
				other.used = 0;
				other.room = 0;

			}

			return *this;

		}

		int32_t count ( ) const {

			return used;

		}

		bool empty ( ) const {

			return used == 0;

		}

		type* data ( ) {

			return items;

		}

		const type* data ( ) const {

			return items;

		}

		type& operator [ ] ( int32_t at ) {

			LATHE_CHECK ( at >= 0 && at < used );

			return items [ at ];

		}

		const type& operator [ ] ( int32_t at ) const {

			LATHE_CHECK ( at >= 0 && at < used );

			return items [ at ];

		}

		type& back ( ) {

			LATHE_CHECK ( used > 0 );

			return items [ used - 1 ];

		}

		const type& back ( ) const {

			LATHE_CHECK ( used > 0 );

			return items [ used - 1 ];

		}

		type* begin ( ) {

			return items;

		}

		type* end ( ) {

			return items + used;

		}

		const type* begin ( ) const {

			return items;

		}

		const type* end ( ) const {

			return items + used;

		}

		void reserve ( int32_t wanted ) {

			if ( wanted > room )
				grow ( wanted );

		}

		[[ clang::noinline ]] void grow ( int32_t wanted ) {

			int32_t grown = max ( wanted, max ( room + room / 2, 8 ) );

			if ( __is_trivially_copyable ( type ) ) {

				items = static_cast < type* > ( reallocate ( items, static_cast < int64_t > ( grown ) * sizeof ( type ), memory_tag::LIST ) );

			} else {

				type* moved = static_cast < type* > ( allocate ( static_cast < int64_t > ( grown ) * sizeof ( type ), memory_tag::LIST ) );

				for ( int32_t i = 0; i < used; i++ ) {

					construct < type > ( moved + i, move ( items [ i ] ) );
					destruct ( items + i );

				}

				release ( items );
				items = moved;

			}

			room = grown;

		}

		type& push ( const type& value ) {

			if ( used == room ) {

				type kept = value;

				reserve ( used + 1 );

				return *construct < type > ( items + used++, move ( kept ) );

			}

			return *construct < type > ( items + used++, value );

		}

		type& push ( type&& value ) {

			if ( used == room ) {

				type kept = move ( value );

				reserve ( used + 1 );

				return *construct < type > ( items + used++, move ( kept ) );

			}

			return *construct < type > ( items + used++, move ( value ) );

		}

		template < typename... parts >
		type& emplace ( parts&&... given ) {

			reserve ( used + 1 );

			return *construct < type > ( items + used++, forward < parts > ( given )... );

		}

		void add ( const type* values, int32_t amount ) {

			if ( amount <= 0 )
				return;

			LATHE_CHECK ( values < items || values >= items + room );

			reserve ( used + amount );

			if ( __is_trivially_copyable ( type ) ) {

				bytes_copy ( items + used, values, static_cast < int64_t > ( amount ) * sizeof ( type ) );

			} else {

				for ( int32_t i = 0; i < amount; i++ )
					construct < type > ( items + used + i, values [ i ] );

			}

			used += amount;

		}

		void pop ( ) {

			LATHE_CHECK ( used > 0 );

			destruct ( items + --used );

		}

		void clear ( ) {

			if ( !__is_trivially_destructible ( type ) ) {

				for ( int32_t i = 0; i < used; i++ )
					destruct ( items + i );

			}

			used = 0;

		}

		void resize ( int32_t wanted ) {

			LATHE_CHECK ( wanted >= 0 );

			reserve ( wanted );

			while ( used > wanted )
				destruct ( items + --used );

			if ( __is_trivially_constructible ( type ) && __is_trivially_copyable ( type ) && used < wanted ) {

				bytes_zero ( items + used, static_cast < int64_t > ( wanted - used ) * static_cast < int64_t > ( sizeof ( type ) ) );
				used = wanted;

			}

			while ( used < wanted )
				construct < type > ( items + used++ );

		}

		void cut ( int32_t wanted ) {

			LATHE_CHECK ( wanted >= 0 );

			while ( used > wanted )
				destruct ( items + --used );

		}

		void fill ( int32_t wanted, const type& value ) {

			const type kept = value;

			clear ( );
			reserve ( wanted );

			if ( sizeof ( type ) == 1 && __is_trivially_copyable ( type ) && wanted > 0 ) {

				bytes_fill ( items, reinterpret_cast < const uint8_t& > ( kept ), wanted );
				used = wanted;

			}

			while ( used < wanted )
				construct < type > ( items + used++, kept );

		}

		type& insert ( int32_t at, type value ) {

			LATHE_CHECK ( at >= 0 && at <= used );

			reserve ( used + 1 );

			if ( at == used )
				return *construct < type > ( items + used++, move ( value ) );

			construct < type > ( items + used, move ( items [ used - 1 ] ) );

			for ( int32_t i = used - 1; i > at; i-- )
				items [ i ] = move ( items [ i - 1 ] );

			items [ at ] = move ( value );
			used++;

			return items [ at ];

		}

		void remove ( int32_t at ) {

			LATHE_CHECK ( at >= 0 && at < used );

			for ( int32_t i = at; i + 1 < used; i++ )
				items [ i ] = move ( items [ i + 1 ] );

			destruct ( items + --used );

		}

		void remove_fast ( int32_t at ) {

			LATHE_CHECK ( at >= 0 && at < used );

			if ( at != used - 1 )
				items [ at ] = move ( items [ used - 1 ] );

			destruct ( items + --used );

		}

		int32_t find ( const type& value ) const {

			for ( int32_t i = 0; i < used; i++ )
				if ( items [ i ] == value )
					return i;

			return -1;

		}

		bool has ( const type& value ) const {

			return find ( value ) >= 0;

		}

	};

}