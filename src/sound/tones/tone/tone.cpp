#include "sound/tones/tone/tone.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const sound::tone_about sound::tone_abouts [ TONE_KINDS ] = {

	{ "sine", "Sine", "One pure tone; turn shifts it by whole rounds, for frequency modulation", 3, { { "pitch", -TONE_HERTZ_MOST, TONE_HERTZ_MOST, 440.0f }, { "turn", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "triangle", "Triangle", "A soft tone of odd overtones", 3, { { "pitch", -TONE_HERTZ_MOST, TONE_HERTZ_MOST, 440.0f }, { "turn", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "saw", "Saw", "A bright tone with every overtone", 2, { { "pitch", 0.0f, TONE_HERTZ_MOST, 440.0f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "square", "Square", "A hollow tone; width is the part of a round it spends high", 3, { { "pitch", 0.0f, TONE_HERTZ_MOST, 440.0f }, { "width", 0.01f, 0.99f, 0.5f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "wave", "Wave", "A tone with overtones of your own, from a wave of this file", 3, { { "pitch", -TONE_HERTZ_MOST, TONE_HERTZ_MOST, 440.0f }, { "turn", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "noise", "Noise", "Hiss with every pitch as loud", 1, { { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "grains", "Grains", "Short pieces of a sound file laid over each other", 6, { { "place", 0.0f, 1.0f, 0.0f }, { "spread", 0.0f, 10.0f, 0.0f }, { "size", 0.001f, 1.0f, 0.08f }, { "rate", 0.1f, 1000.0f, 25.0f }, { "pitch", 0.01f, 16.0f, 1.0f }, { "level", -TONE_LEVEL_MOST, TONE_LEVEL_MOST, 1.0f } } },
	{ "steps", "Steps", "A new random number so many times a second", 3, { { "rate", 0.0f, 1000.0f, 4.0f }, { "least", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "most", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 1.0f } } },
	{ "line", "Line", "A straight way from one number to another", 3, { { "from", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 1.0f }, { "to", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "seconds", 0.0f, TONE_SECONDS_MOST, 1.0f } } },
	{ "envelope", "Envelope", "Rises, holds, falls to a level and leaves at the tone's end", 5, { { "attack", 0.0f, TONE_SECONDS_MOST, 0.005f }, { "hold", 0.0f, TONE_SECONDS_MOST, 0.0f }, { "decay", 0.0f, TONE_SECONDS_MOST, 0.2f }, { "sustain", 0.0f, 1.0f, 0.0f }, { "release", 0.0f, TONE_SECONDS_MOST, 0.05f } } },
	{ "lowpass", "Low pass", "Dulls what is above cut", 3, { { "in", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "cut", 10.0f, TONE_HERTZ_MOST, 1000.0f }, { "sharp", 0.3f, 40.0f, 0.707f } } },
	{ "highpass", "High pass", "Thins what is below cut", 3, { { "in", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "cut", 10.0f, TONE_HERTZ_MOST, 1000.0f }, { "sharp", 0.3f, 40.0f, 0.707f } } },
	{ "bandpass", "Band pass", "Keeps what is near cut", 3, { { "in", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "cut", 10.0f, TONE_HERTZ_MOST, 1000.0f }, { "sharp", 0.3f, 40.0f, 2.0f } } },
	{ "mix", "Mix", "Adds four inputs and turns the sum by level", 5, { { "a", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "b", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "c", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "d", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "level", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 1.0f } } },
	{ "bend", "Bend", "Presses loud parts flat, which adds overtones", 2, { { "in", -TONE_NUMBER_MOST, TONE_NUMBER_MOST, 0.0f }, { "drive", 0.0f, 1000.0f, 2.0f } } }

};

bool sound::tone_known ( const stock::text& path ) {

	return path.ends ( TONE_EXTENSION );

}

sound::tone_node sound::tone_fresh ( tone_kind kind, const stock::text& name ) {

	const tone_about& about = tone_abouts [ static_cast < int32_t > ( kind ) ];
	tone_node made;

	made.name = name;
	made.kind = kind;

	for ( int32_t i = 0; i < about.count; i++ )
		made.inputs [ i ].plus = about.inputs [ i ].usual;

	return made;

}

int32_t sound::tone_find ( const tone& in, const char* name ) {

	for ( int32_t n = 0; n < in.nodes.count ( ); n++ )
		if ( in.nodes [ n ].name == name )
			return n;

	return -1;

}

int32_t sound::tone_find_knob ( const tone& in, const char* name ) {

	for ( int32_t k = 0; k < in.knobs.count ( ); k++ )
		if ( in.knobs [ k ].name == name )
			return k;

	return -1;

}

int32_t sound::tone_find_wave ( const tone& in, const char* name ) {

	for ( int32_t w = 0; w < in.waves.count ( ); w++ )
		if ( in.waves [ w ].name == name )
			return w;

	return -1;

}

bool sound::tone_taken ( const tone& in, const char* name ) {

	return tone_find ( in, name ) >= 0 || tone_find_knob ( in, name ) >= 0 || tone_find_wave ( in, name ) >= 0;

}

bool sound::tone_read ( const char* letters, int32_t size, tone& out, stock::text& why ) {

	stock::lines_document document;
	stock::lines_scan reader;

	out = tone ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( document, 0, 2 );

	if ( !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "tone" ) || !version || version->integer != TONE_VERSION ) {

		why = stock::text ( "line 1: not a Lathe tone of version 1" );

		return false;

	}

	reader.document = &document;

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		bool fine = tone_read_line ( reader, out );

		if ( fine && stock::scan_more ( reader ) )
			fine = stock::scan_fail ( reader, "more follows than this line takes" );

		if ( fine )
			continue;

		why = reader.problem;
		out = tone ( );

		return false;

	}

	return true;

}

bool sound::tone_read_line ( stock::lines_scan& reader, tone& out ) {

	stock::text head;

	if ( !stock::scan_word ( reader, head ) )
		return false;

	if ( head == "length" )
		return stock::scan_number ( reader, 0.0f, TONE_SECONDS_MOST, "a length is in seconds, from 0 for no end to 600", out.seconds );

	if ( head == "knob" )
		return tone_read_knob ( reader, out );

	if ( head == "wave" )
		return tone_read_wave ( reader, out );

	if ( head == "node" )
		return tone_read_node ( reader, out );

	if ( head == "out" )
		return tone_read_out ( reader, out );

	return stock::scan_fail ( reader, "a line starts with length, knob, wave, node or out" );

}

bool sound::tone_read_name ( stock::lines_scan& reader, const tone& in, stock::text& out ) {

	if ( !stock::scan_word ( reader, out ) )
		return false;

	return !tone_taken ( in, out.get ( ) ) || stock::scan_fail ( reader, "that name is taken" );

}

bool sound::tone_read_knob ( stock::lines_scan& reader, tone& out ) {

	const char* what = "a knob is a name and its usual number, then from the least to the most";
	tone_knob made;

	if ( out.knobs.count ( ) >= BLOCK_KNOBS_MOST )
		return stock::scan_fail ( reader, "a tone has at most 8 knobs" );

	if ( !tone_read_name ( reader, out, made.name ) || !stock::scan_number ( reader, -TONE_NUMBER_MOST, TONE_NUMBER_MOST, what, made.usual ) )
		return false;

	if ( stock::scan_is ( reader, "from" ) ) {

		reader.token++;

		if ( !stock::scan_number ( reader, -TONE_NUMBER_MOST, TONE_NUMBER_MOST, what, made.least ) || !stock::scan_is ( reader, "to" ) )
			return stock::scan_fail ( reader, what );

		reader.token++;

		if ( !stock::scan_number ( reader, -TONE_NUMBER_MOST, TONE_NUMBER_MOST, what, made.most ) )
			return false;

	}

	if ( !( made.least < made.most ) || made.usual < made.least || made.usual > made.most )
		return stock::scan_fail ( reader, "a knob's usual number is between its least and its most" );

	out.knobs.push ( stock::move ( made ) );

	return true;

}

bool sound::tone_read_wave ( stock::lines_scan& reader, tone& out ) {

	tone_wave made;

	if ( out.waves.count ( ) >= TONE_WAVES_MOST )
		return stock::scan_fail ( reader, "a tone has at most 8 waves" );

	if ( !tone_read_name ( reader, out, made.name ) )
		return false;

	while ( stock::scan_more ( reader ) ) {

		float part = 0.0f;

		if ( made.parts.count ( ) >= TONE_PARTS_MOST )
			return stock::scan_fail ( reader, "a wave has at most 64 overtones" );

		if ( !stock::scan_number ( reader, -TONE_LEVEL_MOST, TONE_LEVEL_MOST, "an overtone's level is from -8 to 8", part ) )
			return false;

		made.parts.push ( part );

	}

	if ( made.parts.empty ( ) )
		return stock::scan_fail ( reader, "a wave is a name and the level of each overtone" );

	out.waves.push ( stock::move ( made ) );

	return true;

}

bool sound::tone_read_node ( stock::lines_scan& reader, tone& out ) {

	stock::text name;
	int32_t kind = -1;

	if ( out.nodes.count ( ) >= TONE_NODES_MOST )
		return stock::scan_fail ( reader, "a tone has at most 64 nodes" );

	if ( !tone_read_name ( reader, out, name ) )
		return false;

	for ( int32_t k = 0; k < TONE_KINDS; k++ )
		if ( stock::scan_is ( reader, tone_abouts [ k ].name ) )
			kind = k;

	if ( kind < 0 )
		return stock::scan_fail ( reader, "there is no node of that kind" );

	const tone_about& about = tone_abouts [ kind ];
	tone_node made = tone_fresh ( static_cast < tone_kind > ( kind ), name );

	reader.token++;

	if ( made.kind == tone_kind::WAVE && ( !stock::scan_word ( reader, made.from ) || tone_find_wave ( out, made.from.get ( ) ) < 0 ) )
		return stock::scan_fail ( reader, "a wave node names a wave from a line above" );

	if ( made.kind == tone_kind::GRAINS && !stock::scan_file ( reader, made.from ) )
		return false;

	while ( stock::scan_more ( reader ) ) {

		stock::text word;
		int32_t input = -1;

		if ( !stock::scan_word ( reader, word ) )
			return false;

		if ( word == "at" ) {

			if ( !stock::scan_number ( reader, -TONE_PLACE_MOST, TONE_PLACE_MOST, "at is where the node is drawn, across and down", made.x ) || !stock::scan_number ( reader, -TONE_PLACE_MOST, TONE_PLACE_MOST, "at is where the node is drawn, across and down", made.y ) )
				return false;

			continue;

		}

		for ( int32_t i = 0; i < about.count; i++ )
			if ( word == about.inputs [ i ].name )
				input = i;

		if ( input < 0 )
			return stock::scan_fail ( reader, "this kind of node has no input of that name" );

		if ( !tone_read_input ( reader, out, about.inputs [ input ], made.inputs [ input ] ) )
			return false;

	}

	out.nodes.push ( stock::move ( made ) );

	return true;

}

bool sound::tone_read_input ( stock::lines_scan& reader, const tone& in, const tone_input_about& about, tone_input& out ) {

	const stock::lines_token* token = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	out = tone_input ( );

	if ( !token || token->kind == stock::lines_kind::NUMBER )
		return stock::scan_number ( reader, about.least, about.most, "an input is a number in its range, or the name of a knob or of a node above", out.plus );

	if ( !stock::scan_word ( reader, out.source ) )
		return false;

	if ( tone_find ( in, out.source.get ( ) ) < 0 && tone_find_knob ( in, out.source.get ( ) ) < 0 )
		return stock::scan_fail ( reader, "an input takes a knob or a node from a line above" );

	if ( stock::scan_is ( reader, "times" ) ) {

		reader.token++;

		if ( !stock::scan_number ( reader, -TONE_NUMBER_MOST, TONE_NUMBER_MOST, "times is a number from -1000000 to 1000000", out.times ) )
			return false;

	}

	if ( !stock::scan_is ( reader, "plus" ) )
		return true;

	reader.token++;

	return stock::scan_number ( reader, -TONE_NUMBER_MOST, TONE_NUMBER_MOST, "plus is a number from -1000000 to 1000000", out.plus );

}

bool sound::tone_read_out ( stock::lines_scan& reader, tone& out ) {

	for ( int32_t c = 0; c < 2 && stock::scan_more ( reader ); c++ )
		if ( !stock::scan_word ( reader, out.out [ c ] ) || tone_find ( out, out.out [ c ].get ( ) ) < 0 )
			return stock::scan_fail ( reader, "out is a node from a line above, or one for the left and one for the right" );

	return !out.out [ 0 ].empty ( ) || stock::scan_fail ( reader, "out is a node from a line above, or one for the left and one for the right" );

}

stock::text sound::tone_write ( const tone& from ) {

	stock::lines_writer to;

	stock::lines_word ( to, "lathe" );
	stock::lines_word ( to, "tone" );
	stock::lines_integer ( to, TONE_VERSION );
	stock::lines_end ( to );

	if ( from.seconds > 0.0f ) {

		stock::lines_word ( to, "length" );
		stock::lines_number ( to, from.seconds );
		stock::lines_end ( to );

	}

	for ( const tone_knob& one : from.knobs ) {

		stock::lines_word ( to, "knob" );
		stock::lines_word ( to, one.name.get ( ) );
		stock::lines_number ( to, one.usual );
		stock::lines_word ( to, "from" );
		stock::lines_number ( to, one.least );
		stock::lines_word ( to, "to" );
		stock::lines_number ( to, one.most );
		stock::lines_end ( to );

	}

	for ( const tone_wave& one : from.waves ) {

		stock::lines_word ( to, "wave" );
		stock::lines_word ( to, one.name.get ( ) );

		for ( float part : one.parts )
			stock::lines_number ( to, part );

		stock::lines_end ( to );

	}

	for ( const tone_node& one : from.nodes ) {

		const tone_about& about = tone_abouts [ static_cast < int32_t > ( one.kind ) ];

		stock::lines_word ( to, "node" );
		stock::lines_word ( to, one.name.get ( ) );
		stock::lines_word ( to, about.name );

		if ( one.kind == tone_kind::WAVE )
			stock::lines_word ( to, one.from.get ( ) );

		if ( one.kind == tone_kind::GRAINS )
			stock::lines_text ( to, one.from.get ( ) );

		for ( int32_t i = 0; i < about.count; i++ ) {

			const tone_input& input = one.inputs [ i ];

			if ( input.source.empty ( ) && input.plus == about.inputs [ i ].usual )
				continue;

			stock::lines_word ( to, about.inputs [ i ].name );

			if ( input.source.empty ( ) ) {

				stock::lines_number ( to, input.plus );

				continue;

			}

			stock::lines_word ( to, input.source.get ( ) );

			if ( input.times != 1.0f ) {

				stock::lines_word ( to, "times" );
				stock::lines_number ( to, input.times );

			}

			if ( input.plus != 0.0f ) {

				stock::lines_word ( to, "plus" );
				stock::lines_number ( to, input.plus );

			}

		}

		if ( one.x != 0.0f || one.y != 0.0f ) {

			stock::lines_word ( to, "at" );
			stock::lines_number ( to, one.x );
			stock::lines_number ( to, one.y );

		}

		stock::lines_end ( to );

	}

	if ( !from.out [ 0 ].empty ( ) ) {

		stock::lines_word ( to, "out" );
		stock::lines_word ( to, from.out [ 0 ].get ( ) );

		if ( !from.out [ 1 ].empty ( ) )
			stock::lines_word ( to, from.out [ 1 ].get ( ) );

		stock::lines_end ( to );

	}

	return to.out.take ( );

}