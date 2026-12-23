#include "play/slots/slots.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/binary/binary.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text play::slots_file ( const stock::text& folder, const stock::text& slot ) {

	return stock::path_join ( folder, stock::writer ( ).add ( slot ).add ( SAVING_EXTENSION ).take ( ) );

}

bool play::slots_keep ( const stock::text& folder, const stock::text& slot, const stock::list < uint8_t >& bytes, stock::text& why ) {

	if ( !saving_slot ( slot ) ) {

		why = "a slot is named with small letters, digits, - and _";

		return false;

	}

	os::file_error error = os::folder_create ( folder );

	if ( error == os::file_error::NONE || error == os::file_error::EXISTS )
		error = os::file_replace ( slots_file ( folder, slot ), bytes );

	if ( error == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "the save " ).add ( slot ).add ( " was not written: " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}

bool play::slots_take ( const stock::text& folder, const stock::text& slot, stock::list < uint8_t >& bytes, stock::text& why ) {

	bytes.clear ( );

	if ( !saving_slot ( slot ) ) {

		why = "a slot is named with small letters, digits, - and _";

		return false;

	}

	os::file_error error = os::file_load ( slots_file ( folder, slot ), bytes );

	if ( error == os::file_error::NONE )
		return true;

	why = error == os::file_error::NOT_FOUND ? stock::writer ( ).add ( "there is no save " ).add ( slot ).take ( ) : stock::writer ( ).add ( "the save " ).add ( slot ).add ( " was not read: " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}

bool play::slots_top ( const stock::text& path, stock::list < uint8_t >& bytes, stock::text& why ) {

	os::file from;
	world::binary_reader reader;
	int64_t got = 0;

	bytes.resize ( SLOTS_START );

	os::file_error error = from.open ( path, os::file_mode::READ, os::file_share::ALL );

	if ( error == os::file_error::NONE )
		error = from.read_at ( 0, bytes.data ( ), SLOTS_START, got );

	if ( error != os::file_error::NONE ) {

		bytes.clear ( );
		why = os::file_error_name ( error );

		return false;

	}

	bytes.cut ( static_cast < int32_t > ( got ) );

	if ( got < SLOTS_START )
		return true;

	reader.bytes = bytes.data ( );
	reader.size = got;
	reader.at = 8;

	int64_t more = stock::min < int64_t > ( world::binary_take_u32 ( reader ), SLOTS_HEAD_MOST );

	bytes.resize ( SLOTS_START + static_cast < int32_t > ( more ) );

	if ( from.read_at ( SLOTS_START, bytes.data ( ) + SLOTS_START, more, got ) != os::file_error::NONE )
		got = 0;

	bytes.cut ( SLOTS_START + static_cast < int32_t > ( got ) );

	return true;

}

bool play::slots_newer ( const slot_entry& a, const slot_entry& b ) {

	return a.modified != b.modified ? a.modified > b.modified : a.name < b.name;

}

void play::slots_list ( const stock::text& folder, stock::list < slot_entry >& out ) {

	stock::list < os::folder_entry > files;
	const int32_t ending = stock::length ( SAVING_EXTENSION );

	out.clear ( );

	if ( os::folder_list ( folder, files ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& file : files ) {

		stock::text slot = file.name.part ( 0, stock::max ( file.name.size ( ) - ending, 0 ) );

		if ( file.folder || !file.name.ends ( SAVING_EXTENSION ) || !saving_slot ( slot ) )
			continue;

		slot_entry& made = out.push ( slot_entry ( ) );
		stock::list < uint8_t > bytes;
		int64_t body = 0;
		uint64_t seal = 0;

		made.name = slot;
		made.size = file.size;
		made.modified = file.modified;

		if ( slots_top ( slots_file ( folder, slot ), bytes, made.problem ) )
			saving_look ( bytes, made.head, body, seal, made.problem );

	}

	stock::sort_stable ( out, slots_newer );

}

bool play::slots_drop ( const stock::text& folder, const stock::text& slot, stock::text& why ) {

	stock::text path = slots_file ( folder, slot );
	os::file_error error = saving_slot ( slot ) ? os::file_rename ( path, stock::writer ( ).add ( path ).add ( SLOTS_ASIDE ).take ( ), true ) : os::file_error::BAD_PATH;

	if ( error == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "the save " ).add ( slot ).add ( " was not deleted: " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}

bool play::slots_restore ( const stock::text& folder, const stock::text& slot, stock::text& why ) {

	stock::text path = slots_file ( folder, slot );
	os::file_error error = saving_slot ( slot ) ? os::file_rename ( stock::writer ( ).add ( path ).add ( SLOTS_ASIDE ).take ( ), path, false ) : os::file_error::BAD_PATH;

	if ( error == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "the save " ).add ( slot ).add ( " was not brought back: " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}