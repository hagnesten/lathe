#include "sound/sources/captions/captions.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool sound::captions_known ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), &CAPTIONS_EXTENSION [ 1 ] );

}

stock::text sound::captions_beside ( const stock::text& sound ) {

	stock::text folder = stock::path_parent ( sound );
	stock::text name = stock::writer ( ).add ( stock::path_stem ( sound ) ).add ( CAPTIONS_EXTENSION ).take ( );

	return folder.empty ( ) ? name : stock::path_join ( folder, name );

}

bool sound::captions_read ( const char* letters, int32_t size, caption_file& out, stock::text& why ) {

	stock::lines_document document;
	stock::lines_scan reader;

	out = caption_file ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( document, "captions" ) || stock::lines_version ( document ) != CAPTIONS_VERSION ) {

		why = stock::text ( "line 1: not a Lathe captions file of version 1" );

		return false;

	}

	reader.document = &document;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		if ( captions_read_line ( reader, out ) )
			continue;

		why = reader.problem;
		out = caption_file ( );

		return false;

	}

	return true;

}

bool sound::captions_read_line ( stock::lines_scan& reader, caption_file& out ) {

	caption_line made;
	stock::text word;

	if ( !stock::scan_word ( reader, word ) )
		return false;

	if ( !( word == "speech" ) && !( word == "sound" ) )
		return stock::scan_fail ( reader, "a line starts with speech or sound" );

	made.spoken = word == "speech";

	if ( !stock::lines_words ( *reader.document, reader.line, reader.token, made.key ) || made.key.empty ( ) )
		return stock::scan_fail ( reader, "the text to show follows in quotes, by its name in the string tables" );

	reader.token++;

	if ( out.lines.count ( ) >= CAPTIONS_LINES_MOST )
		return stock::scan_fail ( reader, "a file holds at most 4096 captions" );

	while ( stock::scan_more ( reader ) ) {

		bool fine = false;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		if ( word == "at" ) {

			fine = stock::scan_number ( reader, 0.0f, CAPTIONS_START_MOST, "a caption starts 0 to 36000 seconds into its sound", made.start );

		} else if ( word == "for" ) {

			fine = stock::scan_number ( reader, 0.1f, CAPTIONS_SECONDS_MOST, "a caption stays for 0.1 to 60 seconds", made.seconds );

		} else if ( word == "by" ) {

			fine = stock::lines_words ( *reader.document, reader.line, reader.token, made.speaker ) || stock::scan_fail ( reader, "who speaks follows in quotes" );
			reader.token++;

		} else {

			return stock::scan_fail ( reader, "a caption takes at, for or by" );

		}

		if ( !fine )
			return false;

	}

	out.lines.push ( stock::move ( made ) );

	return true;

}

stock::text sound::captions_text ( const caption_file& made ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "captions" );
	stock::lines_integer ( out, CAPTIONS_VERSION );
	stock::lines_end ( out );

	for ( const caption_line& one : made.lines ) {

		stock::lines_word ( out, one.spoken ? "speech" : "sound" );
		stock::lines_text ( out, one.key.get ( ), one.key.size ( ) );

		if ( one.start > 0.0f ) {

			stock::lines_word ( out, "at" );
			stock::lines_number ( out, one.start );

		}

		if ( one.seconds > 0.0f ) {

			stock::lines_word ( out, "for" );
			stock::lines_number ( out, one.seconds );

		}

		if ( !one.speaker.empty ( ) ) {

			stock::lines_word ( out, "by" );
			stock::lines_text ( out, one.speaker.get ( ), one.speaker.size ( ) );

		}

		stock::lines_end ( out );

	}

	return out.out.take ( );

}