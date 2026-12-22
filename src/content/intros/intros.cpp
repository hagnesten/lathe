#include "content/intros/intros.h"
#include "content/packs/listing/listing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::intros_add ( stock::list < intro_film >& all, const stock::text& path, bool held, stock::text& why ) {

	stock::text place = stock::path_normalize ( path );

	if ( path.empty ( ) || place == "." || !billet_path_fits ( place ) ) {

		why = stock::writer ( ).add ( "an intro film must be inside the game's folder: " ).add ( path ).take ( );

		return false;

	}

	if ( all.count ( ) >= INTROS_MOST ) {

		why = stock::writer ( ).add ( "a game has at most " ).number ( INTROS_MOST ).add ( " intro films" ).take ( );

		return false;

	}

	all.push ( intro_film { place, held } );

	return true;

}

void content::intros_write ( const stock::list < intro_film >& all, stock::lines_writer& out ) {

	for ( const intro_film& one : all ) {

		stock::lines_word ( out, INTROS_WORD );
		stock::lines_text ( out, one.path.get ( ), one.path.size ( ) );

		if ( one.held )
			stock::lines_word ( out, INTROS_HOLD );

		stock::lines_end ( out );

	}

}

bool content::intros_read ( const stock::lines_document& document, int32_t line, stock::list < intro_film >& all, stock::text& why ) {

	const stock::lines_token* path = stock::lines_token_at ( document, line, 1 );
	int32_t count = stock::lines_tokens ( document, line );
	bool held = stock::lines_word_is ( document, line, 2, INTROS_HOLD );

	if ( !path || path->kind != stock::lines_kind::TEXT || count != ( held ? 3 : 2 ) ) {

		why = stock::text ( "an intro has a film's path in quotes, and the word hold when it cannot be skipped" );

		return false;

	}

	return intros_add ( all, stock::text ( stock::lines_letters ( document, path ), path->text_size ), held, why );

}