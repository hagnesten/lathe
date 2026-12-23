#include "play/stocking/stocking.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "world/patterns/patterns.h"

void play::stocking_patterns ( world::world& into, const stock::text& root ) {

	stock::list < os::folder_entry > entries;

	into.pattern_files.clear ( );
	os::folder_walk ( root, entries );

	for ( const os::folder_entry& entry : entries ) {

		stock::list < uint8_t > bytes;

		if ( entry.folder || !entry.name.ends ( PATTERNS_EXTENSION ) || os::file_load ( stock::path_join ( root, entry.name ), bytes ) != os::file_error::NONE )
			continue;

		world::patterns_offer ( into, entry.name, stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) );

	}

}