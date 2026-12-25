#include "input/maps/maps.h"
#include "stock/strings/writer/writer.h"

bool input::maps_read ( const char* letters, int32_t size, action_map& out, stock::text& why ) {

	stock::lines_document document;
	map_reader reader;

	out = action_map ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		stock::writer said;

		said.add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem );
		why = stock::text ( said.get ( ), said.size ( ) );

		return false;

	}

	reader.document = &document;
	reader.into = &out;

	if ( !stock::lines_heads ( document, "actions" ) ) {

		why = stock::text ( "line 1: not a Lathe action map" );

		return false;

	}

	if ( stock::lines_version ( document ) != MAPS_VERSION ) {

		why = stock::text ( "line 1: an action map of another version" );

		return false;

	}

	out.contexts.push ( stock::text ( "game" ) );
	out.above.push ( false );

	for ( reader.line = 1; reader.line < stock::lines_count ( document ); reader.line++ ) {

		reader.token = 0;

		stock::text head;

		if ( !maps_word ( reader, head ) ) {

			why = reader.problem;

			return false;

		}

		bool fine = true;

		if ( head == "context" ) {

			stock::text name;

			fine = maps_word ( reader, name );

			bool above = fine && stock::lines_word_is ( document, reader.line, reader.token, "above" );

			reader.token += above ? 1 : 0;

			if ( fine && actions_context_find ( out, name.get ( ) ) == ACTIONS_NONE ) {

				out.contexts.push ( name );
				out.above.push ( above );

			}

		} else if ( head == "players" ) {

			fine = maps_whole ( reader, out.players );

			if ( fine && ( out.players < 1 || out.players > LATHE_LOCAL_PLAYERS ) )
				fine = maps_fail ( reader, "1 to 4 players can share a computer" );

		} else if ( head == "action" ) {

			fine = maps_read_action ( reader );

		} else if ( head == "bind" ) {

			fine = maps_read_binding ( reader );

		} else {

			fine = maps_fail ( reader, "a line starts with players, context, action or bind" );

		}

		if ( fine && reader.token < stock::lines_tokens ( document, reader.line ) )
			fine = maps_fail ( reader, "more follows than this line takes" );

		if ( !fine ) {

			why = reader.problem;

			return false;

		}

	}

	return true;

}

bool input::maps_read_action ( map_reader& reader ) {

	action made;
	stock::text kind;

	if ( !maps_word ( reader, made.name ) || !maps_word ( reader, kind ) )
		return false;

	if ( actions_find ( *reader.into, made.name.get ( ) ) != ACTIONS_NONE )
		return maps_fail ( reader, "an action of that name is already in the map" );

	if ( kind == "button" ) {

		made.kind = action_kind::BUTTON;

		const stock::lines_token* look = stock::lines_token_at ( *reader.document, reader.line, reader.token );

		if ( look && look->kind == stock::lines_kind::NUMBER ) {

			if ( !maps_whole ( reader, made.bit ) )
				return false;

			if ( made.bit < 0 || made.bit >= ACTIONS_BITS )
				return maps_fail ( reader, "a button's bit is 0 to 31" );

			made.target = action_target::BUTTON;

		}

	} else if ( kind == "axis" ) {

		made.kind = action_kind::AXIS;

		const stock::lines_token* look = stock::lines_token_at ( *reader.document, reader.line, reader.token );

		if ( look && look->kind == stock::lines_kind::NUMBER ) {

			if ( !maps_whole ( reader, made.bit ) )
				return false;

			if ( made.bit < 0 || made.bit >= LATHE_INPUT_AXES )
				return maps_fail ( reader, "an axis is number 0 to 3" );

			made.target = action_target::AXIS;

		}

	} else if ( kind == "stick" ) {

		made.kind = action_kind::STICK;

		const stock::lines_token* look = stock::lines_token_at ( *reader.document, reader.line, reader.token );

		if ( look && look->kind == stock::lines_kind::WORD && ( stock::lines_word_is ( *reader.document, reader.line, reader.token, "move" ) || stock::lines_word_is ( *reader.document, reader.line, reader.token, "look" ) ) ) {

			made.target = stock::lines_word_is ( *reader.document, reader.line, reader.token, "move" ) ? action_target::MOVE : action_target::LOOK;
			reader.token++;

		}

	} else {

		return maps_fail ( reader, "an action is a button, an axis or a stick" );

	}

	while ( reader.token < stock::lines_tokens ( *reader.document, reader.line ) ) {

		stock::text option;

		if ( !maps_word ( reader, option ) )
			return false;

		if ( option == "context" ) {

			stock::text name;

			if ( !maps_word ( reader, name ) )
				return false;

			made.context = actions_context_find ( *reader.into, name.get ( ) );

			if ( made.context == ACTIONS_NONE )
				return maps_fail ( reader, "the context is not named before this line" );

		} else if ( option == "hold" || option == "tap" ) {

			int32_t milliseconds = 0;

			if ( !maps_whole ( reader, milliseconds ) )
				return false;

			if ( milliseconds < 1 || milliseconds > ACTIONS_LONGEST )
				return maps_fail ( reader, "a hold or a tap is 1 to 10000 milliseconds" );

			if ( made.kind != action_kind::BUTTON || made.hold > 0 || made.tap > 0 )
				return maps_fail ( reader, "only a button takes hold or tap, and only one of them" );

			( option == "hold" ? made.hold : made.tap ) = milliseconds;

		} else if ( option == "whole" ) {

			made.whole = true;

		} else if ( option == "alone" ) {

			made.alone = true;

		} else if ( option == "wait" ) {

			if ( !maps_whole ( reader, made.wait ) )
				return false;

			if ( made.wait < 0 || made.wait > PRESSING_WAIT_MOST )
				return maps_fail ( reader, "a wait is 0 to 10000 milliseconds" );

		} else if ( option == "way" ) {

			stock::text way;

			if ( !maps_word ( reader, way ) )
				return false;

			if ( way != "hold" && way != "press" )
				return maps_fail ( reader, "a way is hold or press" );

			made.way = way == "hold" ? action_way::HOLD : action_way::PRESS;

		} else {

			return maps_fail ( reader, "an action takes context, hold, tap, whole, alone, wait or way" );

		}

	}

	if ( made.way != action_way::FIXED && ( made.kind != action_kind::BUTTON || made.hold > 0 || made.tap > 0 ) )
		return maps_fail ( reader, "only a button without hold or tap takes a way" );

	reader.into->actions.push ( stock::move ( made ) );

	return true;

}

bool input::maps_read_binding ( map_reader& reader ) {

	stock::text name;
	stock::text source;
	binding bound;

	if ( !maps_word ( reader, name ) || !maps_word ( reader, source ) )
		return false;

	int32_t found = actions_find ( *reader.into, name.get ( ) );

	if ( found == ACTIONS_NONE )
		return maps_fail ( reader, "the action is not named before this line" );

	bool fine = true;

	if ( source == "key" ) {

		bound.source = bind_source::KEY;
		fine = maps_key ( reader, bound.codes [ 0 ] );

	} else if ( source == "mouse" ) {

		stock::text button;

		bound.source = bind_source::MOUSE;
		fine = maps_word ( reader, button );
		bound.codes [ 0 ] = static_cast < int32_t > ( devices_mouse_named ( button.get ( ) ) );

		if ( fine && bound.codes [ 0 ] >= DEVICES_MOUSE )
			fine = maps_fail ( reader, "a mouse button is left, right, middle, back or forward" );

	} else if ( source == "pad" ) {

		bound.source = bind_source::PAD_BUTTON;
		fine = maps_pad_button ( reader, bound.codes [ 0 ] );

	} else if ( source == "axis" ) {

		bound.source = bind_source::PAD_AXIS;
		fine = maps_pad_axis ( reader, bound.codes [ 0 ] );

	} else if ( source == "pair" ) {

		bound.source = bind_source::KEY_PAIR;
		fine = maps_key ( reader, bound.codes [ 0 ] ) && maps_key ( reader, bound.codes [ 1 ] );

	} else if ( source == "keys" ) {

		bound.source = bind_source::KEY_SQUARE;

		for ( int32_t i = 0; i < 4 && fine; i++ )
			fine = maps_key ( reader, bound.codes [ i ] );

	} else if ( source == "stick" ) {

		bound.source = bind_source::PAD_STICK;
		fine = maps_pad_axis ( reader, bound.codes [ 0 ] ) && maps_pad_axis ( reader, bound.codes [ 1 ] );

	} else if ( source == "buttons" ) {

		bound.source = bind_source::PAD_SQUARE;

		for ( int32_t i = 0; i < 4 && fine; i++ )
			fine = maps_pad_button ( reader, bound.codes [ i ] );

	} else if ( source == "motion" ) {

		bound.source = bind_source::MOTION;

	} else if ( source == "gyro" ) {

		bound.source = bind_source::PAD_GYRO;

	} else if ( source == "drag" ) {

		bound.source = bind_source::DRAG;

	} else if ( source == "gesture" || source == "fingers" ) {

		bool flick = source == "gesture";
		stock::text named;

		bound.source = flick ? bind_source::GESTURE : bind_source::FINGERS;
		fine = maps_word ( reader, named );
		bound.codes [ 0 ] = flick ? devices_gesture_named ( named.get ( ) ) : devices_span_named ( named.get ( ) );

		if ( fine && bound.codes [ 0 ] < 0 )
			fine = maps_fail ( reader, flick ? "a gesture is tap, double_tap, long_press, swipe_left, swipe_right, swipe_up or swipe_down" : "two fingers spread or twist" );

	} else {
		return maps_fail ( reader, "a binding is key, mouse, motion, pad, gyro, axis, pair, keys, stick, buttons, drag, gesture or fingers" );

	}

	if ( maps_turns ( bound.source ) && reader.into->actions [ found ].target != action_target::LOOK )
		return maps_fail ( reader, "motion, gyro and drag turn a stick marked look" );

	if ( bound.source == bind_source::GESTURE && reader.into->actions [ found ].kind != action_kind::BUTTON )
		return maps_fail ( reader, "a gesture presses a button" );

	while ( fine && reader.token < stock::lines_tokens ( *reader.document, reader.line ) ) {

		stock::text option;

		fine = maps_word ( reader, option ) && maps_read_option ( reader, option.get ( ), bound );

	}

	if ( fine && reader.into->actions [ found ].bindings.count ( ) >= ACTIONS_BINDINGS )
		return maps_fail ( reader, "an action takes at most 32 bindings" );

	if ( fine )
		reader.into->actions [ found ].bindings.push ( bound );

	return fine;

}

bool input::maps_turns ( bind_source source ) {

	return source == bind_source::MOTION || source == bind_source::PAD_GYRO || source == bind_source::DRAG;

}

bool input::maps_read_option ( map_reader& reader, const char* word, binding& bound ) {

	stock::text option ( word );
	double value = 0.0;

	if ( option == "dead" || option == "curve" || option == "scale" || option == "threshold" ) {

		if ( !maps_number ( reader, value ) )
			return false;

		if ( option == "dead" && ( value < 0.0 || value >= 1.0 ) )
			return maps_fail ( reader, "a dead zone is at least 0 and below 1" );

		if ( option == "curve" && ( value <= 0.0 || value > 16.0 ) )
			return maps_fail ( reader, "a curve is above 0 and at most 16" );

		float* place = option == "dead" ? &bound.dead : option == "curve" ? &bound.curve : option == "scale" ? &bound.scale : &bound.threshold;

		*place = static_cast < float > ( value );

		return true;

	}

	if ( option == "flip_y" ) {

		bound.flip_y = true;

		return true;

	}

	if ( option == "pad_number" ) {

		if ( !maps_whole ( reader, bound.pad ) )
			return false;

		return bound.pad >= 0 && bound.pad < DEVICES_PADS ? true : maps_fail ( reader, "a pad number is 0 to 7" );

	}

	if ( option == "chord" ) {

		stock::text kind;

		if ( !maps_word ( reader, kind ) )
			return false;

		bound.chorded = true;

		if ( kind == "key" ) {

			bound.chord_source = bind_source::KEY;

			return maps_key ( reader, bound.chord );

		}

		if ( kind == "pad" ) {

			bound.chord_source = bind_source::PAD_BUTTON;

			return maps_pad_button ( reader, bound.chord );

		}

		if ( kind == "mouse" ) {

			stock::text button;

			bound.chord_source = bind_source::MOUSE;

			if ( !maps_word ( reader, button ) )
				return false;

			bound.chord = static_cast < int32_t > ( devices_mouse_named ( button.get ( ) ) );

			return bound.chord < DEVICES_MOUSE ? true : maps_fail ( reader, "a mouse button is left, right, middle, back or forward" );

		}

		return maps_fail ( reader, "a chord is a key, pad or mouse button" );

	}

	return maps_fail ( reader, "a binding takes dead, curve, scale, threshold, flip_y, pad_number or chord" );

}

bool input::maps_fail ( map_reader& reader, const char* what ) {

	stock::writer said;
	const stock::lines_line& line = reader.document->lines [ reader.line ];

	said.add ( "line " ).number ( line.number ).add ( ": " ).add ( what );
	reader.problem = stock::text ( said.get ( ), said.size ( ) );

	return false;

}

const stock::lines_token* input::maps_next ( map_reader& reader ) {

	const stock::lines_token* token = stock::lines_token_at ( *reader.document, reader.line, reader.token );

	if ( token )
		reader.token++;

	return token;

}

bool input::maps_word ( map_reader& reader, stock::text& out ) {

	const stock::lines_token* token = maps_next ( reader );

	if ( !token || token->kind != stock::lines_kind::WORD )
		return maps_fail ( reader, "a word is missing" );

	out = stock::text ( stock::lines_letters ( *reader.document, token ) );

	return true;

}

bool input::maps_number ( map_reader& reader, double& out ) {

	const stock::lines_token* token = maps_next ( reader );

	if ( !token || token->kind != stock::lines_kind::NUMBER )
		return maps_fail ( reader, "a number is missing" );

	out = token->number;

	return true;

}

bool input::maps_whole ( map_reader& reader, int32_t& out ) {

	const stock::lines_token* token = maps_next ( reader );

	if ( !token || token->kind != stock::lines_kind::NUMBER || !token->whole || token->integer < -2147483647ll || token->integer > 2147483647ll )
		return maps_fail ( reader, "a whole number is missing" );

	out = static_cast < int32_t > ( token->integer );

	return true;

}

bool input::maps_key ( map_reader& reader, int32_t& out ) {

	const stock::lines_token* token = maps_next ( reader );

	if ( !token || token->kind != stock::lines_kind::TEXT )
		return maps_fail ( reader, "a key is named in quotes, as \"Space\"" );

	if ( stock::equal ( stock::lines_letters ( *reader.document, token ), MAPS_NO_KEY ) ) {

		out = static_cast < int32_t > ( os::key::NONE );

		return true;

	}

	os::key found = devices_key_named ( stock::lines_letters ( *reader.document, token ) );

	if ( found == os::key::NONE ) {

		stock::writer said;

		said.add ( "there is no key named \"" ).add ( stock::lines_letters ( *reader.document, token ) ).letter ( '"' );

		return maps_fail ( reader, said.get ( ) );

	}

	out = static_cast < int32_t > ( found );

	return true;

}

bool input::maps_pad_button ( map_reader& reader, int32_t& out ) {

	stock::text name;

	if ( !maps_word ( reader, name ) )
		return false;

	if ( name == MAPS_NO_BUTTON ) {

		out = static_cast < int32_t > ( os::pad_button::NONE );

		return true;

	}

	os::pad_button found = os::pad_button_named ( name.get ( ) );

	if ( found == os::pad_button::NONE ) {

		stock::writer said;

		said.add ( "there is no pad button named " ).add ( name );

		return maps_fail ( reader, said.get ( ) );

	}

	out = static_cast < int32_t > ( found );

	return true;

}

bool input::maps_pad_axis ( map_reader& reader, int32_t& out ) {

	stock::text name;

	if ( !maps_word ( reader, name ) )
		return false;

	os::pad_axis found = os::pad_axis_named ( name.get ( ) );

	if ( found == os::pad_axis::NONE ) {

		stock::writer said;

		said.add ( "there is no pad axis named " ).add ( name );

		return maps_fail ( reader, said.get ( ) );

	}

	out = static_cast < int32_t > ( found );

	return true;

}

void input::maps_write ( const action_map& map, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "actions" );
	stock::lines_integer ( out, MAPS_VERSION );
	stock::lines_end ( out );

	if ( map.players > 1 ) {

		stock::lines_word ( out, "players" );
		stock::lines_integer ( out, map.players );
		stock::lines_end ( out );

	}

	for ( int32_t c = 1; c < map.contexts.count ( ); c++ ) {

		stock::lines_word ( out, "context" );
		stock::lines_word ( out, map.contexts [ c ].get ( ) );

		if ( c < map.above.count ( ) && map.above [ c ] )
			stock::lines_word ( out, "above" );

		stock::lines_end ( out );

	}

	for ( const action& one : map.actions ) {

		stock::lines_word ( out, "action" );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_word ( out, maps_kind_name ( one.kind ) );

		if ( one.target == action_target::BUTTON || one.target == action_target::AXIS )
			stock::lines_integer ( out, one.bit );
		else if ( one.target == action_target::MOVE || one.target == action_target::LOOK )
			stock::lines_word ( out, one.target == action_target::MOVE ? "move" : "look" );

		if ( one.context > 0 && one.context < map.contexts.count ( ) ) {

			stock::lines_word ( out, "context" );
			stock::lines_word ( out, map.contexts [ one.context ].get ( ) );

		}

		if ( one.hold > 0 ) {

			stock::lines_word ( out, "hold" );
			stock::lines_integer ( out, one.hold );

		}

		if ( one.tap > 0 ) {

			stock::lines_word ( out, "tap" );
			stock::lines_integer ( out, one.tap );

		}

		if ( one.whole )
			stock::lines_word ( out, "whole" );

		if ( one.alone )
			stock::lines_word ( out, "alone" );

		if ( one.wait > 0 ) {

			stock::lines_word ( out, "wait" );
			stock::lines_integer ( out, one.wait );

		}

		if ( one.way != action_way::FIXED ) {

			stock::lines_word ( out, "way" );
			stock::lines_word ( out, one.way == action_way::HOLD ? "hold" : "press" );

		}

		stock::lines_end ( out );

	}

	for ( const action& one : map.actions )
		for ( const binding& bound : one.bindings )
			maps_write_binding ( one, bound, out );

}

void input::maps_write_binding ( const action& one, const binding& bound, stock::lines_writer& out ) {

	const binding plain;

	auto key = [ & ] ( int32_t code ) {

		stock::lines_text ( out, os::key_name ( static_cast < os::key > ( code ) ) );

	};

	stock::lines_word ( out, "bind" );
	stock::lines_word ( out, one.name.get ( ) );

	switch ( bound.source ) {

		case bind_source::KEY:

			stock::lines_word ( out, "key" );
			key ( bound.codes [ 0 ] );

			break;

		case bind_source::MOUSE:

			stock::lines_word ( out, "mouse" );
			stock::lines_word ( out, devices_mouse_name ( static_cast < os::mouse_button > ( bound.codes [ 0 ] ) ) );

			break;

		case bind_source::PAD_BUTTON:

			stock::lines_word ( out, "pad" );
			stock::lines_word ( out, os::pad_button_name ( static_cast < os::pad_button > ( bound.codes [ 0 ] ) ) );

			break;

		case bind_source::PAD_AXIS:

			stock::lines_word ( out, "axis" );
			stock::lines_word ( out, os::pad_axis_name ( static_cast < os::pad_axis > ( bound.codes [ 0 ] ) ) );

			break;

		case bind_source::KEY_PAIR:

			stock::lines_word ( out, "pair" );
			key ( bound.codes [ 0 ] );
			key ( bound.codes [ 1 ] );

			break;

		case bind_source::KEY_SQUARE:

			stock::lines_word ( out, "keys" );

			for ( int32_t i = 0; i < 4; i++ )
				key ( bound.codes [ i ] );

			break;

		case bind_source::PAD_STICK:

			stock::lines_word ( out, "stick" );
			stock::lines_word ( out, os::pad_axis_name ( static_cast < os::pad_axis > ( bound.codes [ 0 ] ) ) );
			stock::lines_word ( out, os::pad_axis_name ( static_cast < os::pad_axis > ( bound.codes [ 1 ] ) ) );

			break;

		case bind_source::PAD_SQUARE:

			stock::lines_word ( out, "buttons" );

			for ( int32_t i = 0; i < 4; i++ )
				stock::lines_word ( out, os::pad_button_name ( static_cast < os::pad_button > ( bound.codes [ i ] ) ) );

			break;

		case bind_source::MOTION:

			stock::lines_word ( out, "motion" );

			break;

		case bind_source::PAD_GYRO:

			stock::lines_word ( out, "gyro" );

			break;

		case bind_source::DRAG:

			stock::lines_word ( out, "drag" );

			break;

		case bind_source::GESTURE:

			stock::lines_word ( out, "gesture" );
			stock::lines_word ( out, devices_gesture_name ( bound.codes [ 0 ] ) );

			break;

		case bind_source::FINGERS:

			stock::lines_word ( out, "fingers" );
			stock::lines_word ( out, devices_span_name ( bound.codes [ 0 ] ) );

			break;

	}

	const char* names [ 4 ] = { "dead", "curve", "scale", "threshold" };
	const float values [ 4 ] = { bound.dead, bound.curve, bound.scale, bound.threshold };
	const float usual [ 4 ] = { plain.dead, plain.curve, plain.scale, plain.threshold };

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( values [ i ] == usual [ i ] )
			continue;

		stock::lines_word ( out, names [ i ] );
		stock::lines_number ( out, values [ i ] );

	}

	if ( bound.flip_y )
		stock::lines_word ( out, "flip_y" );

	if ( bound.pad != ACTIONS_ANY_PAD ) {

		stock::lines_word ( out, "pad_number" );
		stock::lines_integer ( out, bound.pad );

	}

	if ( bound.chorded ) {

		stock::lines_word ( out, "chord" );

		if ( bound.chord_source == bind_source::PAD_BUTTON ) {

			stock::lines_word ( out, "pad" );
			stock::lines_word ( out, os::pad_button_name ( static_cast < os::pad_button > ( bound.chord ) ) );

		} else if ( bound.chord_source == bind_source::MOUSE ) {

			stock::lines_word ( out, "mouse" );
			stock::lines_word ( out, devices_mouse_name ( static_cast < os::mouse_button > ( bound.chord ) ) );

		} else {

			stock::lines_word ( out, "key" );
			key ( bound.chord );

		}

	}

	stock::lines_end ( out );

}

const char* input::maps_kind_name ( action_kind kind ) {

	return kind == action_kind::AXIS ? "axis" : kind == action_kind::STICK ? "stick" : "button";

}