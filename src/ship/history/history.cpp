#include "ship/history/history.h"
#include "content/cooking/cache/cache.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/basics/basics.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void ship::history_write ( const history_ship& one, stock::text& out ) {

	stock::lines_writer to;

	stock::lines_word ( to, "lathe" );
	stock::lines_word ( to, "ship" );
	stock::lines_integer ( to, 1 );
	stock::lines_end ( to );
	stock::lines_word ( to, "name" );
	stock::lines_text ( to, one.name.get ( ), one.name.size ( ) );
	stock::lines_end ( to );

	if ( one.server ) {

		stock::lines_word ( to, "server" );
		stock::lines_end ( to );

	}

	stock::lines_word ( to, "made" );
	stock::lines_integer ( to, one.made );
	stock::lines_number ( to, one.seconds );
	stock::lines_end ( to );

	for ( const history_step& step : one.steps ) {

		stock::lines_word ( to, "step" );
		stock::lines_text ( to, step.name.get ( ), step.name.size ( ) );
		stock::lines_number ( to, step.seconds );
		stock::lines_end ( to );

	}

	for ( const history_file& file : one.files ) {

		stock::lines_word ( to, file.inside ? "packed" : "file" );
		stock::lines_text ( to, file.path.get ( ), file.path.size ( ) );
		stock::lines_integer ( to, file.size );

		if ( file.inside )
			stock::lines_integer ( to, file.packed );

		stock::lines_end ( to );

	}

	out = to.out.take ( );

}

bool ship::history_read ( const char* letters, int32_t size, history_ship& out, stock::text& why ) {

	stock::lines_document read;

	out = history_ship ( );

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	if ( stock::lines_count ( read ) < 1 || stock::lines_count ( read ) > HISTORY_LINES_MOST || !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "ship" ) ) {

		why = stock::text ( "this is not the record of a ship" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* first = stock::lines_token_at ( read, line, 1 );
		const stock::lines_token* second = stock::lines_token_at ( read, line, 2 );
		const stock::lines_token* third = stock::lines_token_at ( read, line, 3 );
		bool named = first && first->kind == stock::lines_kind::TEXT;
		bool counted = second && second->kind == stock::lines_kind::NUMBER && second->number >= 0.0;
		bool inside = stock::lines_word_is ( read, line, 0, "packed" );
		stock::text text = named ? stock::text ( stock::lines_letters ( read, first ), first->text_size ) : stock::text ( );
		bool fine = true;

		if ( stock::lines_word_is ( read, line, 0, "name" ) ) {

			fine = named;
			out.name = text;

		} else if ( stock::lines_word_is ( read, line, 0, "server" ) ) {

			out.server = true;

		} else if ( stock::lines_word_is ( read, line, 0, "made" ) ) {

			fine = first && first->kind == stock::lines_kind::NUMBER && first->whole && counted;
			out.made = fine ? first->integer : 0;
			out.seconds = fine ? second->number : 0.0;

		} else if ( stock::lines_word_is ( read, line, 0, "step" ) ) {

			fine = named && counted;

			if ( fine )
				out.steps.push ( history_step { text, second->number } );

		} else if ( inside || stock::lines_word_is ( read, line, 0, "file" ) ) {

			fine = named && counted && second->whole && ( !inside || ( third && third->kind == stock::lines_kind::NUMBER && third->whole && third->integer >= 0 ) );

			if ( fine )
				out.files.push ( history_file { text, second->integer, inside ? third->integer : 0, inside } );

			if ( fine && !inside )
				out.total += second->integer;

		}

		if ( fine )
			continue;

		why = stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( " does not read" ).take ( );

		return false;

	}

	return true;

}

bool ship::history_keep ( const stock::text& content, const history_ship& one, stock::text& why ) {

	stock::list < history_place > there;
	stock::text folder = stock::path_join ( content, HISTORY_FOLDER );
	stock::text path = stock::path_join ( folder, stock::writer ( ).hex ( static_cast < uint64_t > ( one.made ), 16 ).add ( one.server ? HISTORY_SERVER : HISTORY_ENDING ).take ( ) );
	stock::text written;

	history_write ( one, written );

	if ( os::folder_create ( folder ) != os::file_error::NONE || os::file_replace ( path, written.get ( ), written.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	content::cache_ignore ( folder );
	history_list ( content, there );

	for ( int32_t i = HISTORY_KEPT; i < there.count ( ); i++ )
		os::file_remove ( there [ i ].path );

	return true;

}

void ship::history_list ( const stock::text& content, stock::list < history_place >& out ) {

	stock::list < os::folder_entry > entries;
	stock::text folder = stock::path_join ( content, HISTORY_FOLDER );

	out.clear ( );

	if ( os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : entries ) {

		bool server = one.name.ends ( HISTORY_SERVER );
		stock::text digits = one.name.part ( 0, one.name.size ( ) - stock::length ( server ? HISTORY_SERVER : HISTORY_ENDING ) );
		uint64_t made = 0;
		bool plain = digits.size ( ) == 16;

		for ( int32_t i = 0; plain && i < 16; i++ ) {

			char letter = digits [ i ];
			bool number = letter >= '0' && letter <= '9';

			plain = number || ( letter >= 'a' && letter <= 'f' ) || ( letter >= 'A' && letter <= 'F' );
			made = made * 16 + static_cast < uint64_t > ( number ? letter - '0' : ( letter | 32 ) - 'a' + 10 );

		}

		if ( plain && !one.folder && one.name.ends ( HISTORY_ENDING ) )
			out.push ( history_place { stock::path_join ( folder, one.name ), static_cast < int64_t > ( made ), server } );

	}

	stock::sort_stable ( out, [ ] ( const history_place& a, const history_place& b ) { return a.made > b.made; } );

}

bool ship::history_open ( const history_place& place, history_ship& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( place.path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( place.path ).take ( );

		return false;

	}

	stock::text problem;

	if ( history_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, problem ) )
		return true;

	why = stock::writer ( ).add ( place.path ).add ( ": " ).add ( problem ).take ( );

	return false;

}

int64_t ship::history_weight ( const history_file& one ) {

	return one.inside ? one.packed : one.size;

}

void ship::history_compare ( const history_ship& before, const history_ship& now, stock::list < history_change >& out ) {

	stock::table < stock::text, int32_t > places;

	out.clear ( );

	for ( int32_t round = 0; round < 2; round++ ) {

		for ( const history_file& one : round ? now.files : before.files ) {

			stock::text key = stock::writer ( ).add ( one.inside ? "/" : "" ).add ( one.path ).take ( );
			const int32_t* known = places.find ( key );
			int32_t at = known ? *known : out.count ( );

			if ( !known ) {

				places.set ( key, at );
				history_change& fresh = out.push ( history_change ( ) );

				fresh.path = one.path;
				fresh.inside = one.inside;

			}

			history_change& change = out [ at ];

			( round ? change.now : change.before ) = history_weight ( one );
			( round ? change.has : change.had ) = true;

		}

	}

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
		if ( out [ i ].had && out [ i ].has && out [ i ].before == out [ i ].now )
			out.remove ( i );

	stock::sort_stable ( out, [ ] ( const history_change& a, const history_change& b ) { return stock::abs ( a.now - a.before ) > stock::abs ( b.now - b.before ); } );

}