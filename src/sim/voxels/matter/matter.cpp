#include "sim/voxels/matter/matter.h"
#include "image/palette/palette.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const sim::matter_starter =
	"lathe cells 1\n"
	"\n"
	"kind \"concrete\"\n"
	"color \"#8d8c88\"\n"
	"rough 0.9\n"
	"weight 2400\n"
	"strength 3\n"
	"\n"
	"kind \"brick\"\n"
	"color \"#94523c\"\n"
	"rough 0.9\n"
	"weight 1900\n"
	"strength 2\n"
	"\n"
	"kind \"wood\"\n"
	"color \"#8a5f3a\"\n"
	"rough 0.7\n"
	"weight 650\n"
	"strength 1.2\n"
	"\n"
	"kind \"earth\"\n"
	"color \"#5b4632\"\n"
	"rough 1\n"
	"weight 1500\n"
	"strength 0.4\n"
	"\n"
	"kind \"steel\"\n"
	"color \"#9aa0a6\"\n"
	"rough 0.35\n"
	"metal 1\n"
	"weight 7850\n"
	"strength 60\n";

int32_t sim::matter_find ( const matter_kit& kit, const char* name ) {

	for ( int32_t i = 1; i < kit.kinds.count ( ); i++ )
		if ( kit.kinds [ i ].name == name )
			return i;

	return MATTER_NONE;

}

bool sim::matter_parse ( const char* letters, int32_t size, matter_kit& out, stock::text& why ) {

	stock::lines_document read;

	out = matter_kit ( );
	out.kinds.push ( matter ( ) );

	if ( !letters || size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = letters && size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "cells" ) || !version || version->kind != stock::lines_kind::NUMBER || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe cells 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		if ( matter_line ( read, line, out ) )
			continue;

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( " is not a kind or one of its settings" ).get ( ) );

		return false;

	}

	return matter_check ( out, why );

}

bool sim::matter_line ( const stock::lines_document& read, int32_t line, matter_kit& out ) {

	const stock::lines_token* one = stock::lines_token_at ( read, line, 1 );

	if ( stock::lines_tokens ( read, line ) != 2 || !one )
		return false;

	bool said = one->kind == stock::lines_kind::TEXT;
	stock::text name = said ? stock::text ( stock::lines_letters ( read, one ), one->text_size ) : stock::text ( );

	if ( stock::lines_word_is ( read, line, 0, "kind" ) ) {

		matter made;

		made.name = name;
		out.kinds.push ( made );

		return said;

	}

	if ( out.kinds.count ( ) < 2 )
		return false;

	matter& last = out.kinds.back ( );

	bool glows = stock::lines_word_is ( read, line, 0, "glow" );

	if ( glows || stock::lines_word_is ( read, line, 0, "color" ) ) {

		stock::list < uint32_t > colors;

		if ( !said || !image::palette_parse ( name.get ( ), colors ) || colors.count ( ) != 1 )
			return false;

		( glows ? last.glow : last.color ) = colors [ 0 ];

		return true;

	}

	const char* names [ 5 ] = { "rough", "metal", "weight", "strength", "bright" };
	float* fields [ 5 ] = { &last.rough, &last.metal, &last.weight, &last.strength, &last.bright };

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( !stock::lines_word_is ( read, line, 0, names [ i ] ) )
			continue;

		*fields [ i ] = static_cast < float > ( one->number );

		return one->kind == stock::lines_kind::NUMBER;

	}

	return false;

}

bool sim::matter_check ( const matter_kit& kit, stock::text& why ) {

	stock::writer said;

	if ( kit.kinds.count ( ) < 2 )
		said.add ( "it has no kinds" );
	else if ( kit.kinds.count ( ) - 1 > MATTER_MOST )
		said.add ( "it has more than " ).number ( MATTER_MOST ).add ( " kinds" );

	for ( int32_t i = 1; i < kit.kinds.count ( ) && said.empty ( ); i++ ) {

		const matter& one = kit.kinds [ i ];

		if ( one.name.empty ( ) )
			said.add ( "a kind has no name" );
		else if ( matter_find ( kit, one.name.get ( ) ) != i )
			said.add ( "two kinds are named " ).add ( one.name );
		else if ( !( one.weight > 0.0f ) || !( one.strength >= 0.0f && one.strength <= MATTER_STRENGTH_MOST ) || !( one.bright >= 0.0f && one.bright <= MATTER_BRIGHT_MOST ) || !( one.rough >= 0.0f && one.rough <= 1.0f ) || !( one.metal >= 0.0f && one.metal <= 1.0f ) )
			said.add ( one.name ).add ( " has a number out of range" );

	}

	if ( said.empty ( ) )
		return true;

	why = stock::text ( said.get ( ) );

	return false;

}

uint32_t sim::matter_power ( float impulse ) {

	return static_cast < uint32_t > ( stock::clamp ( impulse, 0.0f, MATTER_STRENGTH_MOST ) * MATTER_STRENGTH_SCALE + 0.5f );

}

void sim::matter_strengths ( const matter_kit& kit, uint32_t* out ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( CHUNKS_STORED ); i++ )
		out [ i ] = i > 0 && i < kit.kinds.count ( ) ? matter_power ( kit.kinds [ i ].strength ) : 0;

}