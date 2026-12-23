#include "play/logging/logging.h"
#include "stock/formats/json/json.h"
#include "stock/strings/paths/paths.h"

bool play::logging_open ( log_file& into, const stock::text& path, stock::text& why ) {

	os::file_error error = into.out.open ( path, os::file_mode::CREATE, os::file_share::ALL );

	if ( error != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "the log " ).add ( path ).add ( " cannot be written: " ).add ( os::file_error_name ( error ) ).take ( );

		return false;

	}

	into.records = stock::path_extension ( path ) == LOGGING_RECORDS;
	into.from = nullptr;
	into.written = 0;

	return true;

}

bool play::logging_put ( log_file& into, telling_state& from ) {

	stock::writer lines;

	if ( !into.out.is_open ( ) )
		return true;

	telling_settle ( from );

	if ( into.from != &from ) {

		into.from = &from;
		into.written = 0;

	}

	if ( into.written == from.serial )
		return true;

	logging_since ( from, into.written, lathe::report_level::DETAIL, into.records, lines );
	into.written = from.serial;

	return into.out.write ( lines.get ( ), lines.size ( ) ) == os::file_error::NONE;

}

void play::logging_line ( const telling_line& one, stock::writer& out ) {

	out.add ( "tick " ).number ( one.tick ).add ( ", " ).add ( one.system ).add ( ", " ).add ( telling_level_name ( one.level ) ).add ( ": " ).add ( one.words ).letter ( '\n' );

}

void play::logging_record ( const telling_line& one, stock::writer& out ) {

	stock::json_writer made;

	stock::json_begin_object ( made );
	stock::json_key ( made, "tick" );
	stock::json_write_integer ( made, one.tick );
	stock::json_key ( made, "level" );
	stock::json_write_text ( made, telling_level_name ( one.level ) );
	stock::json_key ( made, "system" );
	stock::json_write_text ( made, one.system.get ( ) );
	stock::json_key ( made, "words" );
	stock::json_write_text ( made, one.words.get ( ) );
	stock::json_end ( made );
	out.add ( made.out.get ( ), made.out.size ( ) ).letter ( '\n' );

}

void play::logging_since ( const telling_state& from, int64_t serial, lathe::report_level least, bool records, stock::writer& out ) {

	int32_t first = from.lines.count ( );

	while ( first > 0 && from.lines [ first - 1 ].serial > serial )
		first--;

	for ( int32_t i = first; i < from.lines.count ( ); i++ ) {

		if ( from.lines [ i ].level < least )
			continue;

		if ( records )
			logging_record ( from.lines [ i ], out );
		else
			logging_line ( from.lines [ i ], out );

	}

}