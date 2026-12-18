#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/hashing/hashing.h"

#define TABLE_FIRST_SLOTS 16

namespace stock {

	template < typename key_type, typename value_type >
	struct table {

		list < key_type > keys;
		list < value_type > values;
		list < uint64_t > hashes;
		list < int32_t > slots;

		int32_t count ( ) const {

			return keys.count ( );

		}

		bool empty ( ) const {

			return keys.empty ( );

		}

		int32_t index_of ( const key_type& key ) const {

			if ( slots.empty ( ) )
				return -1;

			uint64_t hash = hash_of ( key );
			int32_t mask = slots.count ( ) - 1;

			for ( int32_t at = static_cast < int32_t > ( hash & static_cast < uint64_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

				int32_t entry = slots [ at ];

				if ( entry < 0 )
					return -1;

				if ( hashes [ entry ] == hash && keys [ entry ] == key )
					return entry;

			}

		}

		value_type* find ( const key_type& key ) {

			int32_t at = index_of ( key );

			return at >= 0 ? &values [ at ] : nullptr;

		}

		const value_type* find ( const key_type& key ) const {

			int32_t at = index_of ( key );

			return at >= 0 ? &values [ at ] : nullptr;

		}

		bool has ( const key_type& key ) const {

			return index_of ( key ) >= 0;

		}

		value_type& set ( const key_type& key, const value_type& value ) {

			int32_t at = index_of ( key );

			if ( at >= 0 ) {

				values [ at ] = value;

				return values [ at ];

			}

			return values [ add_new ( key, value ) ];

		}

		value_type& at_or_add ( const key_type& key ) {

			int32_t at = index_of ( key );

			return values [ at >= 0 ? at : add_new ( key, value_type ( ) ) ];

		}

		int32_t add_new ( const key_type& key, const value_type& value ) {

			if ( ( keys.count ( ) + 1 ) * 2 > slots.count ( ) )
				grow ( );

			uint64_t hash = hash_of ( key );
			int32_t entry = keys.count ( );

			keys.push ( key );
			values.push ( value );
			hashes.push ( hash );
			place ( hash, entry );

			return entry;

		}

		void place ( uint64_t hash, int32_t entry ) {

			int32_t mask = slots.count ( ) - 1;
			int32_t at = static_cast < int32_t > ( hash & static_cast < uint64_t > ( mask ) );

			while ( slots [ at ] >= 0 )
				at = ( at + 1 ) & mask;

			slots [ at ] = entry;

		}

		int32_t slot_of_entry ( int32_t entry ) const {

			int32_t mask = slots.count ( ) - 1;
			int32_t at = static_cast < int32_t > ( hashes [ entry ] & static_cast < uint64_t > ( mask ) );

			while ( slots [ at ] != entry )
				at = ( at + 1 ) & mask;

			return at;

		}

		void grow ( ) {

			int32_t size = max ( TABLE_FIRST_SLOTS, slots.count ( ) * 2 );

			slots.clear ( );
			slots.fill ( size, -1 );

			for ( int32_t i = 0; i < keys.count ( ); i++ )
				place ( hashes [ i ], i );

		}

		bool remove ( const key_type& key ) {

			int32_t entry = index_of ( key );

			if ( entry < 0 )
				return false;

			int32_t mask = slots.count ( ) - 1;
			int32_t hole = slot_of_entry ( entry );

			slots [ hole ] = -1;

			for ( int32_t next = ( hole + 1 ) & mask; slots [ next ] >= 0; next = ( next + 1 ) & mask ) {

				int32_t home = static_cast < int32_t > ( hashes [ slots [ next ] ] & static_cast < uint64_t > ( mask ) );
				bool stays = hole <= next ? home > hole && home <= next : home > hole || home <= next;

				if ( stays )
					continue;

				slots [ hole ] = slots [ next ];
				slots [ next ] = -1;
				hole = next;

			}

			int32_t last = keys.count ( ) - 1;

			if ( entry != last ) {

				slots [ slot_of_entry ( last ) ] = entry;
				keys [ entry ] = move ( keys [ last ] );
				values [ entry ] = move ( values [ last ] );
				hashes [ entry ] = hashes [ last ];

			}

			keys.pop ( );
			values.pop ( );
			hashes.pop ( );

			return true;

		}

		void clear ( ) {

			keys.clear ( );
			values.clear ( );
			hashes.clear ( );
			slots.clear ( );

		}

	};

	template < typename type >
	struct group {

		table < type, uint8_t > items;

		int32_t count ( ) const {

			return items.count ( );

		}

		bool empty ( ) const {

			return items.empty ( );

		}

		bool has ( const type& value ) const {

			return items.has ( value );

		}

		bool add ( const type& value ) {

			if ( items.has ( value ) )
				return false;

			items.add_new ( value, 0 );

			return true;

		}

		bool remove ( const type& value ) {

			return items.remove ( value );

		}

		const list < type >& members ( ) const {

			return items.keys;

		}

		void clear ( ) {

			items.clear ( );

		}

	};

}