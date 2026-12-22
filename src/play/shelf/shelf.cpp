#include "play/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void play::shelf_load ( sound_shelf& shelf, shelf_set& one ) {

	os::file_facts facts;
	stock::list < uint8_t > bytes;
	stock::text why = stock::text ( "the file cannot be read" );
	sound::sound_set made;
	bool loose = os::file_look ( one.path, facts ) == os::file_error::NONE;

	one.stamp = loose ? facts.modified : -1;
	one.size = loose ? facts.size : -1;

	if ( content::mounting_load ( one.path, bytes ) == os::file_error::NONE && sound::sets_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why ) ) {

		one.made = stock::move ( made );
		one.memory = sound::set_memory ( );

		return;

	}

	shelf.problem = stock::writer ( ).add ( "the sound set " ).add ( stock::path_name ( one.path ) ).add ( ": " ).add ( why ).take ( );

}

void play::shelf_check ( sound_shelf& shelf ) {

	for ( shelf_set& each : shelf.sets ) {

		os::file_facts facts;
		bool found = os::file_look ( each.path, facts ) == os::file_error::NONE;

		if ( found && ( facts.modified != each.stamp || facts.size != each.size ) )
			shelf_load ( shelf, each );

	}

}

play::shelf_set& play::shelf_find ( sound_shelf& shelf, const stock::text& full ) {

	for ( shelf_set& each : shelf.sets )
		if ( each.path == full )
			return each;

	shelf_set made;

	made.path = full;
	shelf_load ( shelf, made );
	shelf.sets.push ( stock::move ( made ) );

	return shelf.sets.back ( );

}

void play::shelf_pick ( sound_shelf& shelf, const stock::text& root, const stock::text& path, stock::list < sound::set_pick >& out, int32_t depth ) {

	if ( !sound::sets_known ( path ) ) {

		sound::set_pick made;

		made.path = path;
		out.push ( stock::move ( made ) );

		return;

	}

	if ( depth >= SHELF_DEPTH_MOST ) {

		shelf.problem = stock::writer ( ).add ( "the sound set " ).add ( path ).add ( " holds itself, or sets more than 8 deep" ).take ( );

		return;

	}

	shelf_set& one = shelf_find ( shelf, stock::path_is_absolute ( path ) ? path : stock::path_join ( root, path ) );
	stock::list < sound::set_pick > picked;

	sound::sets_pick ( one.made, one.memory, shelf.chance, shelf.choices, picked );

	for ( const sound::set_pick& each : picked ) {

		int32_t first = out.count ( );

		shelf_pick ( shelf, root, each.path, out, depth + 1 );

		for ( int32_t i = first; i < out.count ( ); i++ ) {

			out [ i ].gain *= each.gain;
			out [ i ].pitch *= each.pitch;

		}

	}

}