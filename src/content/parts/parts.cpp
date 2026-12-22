#include "content/parts/parts.h"
#include "content/packs/listing/listing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::parts_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char one = stock::lower ( name [ i ] );

		if ( ( one < 'a' || one > 'z' ) && ( one < '0' || one > '9' ) && one != '-' && one != '_' )
			return false;

	}

	return !name.empty ( ) && name.size ( ) <= PARTS_NAME_MOST;

}

bool content::parts_add ( stock::list < game_part >& all, const stock::text& name, const stock::text& folder, stock::text& why ) {

	stock::text place = stock::path_normalize ( folder );
	stock::text key = billet_key ( place );

	if ( !parts_named ( name ) ) {

		why = stock::writer ( ).add ( "a part's name has letters, digits, - and _ and at most " ).number ( PARTS_NAME_MOST ).add ( " of them" ).take ( );

		return false;

	}

	if ( place == "." || !billet_path_fits ( place ) ) {

		why = stock::writer ( ).add ( "the part " ).add ( name ).add ( " needs a folder inside the game's folder" ).take ( );

		return false;

	}

	if ( parts_find ( all, name ) >= 0 ) {

		why = stock::writer ( ).add ( "there are two parts named " ).add ( name ).take ( );

		return false;

	}

	for ( const game_part& one : all ) {

		stock::text other = billet_key ( one.folder );

		if ( stock::path_holds ( other, key ) || stock::path_holds ( key, other ) ) {

			why = stock::writer ( ).add ( "the folder of the part " ).add ( name ).add ( " and that of " ).add ( one.name ).add ( " are inside each other" ).take ( );

			return false;

		}

	}

	all.push ( game_part { name, place } );

	return true;

}

stock::text content::parts_name ( const stock::list < game_part >& all, const stock::text& folder ) {

	stock::text last = stock::path_name ( stock::path_normalize ( folder ) );
	stock::writer plain;

	for ( int32_t i = 0; i < last.size ( ) && i < PARTS_NAME_LONG; i++ )
		plain.letter ( parts_named ( last.part ( i, 1 ) ) ? last [ i ] : '-' );

	stock::text start = plain.take ( );
	stock::text name = start;

	for ( int32_t k = 2; parts_find ( all, name ) >= 0; k++ )
		name = stock::writer ( ).add ( start ).letter ( '_' ).number ( k ).take ( );

	return name;

}

int32_t content::parts_find ( const stock::list < game_part >& all, const stock::text& name ) {

	for ( int32_t i = 0; i < all.count ( ); i++ )
		if ( billet_key ( all [ i ].name ) == billet_key ( name ) )
			return i;

	return -1;

}

int32_t content::parts_of ( const stock::list < game_part >& all, const stock::text& relative ) {

	stock::text key = billet_key ( relative );

	for ( int32_t i = 0; i < all.count ( ); i++ )
		if ( stock::path_holds ( billet_key ( all [ i ].folder ), key ) )
			return i;

	return -1;

}

void content::parts_write ( const stock::list < game_part >& all, stock::lines_writer& out ) {

	for ( const game_part& one : all ) {

		stock::lines_word ( out, PARTS_WORD );
		stock::lines_text ( out, one.name.get ( ), one.name.size ( ) );
		stock::lines_text ( out, one.folder.get ( ), one.folder.size ( ) );
		stock::lines_end ( out );

	}

}

bool content::parts_read ( const stock::lines_document& document, int32_t line, stock::list < game_part >& all, stock::text& why ) {

	const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* folder = stock::lines_token_at ( document, line, 2 );

	if ( !name || !folder || name->kind != stock::lines_kind::TEXT || folder->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, line ) != 3 ) {

		why = stock::text ( "a part has a name and a folder, both in quotes" );

		return false;

	}

	return parts_add ( all, stock::text ( stock::lines_letters ( document, name ), name->text_size ), stock::text ( stock::lines_letters ( document, folder ), folder->text_size ), why );

}