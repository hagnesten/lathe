#include "play/typing/typing.h"
#include "play/altering/altering.h"
#include "play/enrolling/enrolling.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"
#include "world/events/events.h"
#include "world/lines/lines.h"
#include "world/resources/resources.h"

bool play::typing_split ( const stock::text& line, stock::list < typing_word >& out, stock::text& why ) {

	int32_t at = 0;

	out.clear ( );

	if ( line.size ( ) > TYPING_LINE_MOST ) {

		why = stock::writer ( ).add ( "a line holds " ).number ( TYPING_LINE_MOST ).add ( " letters at most" ).take ( );

		return false;

	}

	while ( at < line.size ( ) ) {

		typing_word made;
		stock::writer word;
		bool quoted = false;
		bool named = false;

		while ( at < line.size ( ) && line [ at ] == ' ' )
			at++;

		if ( at >= line.size ( ) )
			break;

		for ( ; at < line.size ( ) && ( quoted || line [ at ] != ' ' ); at++ ) {

			if ( line [ at ] == '"' ) {

				quoted = !quoted;

			} else if ( line [ at ] == '=' && !quoted && !named && word.size ( ) > 0 ) {

				named = true;
				made.name = word.take ( );
				word.clear ( );

			} else {

				word.letter ( line [ at ] );

			}

		}

		if ( quoted ) {

			why = stock::text ( "a quote is open; close it with \"" );

			return false;

		}

		made.value = word.take ( );

		if ( named || made.value != "=" )
			out.push ( stock::move ( made ) );

	}

	return true;

}

stock::text play::typing_short ( const stock::text& name ) {

	int32_t colon = name.find_last ( ':' );

	return colon >= 0 ? name.part ( colon + 1, name.size ( ) - colon - 1 ) : name;

}

bool play::typing_named ( const world::type_record& record, const stock::text& name ) {

	return record.name == name || typing_short ( record.name ) == name;

}

int32_t play::typing_find ( const world::world& in, world::type_role role, const stock::text& name, stock::text& why ) {

	int32_t found = TYPES_NONE;

	for ( int32_t i = 0; i < in.types.types.count ( ); i++ ) {

		const world::type_record& record = in.types.types [ i ];
		bool typed = record.typed;

		for ( const world::field_record& field : record.fields )
			typed = typed || field.typed;

		if ( record.role != role || !typed || !typing_named ( record, name ) )
			continue;

		if ( record.name == name )
			return i;

		if ( found != TYPES_NONE ) {

			why = stock::writer ( ).add ( name ).add ( " is both " ).add ( in.types.types [ found ].name ).add ( " and " ).add ( record.name ).add ( "; write it whole" ).take ( );

			return TYPES_NONE;

		}

		found = i;

	}

	return found;

}

bool play::typing_put ( world::world& in, const world::type_record& record, const stock::text& path, const stock::text& value, uint8_t* bytes, stock::text& why ) {

	enroll_column column;
	content::grid_cell cell;
	stock::writer spaced;

	if ( !enrolling_column ( in.types, record, path, 0, 0, column ) || column.parts.empty ( ) ) {

		why = stock::writer ( ).add ( typing_short ( record.name ) ).add ( " has no " ).add ( path ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < value.size ( ); i++ )
		spaced.letter ( value [ i ] == ',' && column.parts.count ( ) > 1 ? ' ' : value [ i ] );

	cell.words = spaced.take ( );

	const world::field_record& field = column.parts [ 0 ].field;
	double number = 0.0;

	if ( column.parts.count ( ) == 1 && field.least < field.most && stock::scan_real ( cell.words.get ( ), cell.words.size ( ), number ).fine && ( number < field.least || number > field.most ) ) {

		why = stock::writer ( ).add ( path ).add ( " goes from " ).real ( static_cast < float > ( field.least ) ).add ( " to " ).real ( static_cast < float > ( field.most ) ).take ( );

		return false;

	}

	if ( enrolling_cell ( in, column, cell, bytes, why ) )
		return true;

	why = stock::writer ( ).add ( path ).letter ( ' ' ).add ( why.empty ( ) ? stock::text ( "cannot be typed" ) : why ).take ( );

	return false;

}

bool play::typing_command ( world::world& in, int32_t type, const stock::list < typing_word >& words, typing_answer& out ) {

	const world::type_record& record = in.types.types [ type ];
	stock::list < uint8_t > bytes;
	int32_t next = 0;

	bytes.resize ( record.size );

	if ( record.defaults.count ( ) == record.size )
		bytes = record.defaults;

	for ( int32_t i = 1; i < words.count ( ); i++ ) {

		stock::text name = words [ i ].name;

		if ( name.empty ( ) ) {

			if ( next >= record.fields.count ( ) ) {

				out.words = typing_takes ( record );

				return false;

			}

			name = record.fields [ next++ ].name;

		}

		if ( !typing_put ( in, record, name, words [ i ].value, bytes.data ( ), out.words ) )
			return false;

	}

	if ( !world::events_post ( in, type, bytes.data ( ), record.size ) ) {

		out.words = stock::writer ( ).add ( typing_short ( record.name ) ).add ( " could not be sent" ).take ( );

		return false;

	}

	out.changed = true;
	out.words = stock::writer ( ).add ( typing_short ( record.name ) ).add ( " sent" ).take ( );

	return true;

}

bool play::typing_setting ( world::world& in, const stock::list < typing_word >& words, typing_answer& out ) {

	stock::text whole = words [ 0 ].name.empty ( ) ? words [ 0 ].value : words [ 0 ].name;
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? typing_find ( in, world::type_role::RESOURCE, whole.part ( 0, dot ), out.words ) : TYPES_NONE;
	const world::field_record* found = nullptr;

	if ( type == TYPES_NONE ) {

		if ( out.words.empty ( ) )
			out.words = stock::writer ( ).add ( "nothing here is called " ).add ( whole ).take ( );

		return false;

	}

	const world::type_record& record = in.types.types [ type ];
	stock::text path = whole.part ( dot + 1, whole.size ( ) - dot - 1 );

	for ( const world::field_record& field : record.fields )
		if ( field.typed && field.name == path )
			found = &field;

	const uint8_t* bytes = found ? typing_held ( in, type ) : nullptr;

	if ( !bytes ) {

		out.words = stock::writer ( ).add ( typing_short ( record.name ) ).add ( " has no setting called " ).add ( path ).take ( );

		return false;

	}

	stock::writer value;

	if ( !words [ 0 ].name.empty ( ) )
		value.add ( words [ 0 ].value );

	for ( int32_t i = 1; i < words.count ( ); i++ )
		value.add ( value.size ( ) > 0 ? " " : "" ).add ( words [ i ].value );

	if ( value.size ( ) > 0 ) {

		stock::list < uint8_t > made;

		made.add ( bytes, record.size );

		if ( !typing_put ( in, record, path, value.take ( ), made.data ( ), out.words ) )
			return false;

		uint8_t* place = world::resource_add ( in, type );

		stock::bytes_copy ( place, made.data ( ), record.size );
		bytes = place;
		out.changed = true;

	}

	out.words = stock::writer ( ).add ( typing_short ( record.name ) ).letter ( '.' ).add ( path ).add ( " is " ).add ( typing_value ( in, *found, bytes + found->offset ) ).take ( );

	return true;

}

const uint8_t* play::typing_held ( const world::world& in, int32_t type ) {

	const world::type_record& record = in.types.types [ type ];
	const uint8_t* bytes = world::resource_read ( in, type );

	if ( !bytes && record.size > 0 && record.defaults.count ( ) == record.size )
		return record.defaults.data ( );

	return bytes;

}

stock::text play::typing_value ( const world::world& in, const world::field_record& field, const uint8_t* at ) {

	stock::lines_writer lines;
	int64_t index = 0;

	if ( !field.names.empty ( ) && field.count == 1 ) {

		stock::bytes_copy ( &index, at, world::field_size ( field.kind ) );

		if ( index >= 0 && index < field.names.count ( ) )
			return field.names [ static_cast < int32_t > ( index ) ];

	}

	world::scene_write_field ( in, field, at, lines );

	stock::text words = lines.out.take ( );

	return words.starts ( " " ) ? words.part ( 1, words.size ( ) - 1 ) : words;

}

stock::text play::typing_takes ( const world::type_record& record ) {

	stock::writer out;

	out.add ( typing_short ( record.name ) );

	if ( record.fields.empty ( ) )
		return out.add ( " takes no values" ).take ( );

	out.add ( " takes" );

	for ( int32_t i = 0; i < record.fields.count ( ); i++ )
		out.add ( i > 0 ? ", " : " " ).add ( record.fields [ i ].name );

	return out.take ( );

}

void play::typing_apply ( world::world& in, const stock::text& line, typing_answer& out ) {

	stock::list < typing_word > words;

	out = typing_answer ( );

	if ( !typing_split ( line, words, out.words ) )
		return;

	if ( words.empty ( ) ) {

		out.words = stock::text ( "type a command or a setting" );

		return;

	}

	int32_t type = words [ 0 ].name.empty ( ) ? typing_find ( in, world::type_role::EVENT, words [ 0 ].value, out.words ) : TYPES_NONE;

	if ( type != TYPES_NONE )
		out.fine = typing_command ( in, type, words, out );
	else if ( out.words.empty ( ) )
		out.fine = typing_setting ( in, words, out );

}

void play::typing_run ( play_state& state, const stock::text& line, typing_answer& out ) {

	out = typing_answer ( );

	if ( typing_sketches ( state, line, out ) )
		return;

	if ( !altering_open ( state, out.words ) )
		return;

	if ( line.find ( "\n" ) >= 0 || line.find ( "\r" ) >= 0 ) {

		out.words = stock::text ( "a command is one line" );

		return;

	}

	typing_apply ( *state.in, line, out );

	if ( out.changed )
		altering_note ( state, 0, line, stock::text ( ) );

}

void play::typing_entries ( const world::world& in, stock::list < typing_entry >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < in.types.types.count ( ); i++ ) {

		const world::type_record& record = in.types.types [ i ];
		const uint8_t* bytes = record.role == world::type_role::RESOURCE ? typing_held ( in, i ) : nullptr;

		if ( record.role == world::type_role::EVENT && record.typed ) {

			typing_entry made;

			made.name = typing_short ( record.name );
			made.tip = record.typed_tip.empty ( ) ? typing_takes ( record ) : record.typed_tip;
			made.command = true;
			out.push ( stock::move ( made ) );

		}

		for ( const world::field_record& field : record.fields ) {

			if ( !bytes || !field.typed )
				continue;

			typing_entry made;

			made.name = stock::writer ( ).add ( typing_short ( record.name ) ).letter ( '.' ).add ( field.name ).take ( );
			made.tip = field.tip;
			made.value = typing_value ( in, field, bytes + field.offset );
			out.push ( stock::move ( made ) );

		}

	}

	stock::sort_stable ( out, typing_before );

}

bool play::typing_sketches ( play_state& state, const stock::text& line, typing_answer& out ) {

	const char* prefix = SKETCHES_WORD ".";
	stock::list < typing_word > words;
	stock::text why;

	if ( !state.sketches.on || !line.starts ( SKETCHES_WORD ) || !typing_split ( line, words, why ) || words.empty ( ) || !words [ 0 ].name.empty ( ) )
		return false;

	const stock::text& first = words [ 0 ].value;
	bool every = first == SKETCHES_WORD;

	if ( !every && !first.starts ( prefix ) )
		return false;

	stock::text name = every ? stock::text ( ) : first.part ( stock::length ( prefix ), first.size ( ) - stock::length ( prefix ) );
	bool known = every || sketches_off ( state.sketches.choice, name );

	for ( const sketch_name& one : state.sketches.names )
		known = known || one.name == name;

	if ( !known ) {

		out.words = stock::writer ( ).add ( "nothing has drawn under the name " ).add ( name ).take ( );

		return true;

	}

	if ( words.count ( ) > 2 || ( words.count ( ) == 2 && !( words [ 1 ].value == "on" ) && !( words [ 1 ].value == "off" ) ) ) {

		out.words = stock::writer ( ).add ( first ).add ( " is on or off" ).take ( );

		return true;

	}

	if ( words.count ( ) == 2 ) {

		sketch_choice choice = state.sketches.choice;

		sketches_turn ( choice, name, words [ 1 ].value == "on" );
		sketches_choose ( state.sketches, choice );

	}

	bool off = every ? state.sketches.choice.off : sketches_off ( state.sketches.choice, name );

	out.fine = true;
	out.words = stock::writer ( ).add ( first ).add ( off ? " is off" : " is on" ).take ( );

	return true;

}

void play::typing_offers ( const play_state& state, const stock::text& begun, stock::list < typing_entry >& out ) {

	stock::list < typing_entry > every;

	out.clear ( );
	typing_entries ( *state.in, every );

	if ( state.sketches.on ) {

		const sketch_choice& choice = state.sketches.choice;

		every.push ( { stock::text ( SKETCHES_WORD ), stock::text ( "Shows or hides everything systems sketch in the world" ), stock::text ( choice.off ? "off" : "on" ) } );

		for ( const sketch_name& one : state.sketches.names )
			every.push ( { stock::writer ( ).add ( SKETCHES_WORD "." ).add ( one.name ).take ( ), stock::text ( "Shows or hides the sketches of this name" ), stock::text ( one.on ? "on" : "off" ) } );

	}

	for ( int32_t inside = 0; inside < 2; inside++ )
		for ( typing_entry& one : every )
			if ( one.name.starts ( begun.get ( ) ) != ( inside == 1 ) && one.name.find ( begun.get ( ) ) >= 0 )
				out.push ( one );

}

bool play::typing_before ( const typing_entry& a, const typing_entry& b ) {

	return a.name < b.name;

}