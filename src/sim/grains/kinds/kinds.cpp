#include "sim/grains/kinds/kinds.h"
#include "image/palette/palette.h"
#include "stock/strings/writer/writer.h"

constinit const char* const sim::kinds_starter =
	"lathe grains 1\n"
	"\n"
	"kind \"stone\" solid\n"
	"colors \"#7a7686 #6c6878 #74707f\"\n"
	"weight 2600\n"
	"\n"
	"kind \"wood\" solid\n"
	"colors \"#7a4a2c #6d4126\"\n"
	"weight 600\n"
	"\n"
	"kind \"sand\" powder\n"
	"colors \"#d9b76a #cfa95c #e3c47c\"\n"
	"weight 1600\n"
	"\n"
	"kind \"water\" liquid\n"
	"colors \"#3f74c8\"\n"
	"weight 1000\n"
	"\n"
	"kind \"oil\" liquid\n"
	"colors \"#4a3b2a\"\n"
	"weight 850\n"
	"flow 2\n"
	"\n"
	"kind \"acid\" liquid\n"
	"colors \"#8fd14a\"\n"
	"weight 1100\n"
	"\n"
	"kind \"lava\" liquid\n"
	"colors \"#ff7a2e #ff9440\"\n"
	"weight 2400\n"
	"flow 0.5\n"
	"\n"
	"kind \"steam\" gas\n"
	"colors \"#c8d4e0\"\n"
	"weight 0.6\n"
	"flow 2\n"
	"life 1 3\n"
	"becomes \"water\"\n"
	"\n"
	"kind \"fire\" gas\n"
	"colors \"#ffc65c #ff8a3c\"\n"
	"weight 0.3\n"
	"flow 1.5\n"
	"life 0.2 0.6\n"
	"becomes \"smoke\"\n"
	"\n"
	"kind \"smoke\" gas\n"
	"colors \"#4c4a52\"\n"
	"weight 0.9\n"
	"flow 1.5\n"
	"life 0.5 2\n"
	"\n"
	"meet \"fire\" \"wood\" makes \"fire\" \"fire\" time 0.3\n"
	"meet \"fire\" \"oil\" makes \"fire\" \"fire\" time 0.05\n"
	"meet \"lava\" \"wood\" makes \"lava\" \"fire\" time 0.2\n"
	"meet \"lava\" \"oil\" makes \"lava\" \"fire\" time 0.05\n"
	"meet \"lava\" \"water\" makes \"stone\" \"steam\" time 0\n"
	"meet \"acid\" \"stone\" makes \"air\" \"air\" time 0.5\n"
	"meet \"acid\" \"wood\" makes \"air\" \"air\" time 0.5\n";

const char* sim::kinds_form_name ( kind_form form ) {

	const char* names [ ] = { "solid", "powder", "liquid", "gas" };

	return names [ static_cast < int32_t > ( form ) ];

}

int32_t sim::kinds_find ( const grain_kit& kit, const stock::text& name ) {

	for ( int32_t i = 0; i < kit.kinds.count ( ); i++ )
		if ( kit.kinds [ i ].name == name )
			return i;

	return -1;

}

bool sim::kinds_parse ( const char* letters, int32_t size, grain_kit& out, stock::text& why ) {

	stock::lines_document read;
	grain_kind air;

	out = grain_kit ( );
	air.name = stock::text ( "air" );
	air.form = kind_form::GAS;
	air.weight = KINDS_AIR_WEIGHT;
	out.kinds.push ( air );

	if ( !letters || size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = letters && size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "grains" ) || !version || version->kind != stock::lines_kind::NUMBER || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe grains 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		if ( kinds_line ( read, line, out ) )
			continue;

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( " is not a kind, one of its settings or a meeting" ).get ( ) );

		return false;

	}

	return kinds_check ( out, why );

}

bool sim::kinds_line ( const stock::lines_document& read, int32_t line, grain_kit& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	stock::text texts [ 6 ];
	float numbers [ 9 ] = { };
	bool text [ 9 ] = { };
	bool number [ 9 ] = { };

	if ( count < 2 || count > 9 )
		return false;

	for ( int32_t i = 1; i < count; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i );

		text [ i ] = one->kind == stock::lines_kind::TEXT;
		number [ i ] = one->kind == stock::lines_kind::NUMBER;
		numbers [ i ] = static_cast < float > ( one->number );

		if ( text [ i ] && i < 6 )
			texts [ i ] = stock::text ( stock::lines_letters ( read, one ), one->text_size );

	}

	if ( stock::lines_word_is ( read, line, 0, "kind" ) ) {

		const kind_form forms [ 4 ] = { kind_form::SOLID, kind_form::POWDER, kind_form::LIQUID, kind_form::GAS };
		grain_kind made;

		made.name = texts [ 1 ];

		for ( kind_form form : forms ) {

			if ( count != 3 || !text [ 1 ] || !stock::lines_word_is ( read, line, 2, kinds_form_name ( form ) ) )
				continue;

			made.form = form;
			out.kinds.push ( made );

			return true;

		}

		return false;

	}

	if ( stock::lines_word_is ( read, line, 0, "meet" ) ) {

		grain_meeting made;

		if ( count != 8 || !text [ 1 ] || !text [ 2 ] || !stock::lines_word_is ( read, line, 3, "makes" ) || !text [ 4 ] || !text [ 5 ] || !stock::lines_word_is ( read, line, 6, "time" ) || !number [ 7 ] )
			return false;

		made.one = texts [ 1 ];
		made.other = texts [ 2 ];
		made.one_becomes = texts [ 4 ];
		made.other_becomes = texts [ 5 ];
		made.time = numbers [ 7 ];
		out.meetings.push ( made );

		return true;

	}

	if ( out.kinds.count ( ) < 2 )
		return false;

	grain_kind& last = out.kinds.back ( );

	if ( stock::lines_word_is ( read, line, 0, "colors" ) )
		return count == 2 && text [ 1 ] && image::palette_parse ( texts [ 1 ].get ( ), last.colors );

	if ( stock::lines_word_is ( read, line, 0, "becomes" ) ) {

		last.becomes = texts [ 1 ];

		return count == 2 && text [ 1 ];

	}

	if ( stock::lines_word_is ( read, line, 0, "life" ) ) {

		last.life_least = numbers [ 1 ];
		last.life_most = numbers [ 2 ];

		return count == 3 && number [ 1 ] && number [ 2 ];

	}

	const char* names [ 3 ] = { "weight", "flow", "slip" };
	float* fields [ 3 ] = { &last.weight, &last.flow, &last.slip };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !stock::lines_word_is ( read, line, 0, names [ i ] ) )
			continue;

		*fields [ i ] = numbers [ 1 ];

		return count == 2 && number [ 1 ];

	}

	return false;

}

bool sim::kinds_check ( const grain_kit& kit, stock::text& why ) {

	stock::writer said;

	if ( kit.kinds.count ( ) - 1 > KINDS_MOST )
		said.add ( "it has more than " ).number ( KINDS_MOST ).add ( " kinds" );

	for ( int32_t i = 1; i < kit.kinds.count ( ) && said.empty ( ); i++ ) {

		const grain_kind& one = kit.kinds [ i ];

		if ( one.name.empty ( ) || kinds_find ( kit, one.name ) != i )
			said.add ( "two kinds are named " ).add ( one.name );
		else if ( one.colors.empty ( ) || one.colors.count ( ) > KINDS_COLORS_MOST )
			said.add ( one.name ).add ( " needs from 1 to " ).number ( KINDS_COLORS_MOST ).add ( " colors" );
		else if ( !( one.weight > 0.0f ) || !( one.flow >= 0.0f ) || !( one.slip >= 0.0f && one.slip <= 1.0f ) || !( one.life_least >= 0.0f && one.life_most >= one.life_least ) )
			said.add ( one.name ).add ( " has a weight, flow, slip or life out of range" );
		else if ( !one.becomes.empty ( ) && kinds_find ( kit, one.becomes ) < 0 )
			said.add ( one.name ).add ( " becomes " ).add ( one.becomes ).add ( ", which is not a kind" );

	}

	for ( const grain_meeting& meeting : kit.meetings ) {

		const stock::text* names [ 4 ] = { &meeting.one, &meeting.other, &meeting.one_becomes, &meeting.other_becomes };

		for ( const stock::text* name : names )
			if ( said.empty ( ) && kinds_find ( kit, *name ) < 0 )
				said.add ( "a meeting names " ).add ( *name ).add ( ", which is not a kind" );

		if ( said.empty ( ) && ( meeting.one == "air" || !( meeting.time >= 0.0f ) ) )
			said.add ( "a meeting starts with a kind other than air and takes 0 seconds or more" );

	}

	why = stock::text ( said.get ( ) );

	return said.empty ( );

}