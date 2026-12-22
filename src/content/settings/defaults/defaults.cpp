#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text content::defaults_text ( const stock::list < folder_default >& from ) {

	stock::lines_writer out;

	out.out.add ( DEFAULTS_HEADER ).letter ( '\n' );

	for ( const folder_default& one : from ) {

		stock::lines_word ( out, kinds_name ( one.kind ) );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_text ( out, one.value.get ( ), one.value.size ( ) );
		stock::lines_end ( out );

	}

	return out.out.take ( );

}

bool content::defaults_parse ( const char* letters, int32_t size, stock::list < folder_default >& out ) {

	stock::lines_document read;

	out.clear ( );

	if ( !stock::lines_read ( letters, size, read ) || stock::lines_count ( read ) == 0 )
		return false;

	if ( !stock::lines_heads ( read, "defaults" ) || stock::lines_version ( read ) != 1 )
		return false;

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* kind = stock::lines_token_at ( read, line, 0 );
		const stock::lines_token* name = stock::lines_token_at ( read, line, 1 );
		const stock::lines_token* value = stock::lines_token_at ( read, line, 2 );

		if ( stock::lines_tokens ( read, line ) != 3 || kind->kind != stock::lines_kind::WORD || name->kind != stock::lines_kind::WORD || value->kind != stock::lines_kind::TEXT )
			continue;

		folder_default made;

		made.kind = kinds_named ( stock::lines_letters ( read, kind ), kind->text_size );
		made.name = stock::text ( stock::lines_letters ( read, name ), name->text_size );
		made.value = stock::text ( stock::lines_letters ( read, value ), value->text_size );
		out.push ( stock::move ( made ) );

	}

	return true;

}

bool content::defaults_load ( const stock::text& folder, stock::list < folder_default >& out, stock::text& why ) {

	stock::text path = stock::path_join ( folder, DEFAULTS_FILE );
	stock::list < uint8_t > bytes;
	int64_t size = 0;
	os::file_error looked = os::file_size ( path, size );

	out.clear ( );

	if ( looked == os::file_error::NOT_FOUND )
		return true;

	if ( looked == os::file_error::NONE && size <= DEFAULTS_BYTES_MOST )
		looked = os::file_load ( path, bytes );

	if ( looked == os::file_error::NONE && defaults_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out ) )
		return true;

	why = stock::writer ( ).add ( path ).add ( looked == os::file_error::NONE ? " does not start with " DEFAULTS_HEADER : " cannot be read" ).take ( );

	return false;

}

bool content::defaults_save ( const stock::text& folder, const stock::list < folder_default >& from, stock::text& why ) {

	stock::text path = stock::path_join ( folder, DEFAULTS_FILE );
	stock::text written = defaults_text ( from );
	os::file_error put = from.empty ( ) ? os::file_remove ( path ) : os::file_replace ( path, written.get ( ), written.size ( ) );

	if ( put == os::file_error::NONE || ( from.empty ( ) && put == os::file_error::NOT_FOUND ) )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).add ( ": " ).add ( os::file_error_name ( put ) ).take ( );

	return false;

}

const char* content::defaults_value ( const stock::list < folder_default >& in, asset_kind kind, const char* name ) {

	for ( const folder_default& one : in )
		if ( one.kind == kind && one.name == name )
			return one.value.get ( );

	return "";

}

void content::defaults_set ( stock::list < folder_default >& into, asset_kind kind, const char* name, const char* value ) {

	for ( int32_t i = into.count ( ) - 1; i >= 0; i-- )
		if ( into [ i ].kind == kind && into [ i ].name == name )
			into.remove ( i );

	if ( value [ 0 ] )
		into.push ( folder_default { kind, stock::text ( name ), stock::text ( value ) } );

}

void content::defaults_settle ( const stock::text& root, const stock::text& path, asset_kind kind, stock::list < settled_setting >& out ) {

	sidecar side;
	stock::text why;
	stock::text folder = stock::path_parent ( path );
	stock::text name = stock::path_name ( path );
	int32_t left = 0;

	out.clear ( );

	bool sided = sidecars_load ( path, side, why );

	for ( const known_setting& rule : known_settings ) {

		if ( rule.kind != kind )
			continue;

		settled_setting made;
		const char* own = sided ? sidecars_setting ( side, rule.name, "" ) : "";

		made.rule = &rule;

		if ( known_fits ( rule, own ) ) {

			made.value = stock::text ( own );
			made.from = path;

		} else {

			left++;

		}

		out.push ( stock::move ( made ) );

	}

	for ( int32_t step = 0; step < DEFAULTS_DEEPEST && left > 0 && stock::path_holds ( root, folder ); step++ ) {

		stock::list < folder_default > given;
		stock::list < import_rule > rules;

		defaults_load ( folder, given, why );

		if ( !ruling_is ( path ) )
			ruling_load ( folder, rules, why );

		for ( settled_setting& one : out ) {

			const char* value = one.from.empty ( ) ? ruling_setting ( rules, name, *one.rule ) : "";

			if ( one.from.empty ( ) && !value [ 0 ] )
				value = defaults_value ( given, kind, one.rule->name );

			if ( !known_fits ( *one.rule, value ) )
				continue;

			one.value = stock::text ( value );
			one.from = folder;
			left--;

		}

		folder = stock::path_parent ( folder );

	}

	for ( settled_setting& one : out )
		if ( one.from.empty ( ) )
			one.value = stock::text ( one.rule->options [ 0 ] );

}

stock::text content::defaults_words ( const stock::list < settled_setting >& settled ) {

	stock::writer out;

	for ( const settled_setting& one : settled )
		if ( !( one.value == one.rule->options [ 0 ] ) )
			out.add ( one.rule->name ).letter ( '=' ).add ( one.value ).letter ( ';' );

	return out.take ( );

}