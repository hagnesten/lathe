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

	if ( !stock::lines_heads ( document, "mixer" ) ) {

		why = stock::text ( "line 1: not a Lathe mixer" );

		return false;

	}

	if ( stock::lines_version ( document ) != DESK_VERSION ) {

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

	if ( desk_check ( out, why ) )
		return true;

	desk_start ( out );

	return false;

}

bool sound::desk_check ( const desk& made, stock::text& why ) {

	for ( int32_t b = 0; b < made.buses.count ( ); b++ ) {

		const desk_bus& each = made.buses [ b ];

		for ( const desk_send& one : each.sends ) {

			int32_t to = desk_find ( made, one.to.get ( ) );
			stock::writer said;

			if ( to < 0 )
				said.add ( "line " ).number ( one.line ).add ( ": there is no bus named " ).add ( one.to );
			else if ( desk_reaches ( made, to, b ) )
				said.add ( "line " ).number ( one.line ).add ( ": a send from " ).add ( each.name ).add ( " to " ).add ( one.to ).add ( " would feed " ).add ( each.name ).add ( " back into itself" );

			if ( said.empty ( ) )
				continue;

			why = said.take ( );

			return false;

		}

		for ( const desk_effect& one : each.effects ) {

			if ( one.key.empty ( ) )
				continue;

			int32_t key = desk_find ( made, one.key.get ( ) );
			stock::writer said;

			if ( key < 0 )
				said.add ( "line " ).number ( one.line ).add ( ": there is no bus named " ).add ( one.key );
			else if ( desk_reaches ( made, b, key, true ) )
				said.add ( "line " ).number ( one.line ).add ( ": " ).add ( one.key ).add ( " cannot key an effect on " ).add ( each.name ).add ( ", because it hears " ).add ( each.name );

			if ( said.empty ( ) )
				continue;

			why = said.take ( );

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

	if ( head == "effect" )
		return desk_read_effect ( reader );

	if ( head == "voices" )
		return desk_read_voices ( reader );

	if ( head == "limiter" )
		return desk_read_limiter ( reader );

	if ( head == "mood" )
		return desk_read_mood ( reader );

	return desk_fail ( reader, "a line starts with bus, send, effect, mood, voices or limiter" );

}

bool sound::desk_read_effect ( desk_reader& reader ) {

	desk& into = *reader.into;
	stock::text bus;
	stock::text kind;
	desk_effect made;

	if ( !desk_word ( reader, bus ) || !desk_word ( reader, kind ) )
		return false;

	int32_t at = desk_find ( into, bus.get ( ) );

	if ( at < 0 )
		return desk_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( bus ).add ( " above this line" ).get ( ) );

	made.kind = catalog_named ( kind.get ( ) );

	if ( made.kind == effect_kind::NONE )
		return desk_fail ( reader, stock::writer ( ).add ( "there is no effect named " ).add ( kind ).get ( ) );

	made.name = kind;
	made.line = reader.document->lines [ reader.line ].number;
	catalog_usual ( made.kind, made.values );

	while ( desk_more ( reader ) )
		if ( !desk_read_setting ( reader, made ) )
			return false;

	desk_bus& each = into.buses [ at ];

	if ( desk_find_effect ( each, made.name.get ( ) ) >= 0 )
		return desk_fail ( reader, stock::writer ( ).add ( bus ).add ( " already has an effect named " ).add ( made.name ).add ( "; give this one another with name" ).get ( ) );

	if ( each.effects.count ( ) >= DESK_EFFECTS_MOST )
		return desk_fail ( reader, "a bus has at most 4 effects" );

	each.effects.push ( stock::move ( made ) );

	return true;

}

bool sound::desk_read_setting ( desk_reader& reader, desk_effect& made ) {

	const effect_about& about = catalog_about ( made.kind );

	if ( desk_is ( reader, "off" ) ) {

		reader.token++;
		made.off = true;

		return true;

	}

	if ( desk_is ( reader, "name" ) ) {

		reader.token++;

		if ( !desk_word ( reader, made.name ) )
			return false;

		return desk_name ( made.name ) || desk_fail ( reader, "an effect's name is letters, digits and _, starting with a letter" );

	}

	if ( desk_is ( reader, "key" ) ) {

		reader.token++;

		if ( !about.keyed )
			return desk_fail ( reader, stock::writer ( ).add ( "a " ).add ( about.name ).add ( " takes no key" ).get ( ) );

		return desk_word ( reader, made.key );

	}

	return desk_read_value ( reader, made.kind, about.keyed ? "key, name or off" : "name or off", made.values ) >= 0;

}

int32_t sound::desk_read_value ( desk_reader& reader, effect_kind kind, const char* others, float* values ) {

	const effect_about& about = catalog_about ( kind );
	stock::text word;

	if ( !desk_word ( reader, word ) )
		return -1;

	int32_t which = catalog_parameter ( kind, word.get ( ) );

	if ( which < 0 ) {

		stock::writer said;

		said.add ( "a " ).add ( about.name ).add ( " takes " );

		for ( int32_t p = 0; p < about.count; p++ )
			said.add ( about.parameters [ p ].name ).add ( ", " );

		said.add ( others );
		desk_fail ( reader, said.get ( ) );

		return -1;

	}

	const effect_parameter& one = about.parameters [ which ];
	stock::writer range;

	range.add ( "the " ).add ( about.name ).add ( "'s " ).add ( one.name ).add ( " is from " );
	desk_say ( range, one.least );
	range.add ( " to " );
	desk_say ( range, one.most );

	if ( one.unit [ 0 ] )
		range.letter ( ' ' ).add ( one.unit );

	return desk_number ( reader, one.least, one.most, range.get ( ), values [ which ] ) ? which : -1;

}

bool sound::desk_read_mood ( desk_reader& reader ) {

	desk& into = *reader.into;
	stock::text name;

	if ( !desk_word ( reader, name ) )
		return false;

	int32_t at = desk_find_mood ( into, name.get ( ) );

	if ( desk_is ( reader, "gain" ) || desk_is ( reader, "effect" ) ) {

		if ( at < 0 )
			return desk_fail ( reader, stock::writer ( ).add ( "there is no mood named " ).add ( name ).add ( " above this line" ).get ( ) );

		bool gain = desk_is ( reader, "gain" );

		reader.token++;

		return gain ? desk_read_mood_gain ( reader, into.moods [ at ] ) : desk_read_mood_effect ( reader, into.moods [ at ] );

	}

	if ( !desk_name ( name ) )
		return desk_fail ( reader, "a mood's name is letters, digits and _, starting with a letter" );

	if ( at >= 0 )
		return desk_fail ( reader, stock::writer ( ).add ( "a mood named " ).add ( name ).add ( " is already on the mixer" ).get ( ) );

	if ( into.moods.count ( ) >= DESK_MOODS_MOST )
		return desk_fail ( reader, "a mixer holds at most 64 moods" );

	desk_mood made;

	made.name = name;

	if ( desk_is ( reader, "over" ) ) {

		reader.token++;

		if ( !desk_number ( reader, 0.0f, DESK_MOOD_SECONDS_MOST, "a mood comes in over 0 to 60 seconds", made.seconds ) )
			return false;

	}

	into.moods.push ( stock::move ( made ) );

	return true;

}

bool sound::desk_read_mood_gain ( desk_reader& reader, desk_mood& made ) {

	desk_mood_gain one;

	if ( !desk_word ( reader, one.bus ) )
		return false;

	if ( desk_find ( *reader.into, one.bus.get ( ) ) < 0 )
		return desk_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( one.bus ).add ( " above this line" ).get ( ) );

	for ( const desk_mood_gain& each : made.gains )
		if ( each.bus == one.bus )
			return desk_fail ( reader, stock::writer ( ).add ( "the mood " ).add ( made.name ).add ( " already sets the gain of " ).add ( one.bus ).get ( ) );

	if ( !desk_number ( reader, DESK_SILENT, DESK_LOUDEST, "a gain is in decibels, from -96 to 24", one.decibels ) )
		return false;

	made.gains.push ( stock::move ( one ) );

	return true;

}

bool sound::desk_read_mood_effect ( desk_reader& reader, desk_mood& made ) {

	desk_mood_effect one;

	if ( !desk_word ( reader, one.bus ) || !desk_word ( reader, one.effect ) )
		return false;

	int32_t bus = desk_find ( *reader.into, one.bus.get ( ) );
	int32_t effect = bus < 0 ? -1 : desk_find_effect ( reader.into->buses [ bus ], one.effect.get ( ) );

	if ( effect < 0 )
		return desk_fail ( reader, stock::writer ( ).add ( "there is no effect named " ).add ( one.effect ).add ( " on a bus named " ).add ( one.bus ).add ( " above this line" ).get ( ) );

	for ( const desk_mood_effect& each : made.effects )
		if ( each.bus == one.bus && each.effect == one.effect )
			return desk_fail ( reader, stock::writer ( ).add ( "the mood " ).add ( made.name ).add ( " already sets " ).add ( one.effect ).add ( " on " ).add ( one.bus ).get ( ) );

	effect_kind kind = reader.into->buses [ bus ].effects [ effect ].kind;

	while ( desk_more ( reader ) ) {

		if ( desk_is ( reader, "on" ) || desk_is ( reader, "off" ) ) {

			one.turns = true;
			one.off = desk_is ( reader, "off" );
			reader.token++;

			continue;

		}

		int32_t which = desk_read_value ( reader, kind, "on or off", one.values );

		if ( which < 0 )
			return false;

		one.set [ which ] = true;

	}

	made.effects.push ( stock::move ( one ) );

	return true;

}

void sound::desk_say ( stock::writer& into, float value ) {

	int64_t whole = static_cast < int64_t > ( value );

	if ( static_cast < float > ( whole ) == value )
		into.number ( whole );
	else
		into.real ( value );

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

		} else if ( desk_is ( reader, "heard" ) ) {

			reader.token++;

			if ( !desk_whole ( reader, 1, DESK_HEARD_MOST, "heard is how many voices a bus plays at once, a whole number from 1 to 4096", each.heard ) )
				return false;

		} else {

			return desk_fail ( reader, "a bus takes parent, gain, mute, solo or heard" );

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

	into.mixed_voices = into.mixed_voices < into.voices ? into.mixed_voices : into.voices;

	if ( desk_is ( reader, "mixed" ) ) {

		reader.token++;

		if ( !desk_whole ( reader, 1, into.voices, "the mixed voices are a whole number from 1 to the voices", into.mixed_voices ) )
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

	if ( made.voices != DESK_VOICES || made.mixed_voices != DESK_MIXED_VOICES ) {

		stock::lines_word ( out, "voices" );
		stock::lines_integer ( out, made.voices );
		stock::lines_word ( out, "mixed" );
		stock::lines_integer ( out, made.mixed_voices );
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

		if ( b > 0 || each.decibels != 0.0f || each.mute || each.heard > 0 ) {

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

			if ( each.heard > 0 ) {

				stock::lines_word ( out, "heard" );
				stock::lines_integer ( out, each.heard );

			}

			stock::lines_end ( out );

		}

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

		for ( const desk_effect& one : each.effects )
			desk_write_effect ( each, one, out );

	}

	for ( const desk_mood& one : made.moods )
		desk_write_mood ( made, one, out );

}

void sound::desk_write_mood ( const desk& made, const desk_mood& one, stock::lines_writer& out ) {

	stock::lines_word ( out, "mood" );
	stock::lines_word ( out, one.name.get ( ) );

	if ( one.seconds != DESK_MOOD_SECONDS ) {

		stock::lines_word ( out, "over" );
		stock::lines_number ( out, one.seconds );

	}

	stock::lines_end ( out );

	for ( const desk_mood_gain& each : one.gains ) {

		stock::lines_word ( out, "mood" );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_word ( out, "gain" );
		stock::lines_word ( out, each.bus.get ( ) );
		stock::lines_number ( out, each.decibels );
		stock::lines_end ( out );

	}

	for ( const desk_mood_effect& each : one.effects ) {

		const desk_bus& bus = made.buses [ desk_find ( made, each.bus.get ( ) ) ];
		const effect_about& about = catalog_about ( bus.effects [ desk_find_effect ( bus, each.effect.get ( ) ) ].kind );

		stock::lines_word ( out, "mood" );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_word ( out, "effect" );
		stock::lines_word ( out, each.bus.get ( ) );
		stock::lines_word ( out, each.effect.get ( ) );

		if ( each.turns )
			stock::lines_word ( out, each.off ? "off" : "on" );

		for ( int32_t p = 0; p < about.count; p++ ) {

			if ( !each.set [ p ] )
				continue;

			stock::lines_word ( out, about.parameters [ p ].name );
			stock::lines_number ( out, each.values [ p ] );

		}

		stock::lines_end ( out );

	}

}

int32_t sound::desk_find_mood ( const desk& in, const char* name ) {

	for ( int32_t m = 0; m < in.moods.count ( ); m++ )
		if ( in.moods [ m ].name == name )
			return m;

	return -1;

}

void sound::desk_lay ( desk& onto, const desk_mood& mood ) {

	for ( const desk_mood_gain& one : mood.gains )
		onto.buses [ desk_find ( onto, one.bus.get ( ) ) ].decibels = one.decibels;

	for ( const desk_mood_effect& one : mood.effects ) {

		desk_bus& bus = onto.buses [ desk_find ( onto, one.bus.get ( ) ) ];
		desk_effect& effect = bus.effects [ desk_find_effect ( bus, one.effect.get ( ) ) ];

		if ( one.turns )
			effect.off = one.off;

		for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ )
			if ( one.set [ p ] )
				effect.values [ p ] = one.values [ p ];

	}

}

void sound::desk_write_effect ( const desk_bus& on, const desk_effect& one, stock::lines_writer& out ) {

	const effect_about& about = catalog_about ( one.kind );

	stock::lines_word ( out, "effect" );
	stock::lines_word ( out, on.name.get ( ) );
	stock::lines_word ( out, about.name );

	if ( !( one.name == about.name ) ) {

		stock::lines_word ( out, "name" );
		stock::lines_word ( out, one.name.get ( ) );

	}

	if ( one.off )
		stock::lines_word ( out, "off" );

	for ( int32_t p = 0; p < about.count; p++ ) {

		if ( one.values [ p ] == about.parameters [ p ].usual )
			continue;

		stock::lines_word ( out, about.parameters [ p ].name );
		stock::lines_number ( out, one.values [ p ] );

	}

	if ( !one.key.empty ( ) ) {

		stock::lines_word ( out, "key" );
		stock::lines_word ( out, one.key.get ( ) );

	}

	stock::lines_end ( out );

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

int32_t sound::desk_find_effect ( const desk_bus& in, const char* name ) {

	for ( int32_t e = 0; e < in.effects.count ( ); e++ )
		if ( in.effects [ e ].name == name )
			return e;

	return -1;

}

bool sound::desk_reaches ( const desk& in, int32_t from, int32_t to, bool keys ) {

	int32_t stack [ DESK_BUSES_MOST * ( DESK_SENDS_MOST + DESK_EFFECTS_MOST + 1 ) + 1 ];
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

		if ( !keys )
			continue;

		for ( int32_t b = 0; b < in.buses.count ( ) && b < DESK_BUSES_MOST; b++ )
			for ( const desk_effect& one : in.buses [ b ].effects )
				if ( one.key == each.name )
					stack [ used++ ] = b;

	}

	return false;

}

float sound::desk_gain ( float decibels ) {

	return decibels <= DESK_SILENT ? 0.0f : decibels_to_gain ( decibels );

}

bool sound::desk_same ( const desk& one, const desk& other ) {

	return desk_text ( one ) == desk_text ( other );

}