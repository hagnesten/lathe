#include "input/scripted/scripted.h"

bool input::scripted_read ( const char* letters, int32_t size, scripted_presses& out, stock::text& why ) {

	stock::lines_document document;
	map_reader reader;

	out = scripted_presses ( );
	reader.document = &document;

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( document, "presses" ) || stock::lines_version ( document ) != SCRIPTED_VERSION ) {

		why = stock::text ( "line 1: not a Lathe presses file" );

		return false;

	}

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		bool fine = scripted_line ( reader, out );

		if ( fine && reader.token < stock::lines_tokens ( document, reader.line ) )
			fine = maps_fail ( reader, "more follows than this line takes" );

		if ( !fine ) {

			why = reader.problem;

			return false;

		}

	}

	return true;

}

bool input::scripted_line ( map_reader& reader, scripted_presses& out ) {

	stock::text word;
	double seconds = 0.0;
	double first = 0.0;
	double second = 0.0;
	device_change made;

	if ( !maps_word ( reader, word ) || !maps_number ( reader, seconds ) || !maps_word ( reader, word ) )
		return false;

	if ( !stock::lines_word_is ( *reader.document, reader.line, 0, "at" ) )
		return maps_fail ( reader, "a line starts with at and a time in seconds" );

	if ( seconds < 0.0 || seconds > SCRIPTED_LONGEST )
		return maps_fail ( reader, "a time is from 0 to 86400 seconds" );

	made.time = static_cast < int64_t > ( seconds * 1.0e9 + 0.5 );

	if ( !out.changes.empty ( ) && made.time < out.changes.back ( ).time )
		return maps_fail ( reader, "the lines go on in time, and this one goes back" );

	if ( word == "quit" ) {

		out.quit = made.time;

		return true;

	}

	if ( word == "press" || word == "release" ) {

		made.down = word == "press";

		if ( !scripted_button ( reader, made ) )
			return false;

	} else if ( word == "move" ) {

		made.kind = change_kind::PAD_AXIS;

		if ( !maps_pad_axis ( reader, made.code ) || !maps_number ( reader, first ) || !scripted_seat ( reader, made.pad ) )
			return false;

		if ( first < -1.0 || first > 1.0 )
			return maps_fail ( reader, "an axis is moved to -1 to 1" );

		made.after = static_cast < float > ( first );

	} else if ( word == "turn" ) {

		made.kind = change_kind::MOTION;

		if ( !maps_number ( reader, first ) || !maps_number ( reader, second ) )
			return false;

		made.dx = static_cast < float > ( first );
		made.dy = static_cast < float > ( second );

	} else {

		return maps_fail ( reader, "after the time comes press, release, move, turn or quit" );

	}

	out.changes.push ( made );

	return true;

}

bool input::scripted_button ( map_reader& reader, device_change& made ) {

	stock::text word;

	if ( !maps_word ( reader, word ) )
		return false;

	if ( word == "key" ) {

		made.kind = change_kind::KEY;

		return maps_key ( reader, made.code ) && ( made.code > 0 || maps_fail ( reader, "None is not a key to press" ) );

	}

	if ( word == "pad" ) {

		made.kind = change_kind::PAD_BUTTON;

		return maps_pad_button ( reader, made.code ) && ( made.code >= 0 || maps_fail ( reader, "none is not a button to press" ) ) && scripted_seat ( reader, made.pad );

	}

	if ( word != "mouse" )
		return maps_fail ( reader, "a press is of a key, mouse or pad button" );

	made.kind = change_kind::MOUSE;

	if ( !maps_word ( reader, word ) )
		return false;

	made.code = static_cast < int32_t > ( devices_mouse_named ( word.get ( ) ) );

	return made.code < DEVICES_MOUSE || maps_fail ( reader, "a mouse button is left, right, middle, back or forward" );

}

bool input::scripted_seat ( map_reader& reader, int32_t& pad ) {

	if ( !stock::lines_word_is ( *reader.document, reader.line, reader.token, "pad_number" ) )
		return true;

	reader.token++;

	if ( !maps_whole ( reader, pad ) )
		return false;

	return ( pad >= 0 && pad < DEVICES_PADS ) || maps_fail ( reader, "a pad number is 0 to 7" );

}

void input::scripted_play ( scripted_presses& of, int64_t began, int64_t now, device_frame& into ) {

	for ( ; of.next < of.changes.count ( ) && began + of.changes [ of.next ].time <= now; of.next++ ) {

		device_change one = of.changes [ of.next ];

		one.time += began;

		if ( one.kind == change_kind::PAD_BUTTON || one.kind == change_kind::PAD_AXIS )
			into.connected [ one.pad ] = true;

		if ( one.kind == change_kind::PAD_AXIS )
			one.before = into.pads [ one.pad ].axes [ one.code ];

		devices_apply ( into, one, true );
		stamps_add ( into.changes, one );

	}

}