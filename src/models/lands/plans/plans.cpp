#include "models/lands/plans/plans.h"
#include "models/outfits/wearing/wearing.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::lands_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( outfits_bare ( path ) ).get ( ), &LAND_ENDING [ 1 ] );

}

bool models::lands_parse ( const char* letters, int32_t size, land_plan& out, stock::text& why ) {

	stock::lines_document read;

	out = land_plan ( );

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( read, "land" ) || stock::lines_version ( read ) != 1 ) {

		why = stock::text ( "it does not start with lathe land 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		bool fine = true;

		if ( stock::lines_word_is ( read, line, 0, "heights" ) ) {

			fine = stock::lines_words ( read, line, 1, out.heights );

		} else if ( stock::lines_word_is ( read, line, 0, "size" ) ) {

			for ( int32_t i = 0; i < 3; i++ )
				fine = fine && stock::lines_real ( read, line, 1 + i, i == 1 ? 0.0 : LAND_SIZE_LEAST, LAND_SIZE_MOST, out.size [ i ] );

		} else if ( stock::lines_word_is ( read, line, 0, "tiles" ) ) {

			for ( int32_t i = 0; i < 2; i++ ) {

				int64_t count = 1;

				fine = fine && stock::lines_whole ( read, line, 1 + i, 1, LAND_TILES_MOST, count );
				out.tiles [ i ] = static_cast < int32_t > ( count );

			}

		} else if ( stock::lines_word_is ( read, line, 0, "detail" ) ) {

			fine = stock::lines_real ( read, line, 1, 0.0, LAND_DETAIL_MOST, out.detail );

		} else {

			fine = false;

		}

		if ( fine )
			continue;

		why = stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": a land has heights \"picture\", size with three numbers, tiles with two from 1 to " ).number ( LAND_TILES_MOST ).add ( ", and detail in meters" ).take ( );

		return false;

	}

	if ( !out.heights.empty ( ) )
		return true;

	why = stock::text ( "it names no picture of heights" );

	return false;

}

stock::text models::lands_write ( const land_plan& from ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "land" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );
	stock::lines_word ( out, "heights" );
	stock::lines_text ( out, from.heights.get ( ), from.heights.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "size" );

	for ( float one : from.size )
		stock::lines_number ( out, one );

	stock::lines_end ( out );
	stock::lines_word ( out, "tiles" );

	for ( int32_t one : from.tiles )
		stock::lines_integer ( out, one );

	stock::lines_end ( out );
	stock::lines_word ( out, "detail" );
	stock::lines_number ( out, from.detail );
	stock::lines_end ( out );

	return out.out.take ( );

}

bool models::lands_ask ( const stock::text& words, const land_plan& of, land_asked& out, stock::text& why ) {

	out = land_asked ( );

	if ( words.empty ( ) )
		return true;

	stock::text head = stock::writer ( ).add ( LAND_TILE ).letter ( '=' ).take ( );
	int32_t at = head.size ( );
	bool fine = words.starts ( head.get ( ) );

	for ( int32_t i = 0; i < 2 && fine; i++ ) {

		stock::scanned read = stock::scan_number ( words.get ( ) + at, words.size ( ) - at, out.tile [ i ] );

		at += read.used;
		fine = read.fine && out.tile [ i ] >= 0 && out.tile [ i ] < of.tiles [ i ] && ( i == 0 ? at < words.size ( ) && words [ at ] == ',' : at == words.size ( ) );
		at++;

	}

	if ( !fine )
		why = stock::writer ( ).add ( "a tile of this land is named ?tile=0,0 to ?tile=" ).number ( of.tiles [ 0 ] - 1 ).letter ( ',' ).number ( of.tiles [ 1 ] - 1 ).add ( ", not " ).add ( words ).take ( );

	return fine;

}

stock::text models::lands_tile ( const stock::text& path, int32_t column, int32_t row ) {

	return stock::writer ( ).add ( path ).letter ( '?' ).add ( LAND_TILE ).letter ( '=' ).number ( column ).letter ( ',' ).number ( row ).take ( );

}