#include "graphics/compiled/compiled.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "shade/packed/packed.h"
#include "stock/codecs/crc/crc.h"
#include "stock/codecs/packing/packing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

constinit graphics::compiled_state graphics::compiled_now;

constinit const shade::compile_keeper graphics::compiled_keeper = { compiled_find, compiled_add };

int32_t graphics::compiled_at ( const compiled_shelf& shelf, const shade::compile_key& key ) {

	int32_t at = stock::lookup_find ( shelf.at, key.first );

	return at >= 0 && shelf.pieces [ at ].key.second == key.second ? at : -1;

}

bool graphics::compiled_find ( const shade::compile_key& key, shade::result& into ) {

	os::lock_hold hold ( compiled_now.lock );
	int32_t at = compiled_now.shelf ? compiled_at ( *compiled_now.shelf, key ) : -1;

	if ( at < 0 )
		return false;

	compiled_piece& piece = compiled_now.shelf->pieces [ at ];

	if ( !shade::packed_read ( piece.bytes.data ( ), piece.bytes.count ( ), into ) )
		return false;

	piece.idle = 0;
	compiled_now.shelf->found++;

	return true;

}

void graphics::compiled_add ( const shade::compile_key& key, const shade::result& from ) {

	compiled_piece piece;

	piece.key = key;
	shade::packed_write ( from, piece.bytes );

	os::lock_hold hold ( compiled_now.lock );

	if ( !compiled_now.shelf )
		return;

	int32_t at = stock::lookup_find ( compiled_now.shelf->at, key.first );

	compiled_now.shelf->made++;

	if ( at >= 0 ) {

		compiled_now.shelf->pieces [ at ] = stock::move ( piece );

		return;

	}

	stock::lookup_set ( compiled_now.shelf->at, key.first, compiled_now.shelf->pieces.count ( ) );
	compiled_now.shelf->pieces.push ( stock::move ( piece ) );

}

bool graphics::compiled_program ( compiled_head& head ) {

	stock::text program;
	os::file_facts facts;

	if ( os::program_path ( program ) != os::file_error::NONE || os::file_look ( program, facts ) != os::file_error::NONE )
		return false;

	head.program_size = facts.size;
	head.program_modified = facts.modified;

	return true;

}

bool graphics::compiled_read ( compiled_shelf& shelf ) {

	stock::list < uint8_t > file;
	compiled_head head;
	compiled_head own;

	if ( !compiled_program ( own ) || os::file_load ( shelf.path, file ) != os::file_error::NONE || file.count ( ) < static_cast < int32_t > ( sizeof ( head ) ) )
		return false;

	stock::bytes_copy ( &head, file.data ( ), sizeof ( head ) );

	const uint8_t* body = file.data ( ) + sizeof ( head );

	if ( head.mark != COMPILED_MARK || head.version != COMPILED_VERSION || head.program_size != own.program_size || head.program_modified != own.program_modified || head.bytes != file.count ( ) - static_cast < int32_t > ( sizeof ( head ) ) || head.sum != stock::crc32 ( body, head.bytes ) )
		return false;

	stock::pack_reader from ( body, head.bytes );

	while ( from.left_bytes ( ) > 0 ) {

		compiled_piece piece;

		piece.key.first = from.u64 ( );
		piece.key.second = from.u64 ( );
		piece.idle = static_cast < int32_t > ( from.u32 ( ) );

		uint32_t size = from.u32 ( );

		if ( from.failed || size > static_cast < uint32_t > ( from.left_bytes ( ) ) )
			return false;

		piece.bytes.resize ( static_cast < int32_t > ( size ) );

		if ( !from.raw ( piece.bytes.data ( ), static_cast < int32_t > ( size ) ) )
			return false;

		stock::lookup_set ( shelf.at, piece.key.first, shelf.pieces.count ( ) );
		shelf.pieces.push ( stock::move ( piece ) );

	}

	return true;

}

void graphics::compiled_open ( const stock::text& folder ) {

	os::lock_hold hold ( compiled_now.lock );

	if ( compiled_now.shelf )
		return;

	compiled_now.shelf = stock::create < compiled_shelf > ( );
	compiled_now.shelf->path = stock::path_join ( folder, COMPILED_FILE );
	compiled_read ( *compiled_now.shelf );
	shade::keeper_now = &compiled_keeper;

}

void graphics::compiled_told ( int32_t& found, int32_t& made ) {

	os::lock_hold hold ( compiled_now.lock );

	found = compiled_now.shelf ? compiled_now.shelf->found : 0;
	made = compiled_now.shelf ? compiled_now.shelf->made : 0;

}

bool graphics::compiled_write ( const compiled_shelf& shelf ) {

	stock::pack_writer body;
	stock::list < uint8_t > file;
	compiled_head head;

	if ( shelf.path.empty ( ) || shelf.made == 0 || !compiled_program ( head ) || !os::folder_ready ( stock::path_parent ( shelf.path ) ) )
		return false;

	for ( const compiled_piece& piece : shelf.pieces ) {

		if ( piece.idle >= COMPILED_IDLE_MOST || static_cast < int64_t > ( body.byte_count ( ) ) + piece.bytes.count ( ) > COMPILED_BYTES_MOST )
			continue;

		body.u64 ( piece.key.first );
		body.u64 ( piece.key.second );
		body.u32 ( static_cast < uint32_t > ( piece.idle + 1 ) );
		body.u32 ( static_cast < uint32_t > ( piece.bytes.count ( ) ) );
		body.raw ( piece.bytes.data ( ), piece.bytes.count ( ) );

	}

	body.finish ( );
	head.bytes = body.bytes.count ( );
	head.sum = stock::crc32 ( body.bytes.data ( ), head.bytes );
	file.add ( reinterpret_cast < const uint8_t* > ( &head ), sizeof ( head ) );
	file.add ( body.bytes.data ( ), body.bytes.count ( ) );

	return os::file_replace ( shelf.path, file ) == os::file_error::NONE;

}

void graphics::compiled_close ( ) {

	os::lock_hold hold ( compiled_now.lock );

	shade::keeper_now = nullptr;

	if ( !compiled_now.shelf )
		return;

	compiled_write ( *compiled_now.shelf );
	stock::destroy ( compiled_now.shelf );
	compiled_now.shelf = nullptr;

}