#include "workshop/naming/naming.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint64_t workshop::naming_find ( const world::world& in, uint32_t scene, const char* name ) {

	for ( int32_t index = 0; name && index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::scene_of ( in, one ) == scene && naming_title ( in, one ) == name )
			return world::scene_key ( in, one );

	}

	return 0;

}

stock::text workshop::naming_title ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.name >= 0 ? world::world_read ( in, one, in.types.name ) : nullptr;

	if ( cell ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, cell, sizeof ( world::store_handle ) );

		const char* written = world::store_text ( in.data, handle );

		if ( written && written [ 0 ] )
			return stock::text ( written );

	}

	return stock::text ( stock::writer ( ).add ( "Entity " ).natural ( world::scene_key ( in, one ) % 100000ull ).get ( ) );

}

stock::text workshop::naming_label ( const char* name ) {

	stock::writer out;
	bool start = true;
	bool digits = false;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {

		char letter = name [ i ];

		if ( letter == '_' ) {

			out.letter ( ' ' );
			start = true;
			digits = false;

			continue;

		}

		if ( letter == ':' ) {

			out.letter ( letter );
			start = true;
			digits = false;

			continue;

		}

		if ( start )
			digits = letter >= '0' && letter <= '9';

		bool upper = ( start || digits ) && letter >= 'a' && letter <= 'z';

		out.letter ( upper ? static_cast < char > ( letter - 32 ) : letter );
		start = false;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}