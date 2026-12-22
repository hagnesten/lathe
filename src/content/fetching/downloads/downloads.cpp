#include "content/fetching/downloads/downloads.h"
#include "content/importing/importing.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

content::download::~download ( ) {

	download_end ( *this );

}

bool content::download_begin ( download& of, const wanted_file& wanted ) {

	download_end ( of );
	of.wanted = wanted;
	of.why = stock::text ( );
	of.stop.store ( 0 );
	of.got.store ( 0 );
	of.stage.store ( static_cast < int32_t > ( download_stage::COMING ) );

	if ( of.thread.start ( download_work, &of, os::thread_settings { .name = "download", .priority = os::thread_priority::LOW } ) )
		return true;

	of.why = stock::text ( "no thread could be started for it" );
	of.stage.store ( static_cast < int32_t > ( download_stage::FAILED ) );

	return false;

}

void content::download_end ( download& of ) {

	of.stop.store ( 1 );

	if ( of.thread.started ( ) )
		of.thread.join ( );

	of.file.close ( );

}

void content::download_work ( void* given ) {

	download& of = *static_cast < download* > ( given );
	bool fine = download_run ( of );

	of.file.close ( );
	of.stage.store ( static_cast < int32_t > ( fine ? download_stage::READY : of.stop.load ( ) != 0 ? download_stage::STOPPED : download_stage::FAILED ) );

}

bool content::download_rest ( download& of, int64_t nanoseconds ) {

	int64_t end = os::clock_now ( ) + nanoseconds;

	while ( of.stop.load ( ) == 0 && os::clock_now ( ) < end )
		os::clock_rest ( DOWNLOADS_LOOK );

	return of.stop.load ( ) == 0;

}

bool content::download_run ( download& of ) {

	web_sink sink { &of, download_start, download_take };
	int64_t rest = of.rest;
	int64_t most = 0;
	bool again = true;

	for ( int32_t tries = 0; tries < DOWNLOADS_TRIES; tries++ ) {

		int64_t before = 0;

		if ( !download_resume ( of ) )
			return false;

		before = of.got.load ( );
		most = stock::max ( most, before );
		again = again && ( tries > 0 || before > 0 );

		web_said said = before == of.wanted.size ? web_said::FINE : web_get ( of.wanted.address, before, sink, &of.stop, of.why );

		if ( said == web_said::STOPPED || said == web_said::REFUSED || said == web_said::FULL )
			return false;

		if ( of.got.load ( ) == of.wanted.size ) {

			bool fine = download_finish ( of );

			if ( fine || !again )
				return fine;

			again = false;
			of.why = stock::text ( );

			continue;

		}

		if ( said == web_said::FINE )
			of.why = stock::writer ( ).add ( of.wanted.address ).add ( " has " ).number ( of.got.load ( ) ).add ( " bytes where the game expects " ).number ( of.wanted.size ).take ( );

		if ( of.got.load ( ) > most ) {

			tries = 0;
			rest = of.rest;

			if ( said != web_said::FINE )
				continue;

		}

		if ( said == web_said::FINE )
			return false;

		if ( tries + 1 < DOWNLOADS_TRIES && !download_rest ( of, rest ) )
			return false;

		rest = stock::min ( rest * 2, DOWNLOADS_REST_MOST );

	}

	return false;

}

bool content::download_resume ( download& of ) {

	stock::text path = stock::writer ( ).add ( of.wanted.path ).add ( DOWNLOADS_ENDING ).take ( );
	stock::list < uint8_t > held;
	int64_t size = 0;
	int64_t at = 0;

	of.file.close ( );
	of.sum = stock::sha256 ( );
	of.got.store ( 0 );

	if ( !importing_folders ( stock::path_parent ( path ) ) || of.file.open ( path, os::file_exists ( path ) ? os::file_mode::UPDATE : os::file_mode::CREATE, os::file_share::NONE ) != os::file_error::NONE ) {

		of.why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	if ( of.file.size ( size ) != os::file_error::NONE || size > of.wanted.size )
		size = 0;

	held.resize ( WEB_CHUNK );

	while ( at < size && of.stop.load ( ) == 0 ) {

		int64_t got = 0;

		if ( of.file.read_at ( at, held.data ( ), stock::min ( size - at, static_cast < int64_t > ( WEB_CHUNK ) ), got ) != os::file_error::NONE || got <= 0 )
			break;

		of.sum.add ( held.data ( ), got );
		at += got;

	}

	of.got.store ( at );

	return of.stop.load ( ) == 0 && of.file.truncate ( at ) == os::file_error::NONE;

}

bool content::download_start ( void* given, int64_t from, int64_t size ) {

	download& of = *static_cast < download* > ( given );

	if ( size >= 0 && size != of.wanted.size ) {

		of.why = stock::writer ( ).add ( of.wanted.address ).add ( " has " ).number ( size ).add ( " bytes where the game expects " ).number ( of.wanted.size ).take ( );

		return false;

	}

	if ( from == of.got.load ( ) )
		return true;

	if ( from != 0 ) {

		of.why = stock::writer ( ).add ( of.wanted.address ).add ( " sent another part than the one asked for" ).take ( );

		return false;

	}

	of.sum = stock::sha256 ( );
	of.got.store ( 0 );

	return of.file.truncate ( 0 ) == os::file_error::NONE;

}

bool content::download_take ( void* given, const uint8_t* bytes, int32_t size ) {

	download& of = *static_cast < download* > ( given );
	int64_t at = of.got.load ( );

	if ( at + size > of.wanted.size ) {

		of.why = stock::writer ( ).add ( of.wanted.address ).add ( " sends more than the " ).number ( of.wanted.size ).add ( " bytes the game expects" ).take ( );

		return false;

	}

	if ( of.file.write_at ( at, bytes, size ) != os::file_error::NONE ) {

		of.why = stock::writer ( ).add ( "cannot write " ).add ( of.wanted.path ).add ( "; is the disk full?" ).take ( );

		return false;

	}

	of.sum.add ( bytes, size );
	of.got.store ( at + size );

	return true;

}

bool content::download_finish ( download& of ) {

	stock::text path = stock::writer ( ).add ( of.wanted.path ).add ( DOWNLOADS_ENDING ).take ( );
	uint8_t sum [ DOWNLOADS_SUM ];
	bool flushed = of.file.flush ( ) == os::file_error::NONE;

	of.sum.finish ( sum );
	of.file.close ( );

	if ( !stock::bytes_equal ( sum, of.wanted.sum, DOWNLOADS_SUM ) ) {

		os::file_remove ( path );
		of.why = stock::writer ( ).add ( of.wanted.address ).add ( " is not the file the game was shipped with" ).take ( );

		return false;

	}

	if ( flushed && os::file_rename ( path, of.wanted.path, true ) == os::file_error::NONE )
		return true;

	of.why = stock::writer ( ).add ( "cannot write " ).add ( of.wanted.path ).take ( );

	return false;

}

bool content::download_sum ( const stock::text& path, uint8_t* out, int64_t& size ) {

	os::file file;
	stock::sha256 sum;
	stock::list < uint8_t > held;
	int64_t at = 0;

	if ( file.open ( path, os::file_mode::READ ) != os::file_error::NONE || file.size ( size ) != os::file_error::NONE )
		return false;

	held.resize ( WEB_CHUNK );

	while ( at < size ) {

		int64_t got = 0;

		if ( file.read_at ( at, held.data ( ), stock::min ( size - at, static_cast < int64_t > ( WEB_CHUNK ) ), got ) != os::file_error::NONE || got <= 0 )
			return false;

		sum.add ( held.data ( ), got );
		at += got;

	}

	sum.finish ( out );

	return true;

}

stock::text content::download_sum_text ( const uint8_t* sum ) {

	stock::writer made;

	for ( int32_t i = 0; i < DOWNLOADS_SUM; i++ )
		made.hex ( sum [ i ], 2 );

	return made.take ( );

}

bool content::download_sum_read ( const stock::text& from, uint8_t* out ) {

	if ( from.size ( ) != DOWNLOADS_SUM * 2 )
		return false;

	for ( int32_t i = 0; i < DOWNLOADS_SUM; i++ ) {

		int32_t high = stock::scan_hex_digit ( from [ i * 2 ] );
		int32_t low = stock::scan_hex_digit ( from [ i * 2 + 1 ] );

		if ( high < 0 || low < 0 )
			return false;

		out [ i ] = static_cast < uint8_t > ( high * 16 + low );

	}

	return true;

}