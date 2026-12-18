#include "workshop/naming/naming.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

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