#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text content::sidecars_path ( const stock::text& source ) {

	return stock::writer ( ).add ( source ).add ( SIDECARS_ENDING ).take ( );

}

bool content::sidecars_sum ( const stock::text& sum ) {

	bool fine = sum.size ( ) == SIDECARS_SUM;

	for ( int32_t i = 0; fine && i < sum.size ( ); i++ )
		fine = ( sum [ i ] >= '0' && sum [ i ] <= '9' ) || ( sum [ i ] >= 'a' && sum [ i ] <= 'f' );

	return fine;

}

bool content::sidecars_is ( const stock::text& path ) {

	return path.ends ( SIDECARS_ENDING ) && path.size ( ) > stock::length ( SIDECARS_ENDING );

}

bool content::sidecars_unfinished ( const stock::text& name ) {

	return name.starts ( SIDECARS_TEMPORARY ) && name.ends ( SIDECARS_TEMPORARY_ENDING );

}

stock::text content::sidecars_source ( const stock::text& path ) {

	return sidecars_is ( path ) ? path.part ( 0, path.size ( ) - stock::length ( SIDECARS_ENDING ) ) : stock::text ( );

}

stock::text content::sidecars_text ( const sidecar& from ) {

	stock::lines_writer out;
	stock::text id = ids_text ( from.id );

	out.out.add ( SIDECARS_HEADER ).letter ( '\n' );
	stock::lines_word ( out, "id" );
	stock::lines_text ( out, id.get ( ), id.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "kind" );
	stock::lines_word ( out, kinds_name ( from.kind ) );
	stock::lines_end ( out );

	if ( !from.apart.empty ( ) ) {

		stock::lines_word ( out, "apart" );
		stock::lines_text ( out, from.apart.get ( ), from.apart.size ( ) );
		stock::lines_integer ( out, from.apart_size );
		stock::lines_end ( out );

	}

	for ( const asset_setting& one : from.settings ) {

		stock::lines_word ( out, "setting" );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_text ( out, one.value.get ( ), one.value.size ( ) );
		stock::lines_end ( out );

	}

	for ( const asset_setting& one : from.notes ) {

		stock::lines_word ( out, "note" );
		stock::lines_text ( out, one.name.get ( ), one.name.size ( ) );
		stock::lines_text ( out, one.value.get ( ), one.value.size ( ) );
		stock::lines_end ( out );

	}

	return stock::text ( out.out.get ( ) );

}

bool content::sidecars_parse ( const char* letters, int32_t size, sidecar& out, stock::text& why ) {

	stock::lines_document read;
	bool named = false;

	out = sidecar ( );

	if ( !letters || size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = letters && size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	if ( !stock::lines_heads ( read, "asset" ) || stock::lines_version ( read ) != 1 ) {

		why = stock::text ( "it does not start with lathe asset 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		int32_t count = stock::lines_tokens ( read, line );
		const stock::lines_token* second = stock::lines_token_at ( read, line, 1 );

		if ( count == 0 )
			continue;

		if ( stock::lines_word_is ( read, line, 0, "id" ) && count == 2 && second && second->kind == stock::lines_kind::TEXT ) {

			if ( !ids_read ( stock::lines_letters ( read, second ), second->text_size, out.id ) ) {

				why = stock::text ( "its id is not 32 hex digits" );

				return false;

			}

			named = true;

		} else if ( stock::lines_word_is ( read, line, 0, "kind" ) && count == 2 && second && second->kind == stock::lines_kind::WORD ) {

			out.kind = kinds_named ( stock::lines_letters ( read, second ), second->text_size );

		} else if ( stock::lines_word_is ( read, line, 0, "apart" ) && count == 3 && second && second->kind == stock::lines_kind::TEXT ) {

			const stock::lines_token* third = stock::lines_token_at ( read, line, 2 );
			stock::text sum ( stock::lines_letters ( read, second ), second->text_size );

			if ( !third || !third->whole || third->integer <= 0 || !sidecars_sum ( sum ) )
				continue;

			out.apart = sum;
			out.apart_size = third->integer;

		} else if ( stock::lines_word_is ( read, line, 0, "setting" ) && count == 3 && second && second->kind == stock::lines_kind::WORD ) {

			const stock::lines_token* third = stock::lines_token_at ( read, line, 2 );
			asset_setting one;

			if ( !third || third->kind != stock::lines_kind::TEXT )
				continue;

			one.name = stock::text ( stock::lines_letters ( read, second ), second->text_size );
			one.value = stock::text ( stock::lines_letters ( read, third ), third->text_size );
			out.settings.push ( one );

		} else if ( stock::lines_word_is ( read, line, 0, "note" ) && count == 3 && second && second->kind == stock::lines_kind::TEXT ) {

			const stock::lines_token* third = stock::lines_token_at ( read, line, 2 );
			asset_setting one;

			if ( !third || third->kind != stock::lines_kind::TEXT || out.notes.count ( ) >= SIDECARS_NOTES_MOST )
				continue;

			one.name = stock::text ( stock::lines_letters ( read, second ), second->text_size );
			one.value = stock::text ( stock::lines_letters ( read, third ), third->text_size );

			if ( sidecars_note_fits ( one.name, one.value ) )
				out.notes.push ( one );

		}

	}

	if ( !named ) {

		why = stock::text ( "it has no id" );

		return false;

	}

	return true;

}

bool content::sidecars_load ( const stock::text& source, sidecar& out, stock::text& why ) {

	stock::text path = sidecars_path ( source );
	stock::list < uint8_t > bytes;
	int64_t size = 0;

	if ( os::file_size ( path, size ) != os::file_error::NONE || size <= 0 || size > SIDECARS_BYTES_MOST || os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return sidecars_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

}

bool content::sidecars_save ( const stock::text& source, const sidecar& from, stock::text& why, bool flushed ) {

	stock::text path = sidecars_path ( source );
	stock::text written = sidecars_text ( from );

	if ( os::file_replace ( path, written.get ( ), written.size ( ), flushed ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	return true;

}

bool content::sidecars_start ( const stock::text& source, sidecar& side, stock::text& why ) {

	stock::text path = sidecars_path ( source );
	stock::text beside = stock::path_join ( stock::path_parent ( path ), stock::writer ( ).add ( SIDECARS_TEMPORARY ).add ( ids_text ( side.id ) ).add ( SIDECARS_TEMPORARY_ENDING ).take ( ) );
	stock::text written = sidecars_text ( side );
	os::file_error put = os::file_save ( beside, written.get ( ), written.size ( ) );

	if ( put == os::file_error::NONE )
		put = os::file_rename ( beside, path );

	if ( put == os::file_error::NONE )
		return true;

	os::file_remove ( beside );

	if ( os::file_exists ( path ) )
		return sidecars_load ( source, side, why );

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

const char* content::sidecars_setting ( const sidecar& from, const char* name, const char* fallback ) {

	for ( const asset_setting& one : from.settings )
		if ( one.name == name )
			return one.value.get ( );

	return fallback;

}

void content::sidecars_set ( sidecar& into, const char* name, const char* value ) {

	sidecars_put ( into.settings, name, value );

}

void content::sidecars_put ( stock::list < asset_setting >& into, const char* name, const char* value ) {

	for ( int32_t i = 0; i < into.count ( ); i++ ) {

		if ( !( into [ i ].name == name ) )
			continue;

		if ( value [ 0 ] )
			into [ i ].value = stock::text ( value );
		else
			into.remove ( i );

		return;

	}

	if ( value [ 0 ] )
		into.push ( asset_setting { stock::text ( name ), stock::text ( value ) } );

}

bool content::sidecars_note_fits ( const stock::text& name, const stock::text& value ) {

	bool fits = !name.empty ( ) && name.size ( ) <= SIDECARS_NOTE_NAME_MOST && value.size ( ) <= SIDECARS_NOTE_MOST;

	for ( int32_t i = 0; fits && i < name.size ( ); i++ )
		fits = static_cast < uint8_t > ( name [ i ] ) > ' ' && name [ i ] != '=' && name [ i ] != 127;

	for ( int32_t i = 0; fits && i < value.size ( ); i++ )
		fits = static_cast < uint8_t > ( value [ i ] ) >= ' ' && value [ i ] != 127;

	return fits;

}