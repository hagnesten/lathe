#include "sound/mixing/desk/desk.h"
#include "sound/mixing/levels/levels.h"
#include "stock/strings/writer/writer.h"

void sound::desk_start ( desk& made ) {

	made = desk ( );

	desk_bus master;

	master.name = stock::text ( DESK_MASTER );
	made.buses.push ( stock::move ( master ) );

}

bool sound::desk_read ( const char* letters, int32_t size, desk& out, stock::text& why ) {

	stock::lines_document document;
	desk_reader reader;

	desk_start ( out );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "mixer" ) ) {

		why = stock::text ( "line 1: not a Lathe mixer" );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( document, 0, 2 );

	if ( !version || version->kind != stock::lines_kind::NUMBER || version->integer != DESK_VERSION || stock::lines_tokens ( document, 0 ) != 3 ) {

		why = stock::text ( "line 1: a mixer of another version" );

		return false;

	}

	reader.document = &document;
	reader.into = &out;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		bool fine = desk_read_line ( reader );

		if ( fine && desk_more ( reader ) )
			fine = desk_fail ( reader, "more follows than this line takes" );

		if ( !fine ) {

			why = reader.problem;
			desk_start ( out );

			return false;

		}

	}

	for ( int32_t b = 0; b < out.buses.count ( ); b++ ) {

		for ( const desk_send& one : out.buses [ b ].sends ) {

			int32_t to = desk_find ( out, one.to.get ( ) );
			stock::writer said;

			if ( to < 0 )
				said.add ( "line " ).number ( one.line ).add ( ": there is no bus named " ).add ( one.to );
			else if ( desk_reaches ( out, to, b ) )
				said.add ( "line " ).number ( one.line ).add ( ": a send from " ).add ( out.buses [ b ].name ).add ( " to " ).add ( one.to ).add ( " would feed " ).add ( out.buses [ b ].name ).add ( " back into itself" );

			if ( said.empty ( ) )
				continue;

			why = said.take ( );
			desk_start ( out );

			return false;

		}

	}

	return true;

}

bool sound::desk_read_line ( desk_reader& reader ) {

	stock::text head;

	if ( !desk_word ( reader, head ) )
		return false;

	if ( head == "bus" )
		return desk_read_bus ( reader );

	if ( head == "send" )
		return desk_read_send ( reader );

	if ( head == "voices" )
		return desk_read_voices ( reader );

	if ( head == "limiter" )
		return desk_read_limiter ( reader );

	return desk_fail ( reader, "a line starts with bus, send, voices or limiter" );

}

bool sound::desk_read_bus ( desk_reader& reader ) {

	desk& into = *reader.into;
	stock::text name;

	if ( !desk_word ( reader, name ) )
		return false;

	int32_t at = desk_find ( into, name.get ( ) );
	bool master = name == DESK_MASTER;

	if ( !desk_name ( name ) )
		return desk_fail ( reader, "a bus's name is letters, digits and _, starting with a letter" );

	if ( at >= 0 && ( !master || into.buses [ 0 ].line != 0 ) )
		return desk_fail ( reader, stock::writer ( ).add ( "a bus named " ).add ( name ).add ( " is already on the mixer" ).get ( ) );

	if ( !master ) {

		if ( into.buses.count ( ) >= DESK_BUSES_MOST )
			return desk_fail ( reader, "a mixer holds at most 64 buses, the master among them" );

		desk_bus made;

		made.name = name;
		made.parent = stock::text ( DESK_MASTER );
		into.buses.push ( stock::move ( made ) );
		at = into.buses.count ( ) - 1;

	}

	into.buses [ at ].line = reader.document->lines [ reader.line ].number;

	while ( desk_more ( reader ) ) {

		desk_bus& each = into.buses [ at ];

		if ( desk_is ( reader, "parent" ) ) {

			stock::text parent;

			reader.token++;

			if ( !desk_word ( reader, parent ) )
				return false;

			if ( master )
				return desk_fail ( reader, "the master bus has no parent" );

			if ( parent == each.name )
				return desk_fail ( reader, "a bus cannot be its own parent" );

			if ( desk_find ( into, parent.get ( ) ) < 0 )
				return desk_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( parent ).add ( " above this line; a parent comes first" ).get ( ) );

			each.parent = parent;

		} else if ( desk_is ( reader, "gain" ) ) {

			reader.token++;

			if ( !desk_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", each.decibels ) )
				return false;

		} else if ( desk_is ( reader, "mute" ) ) {

			reader.token++;
			each.mute = true;

		} else if ( desk_is ( reader, "solo" ) ) {

			reader.token++;

			if ( master )
				return desk_fail ( reader, "the master bus cannot be soloed" );

			each.solo = true;

		} else {

			return desk_fail ( reader, "a bus takes parent, gain, mute or solo" );

		}

	}

	return true;

}

bool sound::desk_read_send ( desk_reader& reader ) {

	desk& into = *reader.into;
	stock::text from;
	stock::text to;

	if ( !desk_word ( reader, from ) || !desk_word ( reader, to ) )
		return false;

	int32_t at = desk_find ( into, from.get ( ) );

	if ( at < 0 )
		return desk_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( from ).add ( " above this line" ).get ( ) );

	if ( at == 0 )
		return desk_fail ( reader, "the master bus has no sends" );

	if ( from == to )
		return desk_fail ( reader, "a bus cannot send to itself" );

	desk_bus& each = into.buses [ at ];

	for ( const desk_send& one : each.sends )
		if ( one.to == to )
			return desk_fail ( reader, stock::writer ( ).add ( from ).add ( " already sends to " ).add ( to ).get ( ) );

	if ( each.sends.count ( ) >= DESK_SENDS_MOST )
		return desk_fail ( reader, "a bus has at most 4 sends" );

	desk_send made;

	made.to = to;
	made.line = reader.document->lines [ reader.line ].number;

	if ( desk_is ( reader, "level" ) ) {

		reader.token++;

		if ( !desk_number ( reader, DESK_SILENT, DESK_LOUDEST, "a send's level is in decibels, from -96 to 24", made.decibels ) )
			return false;

	}

	each.sends.push ( stock::move ( made ) );

	return true;

}

bool sound::desk_read_voices ( desk_reader& reader ) {

	desk& into = *reader.into;

	if ( !desk_whole ( reader, 1, DESK_VOICES_MOST, "voices is a whole number from 1 to 131071", into.voices ) )
		return false;

	into.real_voices = into.real_voices < into.voices ? into.real_voices : into.voices;

	if ( desk_is ( reader, "real" ) ) {

		reader.token++;

		if ( !desk_whole ( reader, 1, into.voices, "the real voices are a whole number from 1 to the voices", into.real_voices ) )
			return false;

	}

	return true;

}

bool sound::desk_read_limiter ( desk_reader& reader ) {

	desk& into = *reader.into;

	while ( desk_more ( reader ) ) {

		if ( desk_is ( reader, "ceiling" ) ) {

			reader.token++;

			if ( !desk_number ( reader, -24.0f, 0.0f, "the limiter's ceiling is in decibels, from -24 to 0", into.ceiling ) )
				return false;

		} else if ( desk_is ( reader, "release" ) ) {

			reader.token++;

			if ( !desk_number ( reader, 0.001f, 5.0f, "the limiter's release is in seconds, from 0.001 to 5", into.release ) )
				return false;

		} else {

			return desk_fail ( reader, "the limiter takes ceiling or release" );

		}

	}

	return true;

}

bool sound::desk_fail ( desk_reader& reader, const char* what ) {

	int32_t number = reader.document && reader.line < reader.document->lines.count ( ) ? reader.document->lines [ reader.line ].number : 0;

	reader.problem = stock::writer ( ).add ( "line " ).number ( number ).add ( ": " ).add ( what ).take ( );

	return false;

}

bool sound::desk_more ( const desk_reader& reader ) {

	return reader.token < stock::lines_tokens ( *reader.document, reader.line );

}

bool sound::desk_word ( desk_reader& reader, stock::text& out ) {

	const stock::lines_token* token = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != stock::lines_kind::WORD )
		return desk_fail ( reader, token ? "expected a name here" : "the line ends where a name was expected" );

	out = stock::text ( stock::lines_letters ( *reader.document, token ), token->text_size );
	reader.token++;

	return true;

}

bool sound::desk_is ( const desk_reader& reader, const char* word ) {

	return stock::lines_word_is ( *reader.document, reader.line, reader.token, word );

}

bool sound::desk_number ( desk_reader& reader, float least, float most, const char* what, float& out ) {

	const stock::lines_token* token = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != stock::lines_kind::NUMBER || !( token->number >= least ) || !( token->number <= most ) )
		return desk_fail ( reader, what );

	out = static_cast < float > ( token->number );
	reader.token++;

	return true;

}

bool sound::desk_whole ( desk_reader& reader, int32_t least, int32_t most, const char* what, int32_t& out ) {

	const stock::lines_token* token = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	if ( !token || token->kind != stock::lines_kind::NUMBER || !token->whole || token->integer < least || token->integer > most )
		return desk_fail ( reader, what );

	out = static_cast < int32_t > ( token->integer );
	reader.token++;

	return true;

}

void sound::desk_write ( const desk& made, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "mixer" );
	stock::lines_integer ( out, DESK_VERSION );
	stock::lines_end ( out );

	if ( made.voices != DESK_VOICES || made.real_voices != DESK_REAL_VOICES ) {

		stock::lines_word ( out, "voices" );
		stock::lines_integer ( out, made.voices );
		stock::lines_word ( out, "real" );
		stock::lines_integer ( out, made.real_voices );
		stock::lines_end ( out );

	}

	if ( made.ceiling != DESK_CEILING || made.release != DESK_RELEASE ) {

		stock::lines_word ( out, "limiter" );
		stock::lines_word ( out, "ceiling" );
		stock::lines_number ( out, made.ceiling );
		stock::lines_word ( out, "release" );
		stock::lines_number ( out, made.release );
		stock::lines_end ( out );

	}

	for ( int32_t b = 0; b < made.buses.count ( ); b++ ) {

		const desk_bus& each = made.buses [ b ];

		if ( b == 0 && each.decibels == 0.0f && !each.mute )
			continue;

		stock::lines_word ( out, "bus" );
		stock::lines_word ( out, each.name.get ( ) );

		if ( b > 0 && !( each.parent == DESK_MASTER ) ) {

			stock::lines_word ( out, "parent" );
			stock::lines_word ( out, each.parent.get ( ) );

		}

		if ( each.decibels != 0.0f ) {

			stock::lines_word ( out, "gain" );
			stock::lines_number ( out, each.decibels );

		}

		if ( each.mute )
			stock::lines_word ( out, "mute" );

		if ( each.solo )
			stock::lines_word ( out, "solo" );

		stock::lines_end ( out );

		for ( const desk_send& one : each.sends ) {

			stock::lines_word ( out, "send" );
			stock::lines_word ( out, each.name.get ( ) );
			stock::lines_word ( out, one.to.get ( ) );

			if ( one.decibels != 0.0f ) {

				stock::lines_word ( out, "level" );
				stock::lines_number ( out, one.decibels );

			}

			stock::lines_end ( out );

		}

	}

}

stock::text sound::desk_text ( const desk& made ) {

	stock::lines_writer out;

	desk_write ( made, out );

	return out.out.take ( );

}

bool sound::desk_name ( const stock::text& name ) {

	if ( name.empty ( ) )
		return false;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char one = name [ i ];
		bool letter = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' );
		bool digit = one >= '0' && one <= '9';

		if ( !letter && ( i == 0 || ( !digit && one != '_' ) ) )
			return false;

	}

	return true;

}

int32_t sound::desk_find ( const desk& in, const char* name ) {

	for ( int32_t b = 0; b < in.buses.count ( ); b++ )
		if ( in.buses [ b ].name == name )
			return b;

	return -1;

}

bool sound::desk_reaches ( const desk& in, int32_t from, int32_t to ) {

	int32_t stack [ DESK_BUSES_MOST * ( DESK_SENDS_MOST + 1 ) + 1 ];
	bool seen [ DESK_BUSES_MOST ] = { };
	int32_t used = 0;

	stack [ used++ ] = from;

	while ( used > 0 ) {

		int32_t at = stack [ --used ];

		if ( at == to )
			return true;

		if ( at < 0 || at >= in.buses.count ( ) || at >= DESK_BUSES_MOST || seen [ at ] )
			continue;

		seen [ at ] = true;

		const desk_bus& each = in.buses [ at ];

		if ( at > 0 )
			stack [ used++ ] = desk_find ( in, each.parent.get ( ) );

		for ( const desk_send& one : each.sends )
			stack [ used++ ] = desk_find ( in, one.to.get ( ) );

	}

	return false;

}

float sound::desk_gain ( float decibels ) {

	return decibels <= DESK_SILENT ? 0.0f : decibels_to_gain ( decibels );

}

bool sound::desk_same ( const desk& one, const desk& other ) {

	return desk_text ( one ) == desk_text ( other );

}