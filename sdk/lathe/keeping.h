#pragma once

#include "basics.h"
#include "assets.h"
#include "graphics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct file_data {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		bool valid ( ) const {

			return bytes != nullptr;

		}

		const char* text ( ) const {

			return bytes ? reinterpret_cast < const char* > ( bytes ) : "";

		}

	};

	struct tagged {

		context* at = nullptr;
		int32_t tag = -1;

		struct iterator {

			context* at = nullptr;
			int32_t tag = -1;
			int32_t walk [ 2 ] = { };
			chunk_view view;
			int32_t place = 0;
			bool done = true;

			void fetch ( ) {

				place = 0;
				done = tag < 0 || !at->calls->tag_next ( at, tag, walk, &view );

			}

			entity operator * ( ) const {

				return view.ids [ place ];

			}

			iterator& operator ++ ( ) {

				if ( ++place >= view.count )
					fetch ( );

				return *this;

			}

			bool operator != ( const iterator& other ) const {

				return done != other.done;

			}

		};

		iterator begin ( ) const {

			iterator first;

			first.at = at;
			first.tag = tag;
			first.fetch ( );

			return first;

		}

		iterator end ( ) const {

			return iterator ( );

		}

	};

	struct tags {

		context* at = nullptr;

		bool has ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			return found >= 0 && at->calls->tag_has ( at, which, found );

		}

		tagged all ( const char* name ) const {

			return tagged { at, at->calls->tag_find ( at, name ) };

		}

		entity first ( const char* name ) const {

			for ( entity one : all ( name ) )
				return one;

			return entity ( );

		}

		int32_t count ( const char* name ) const {

			int32_t total = 0;
			int32_t found = at->calls->tag_find ( at, name );
			int32_t walk [ 2 ] = { };
			chunk_view view;

			while ( found >= 0 && at->calls->tag_next ( at, found, walk, &view ) )
				total += view.count;

			return total;

		}

	};

	template < typename type >
	struct kept_items {

		type* first = nullptr;
		int32_t size = 0;

		type* begin ( ) const {

			return first;

		}

		type* end ( ) const {

			return first + size;

		}

		type& operator [ ] ( int32_t index ) const {

			return first [ index ];

		}

		int32_t count ( ) const {

			return size;

		}

		bool empty ( ) const {

			return size == 0;

		}

	};

	struct kept {

		context* at = nullptr;

		const char* words ( const text& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return bytes && size > 0 ? static_cast < const char* > ( bytes ) : "";

		}

		bool write ( text& which, const char* letters ) const {

			int32_t size = 1;

			while ( letters && letters [ size - 1 ] )
				size++;

			char* bytes = static_cast < char* > ( at->calls->kept_room ( at, &which, size ) );

			if ( !bytes )
				return false;

			for ( int32_t i = 0; i + 1 < size; i++ )
				bytes [ i ] = letters [ i ];

			bytes [ size - 1 ] = 0;

			return true;

		}

		template < typename type >
		kept_items < const type > items ( const buffer < type >& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return kept_items < const type > { static_cast < const type* > ( bytes ), bytes ? size / static_cast < int32_t > ( sizeof ( type ) ) : 0 };

		}

		template < typename type >
		int32_t count ( const buffer < type >& which ) const {

			return items ( which ).size;

		}

		template < typename type >
		kept_items < type > change ( buffer < type >& which ) const {

			return resize ( which, count ( which ) );

		}

		template < typename type >
		kept_items < type > resize ( buffer < type >& which, int32_t count ) const {

			if ( count < 0 || count > 0x7fffffff / static_cast < int32_t > ( sizeof ( type ) ) )
				return kept_items < type > ( );

			void* bytes = at->calls->kept_room ( at, &which, count * static_cast < int32_t > ( sizeof ( type ) ) );

			return kept_items < type > { static_cast < type* > ( bytes ), bytes ? count : 0 };

		}

		template < typename type >
		bool insert ( buffer < type >& which, int32_t index, const type& value ) const {

			type copy = value;
			int32_t had = count ( which );

			if ( index < 0 || index > had )
				return false;

			kept_items < type > now = resize ( which, had + 1 );

			if ( now.empty ( ) )
				return false;

			for ( int32_t i = had; i > index; i-- )
				now [ i ] = now [ i - 1 ];

			now [ index ] = copy;

			return true;

		}

		template < typename type >
		bool add ( buffer < type >& which, const type& value ) const {

			return insert ( which, count ( which ), value );

		}

		template < typename type >
		bool remove ( buffer < type >& which, int32_t index ) const {

			int32_t had = count ( which );

			if ( index < 0 || index >= had )
				return false;

			kept_items < type > now = change ( which );

			if ( now.empty ( ) )
				return false;

			for ( int32_t i = index; i + 1 < had; i++ )
				now [ i ] = now [ i + 1 ];

			resize ( which, had - 1 );

			return true;

		}

		template < typename type >
		void clear ( buffer < type >& which ) const {

			at->calls->kept_room ( at, &which, 0 );

		}

		template < typename kind, typename held >
		kept_items < const map_entry < kind, held > > items ( const map < kind, held >& which ) const {

			int32_t size = 0;
			const void* bytes = at->calls->kept_look ( at, &which, &size );

			return kept_items < const map_entry < kind, held > > { static_cast < const map_entry < kind, held >* > ( bytes ), bytes ? size / static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) ) : 0 };

		}

		template < typename kind, typename held >
		int32_t count ( const map < kind, held >& which ) const {

			return items ( which ).size;

		}

		template < typename kind, typename held >
		int32_t place ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			kept_items < const map_entry < kind, held > > all = items ( which );
			int32_t from = 0;
			int32_t to = all.size;

			while ( from < to ) {

				int32_t middle = from + ( to - from ) / 2;

				if ( map_before ( all [ middle ].key, key ) )
					from = middle + 1;
				else
					to = middle;

			}

			return from;

		}

		template < typename kind, typename held >
		const held* find ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			kept_items < const map_entry < kind, held > > all = items ( which );
			int32_t index = place ( which, key );

			return index < all.size && !map_before ( key, all [ index ].key ) ? &all [ index ].value : nullptr;

		}

		template < typename kind, typename held >
		bool has ( const map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			return find ( which, key ) != nullptr;

		}

		template < typename kind, typename held >
		bool set ( map < kind, held >& which, const typename map_given < kind >::plain& key, const typename map_given < held >::plain& value ) const {

			int32_t size = static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) );
			int32_t had = count ( which );
			int32_t index = place ( which, key );
			bool known = has ( which, key );
			map_entry < kind, held > made;

			made.key = key;
			made.value = value;

			map_entry < kind, held >* all = had < 0x7fffffff / size ? static_cast < map_entry < kind, held >* > ( at->calls->kept_room ( at, &which, ( had + ( known ? 0 : 1 ) ) * size ) ) : nullptr;

			if ( !all )
				return false;

			for ( int32_t i = had; !known && i > index; i-- )
				all [ i ] = all [ i - 1 ];

			all [ index ] = made;

			return true;

		}

		template < typename kind, typename held >
		bool remove ( map < kind, held >& which, const typename map_given < kind >::plain& key ) const {

			int32_t size = static_cast < int32_t > ( sizeof ( map_entry < kind, held > ) );
			int32_t had = count ( which );
			int32_t index = place ( which, key );

			if ( !has ( which, key ) )
				return false;

			map_entry < kind, held >* all = static_cast < map_entry < kind, held >* > ( at->calls->kept_room ( at, &which, had * size ) );

			if ( !all )
				return false;

			for ( int32_t i = index; i + 1 < had; i++ )
				all [ i ] = all [ i + 1 ];

			at->calls->kept_room ( at, &which, ( had - 1 ) * size );

			return true;

		}

		template < typename kind, typename held >
		void clear ( map < kind, held >& which ) const {

			at->calls->kept_room ( at, &which, 0 );

		}

	};

}