#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/containers/list/list.h"

namespace stock {

	struct pool_handle {

		uint32_t index = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

		bool operator == ( const pool_handle& other ) const {

			return index == other.index && generation == other.generation;

		}

	};

	template < typename type >
	struct pool {

		list < type > items;
		list < uint32_t > generations;
		list < uint8_t > live;
		list < uint32_t > free;
		int32_t used = 0;

		int32_t count ( ) const {

			return used;

		}

		int32_t slots ( ) const {

			return items.count ( );

		}

		pool_handle add ( const type& value ) {

			uint32_t index = 0;

			if ( !free.empty ( ) ) {

				index = free.back ( );
				free.pop ( );
				items [ static_cast < int32_t > ( index ) ] = value;

			} else {

				index = static_cast < uint32_t > ( items.count ( ) );
				items.push ( value );
				generations.push ( 1 );
				live.push ( 0 );

			}

			live [ static_cast < int32_t > ( index ) ] = 1;
			used++;

			return { index, generations [ static_cast < int32_t > ( index ) ] };

		}

		bool holds ( pool_handle handle ) const {

			int32_t at = static_cast < int32_t > ( handle.index );

			return handle.valid ( ) && at < items.count ( ) && live [ at ] != 0 && generations [ at ] == handle.generation;

		}

		type* get ( pool_handle handle ) {

			return holds ( handle ) ? &items [ static_cast < int32_t > ( handle.index ) ] : nullptr;

		}

		const type* get ( pool_handle handle ) const {

			return holds ( handle ) ? &items [ static_cast < int32_t > ( handle.index ) ] : nullptr;

		}

		bool remove ( pool_handle handle ) {

			if ( !holds ( handle ) )
				return false;

			int32_t at = static_cast < int32_t > ( handle.index );
			uint32_t next = generations [ at ] + 1;

			items [ at ] = type ( );
			live [ at ] = 0;
			generations [ at ] = next == 0 ? 1 : next;
			free.push ( handle.index );
			used--;

			return true;

		}

		pool_handle handle_at ( int32_t slot ) const {

			if ( slot < 0 || slot >= items.count ( ) || live [ slot ] == 0 )
				return pool_handle ( );

			return { static_cast < uint32_t > ( slot ), generations [ slot ] };

		}

		void clear ( ) {

			for ( int32_t i = 0; i < items.count ( ); i++ )
				if ( live [ i ] != 0 )
					remove ( handle_at ( i ) );

		}

	};

}