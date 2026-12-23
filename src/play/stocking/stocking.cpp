#include "play/stocking/stocking.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"

bool play::stocking_takes ( const stock::text& name ) {

	return name.ends ( PATTERNS_EXTENSION ) || name.ends ( PASSAGE_EXTENSION );

}

void play::stocking_offer ( world::world& into, const stock::text& name, const stock::text& letters ) {

	if ( name.ends ( PASSAGE_EXTENSION ) )
		world::passage_offer ( into, name, letters );
	else
		world::patterns_offer ( into, name, letters );

}

void play::stocking_files ( world::world& into, const stock::text& root ) {

	stock::list < os::folder_entry > entries;

	into.pattern_files.clear ( );
	into.scene_files.clear ( );
	os::folder_walk ( root, entries );

	for ( const os::folder_entry& entry : entries ) {

		stock::list < uint8_t > bytes;

		if ( entry.folder || !stocking_takes ( entry.name ) || os::file_load ( stock::path_join ( root, entry.name ), bytes ) != os::file_error::NONE )
			continue;

		stocking_offer ( into, entry.name, stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) );

	}

}