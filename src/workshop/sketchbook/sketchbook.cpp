#include "workshop/sketchbook/sketchbook.h"
#include "stock/math/scalar/scalar.h"
#include "workshop/docking/docking.h"
#include "workshop/hiding/hiding.h"
#include "workshop/playing/playing.h"

void workshop::sketchbook_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "play_sketches",
			.title = "Read the sketches",
			.shape = gui::glyph::LIST,
			.description = "Returns what systems have drawn with lathe::sketch and is shown at the tick the game is on, also after going back in time: the tick each was drawn at, its name, kind, system and entity, where it is and what it says.",
			.menu = "Play/Sketches/Read the sketches",
			.keywords = "debug drawing sketch lines boxes visual log overlay",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = sketchbook_read,
			.arguments = {
				{ .name = "name", .tip = "Only sketches of this name" },
				{ .name = "last", .kind = argument_kind::WHOLE, .tip = "How many to return at most, counted from the newest", .fallback = SKETCHBOOK_LINES_USUAL, .least = 1.0, .most = SKETCHBOOK_LINES_MOST }
			}
		},
		{
			.name = "play_sketch",
			.title = "Show or hide sketches",
			.shape = gui::glyph::EYE,
			.description = "Turns the sketches of one name, or all of them, on or off. What is off is neither drawn nor kept, and costs the game next to nothing. The project's folder remembers it for you.",
			.menu = "Play/Sketches/Show or hide sketches",
			.keywords = "debug drawing sketch toggle hide show overlay",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = sketchbook_turn,
			.arguments = {
				{ .name = "name", .tip = "The name the code gives them, or its system's when it gives none; all sketches when left out" },
				{ .name = "on", .kind = argument_kind::CHOICE, .tip = "on or off; switches it over when left out", .choices = "on off" }
			}
		},
		{
			.name = "play_sketch_filter",
			.title = "Filter the sketches",
			.shape = gui::glyph::SEARCH,
			.description = "Shows only the sketches of one system, of one entity, or of both. What the filter leaves out is still kept. Without arguments everything shows again.",
			.menu = "Play/Sketches/Filter the sketches",
			.keywords = "debug drawing sketch system entity only server",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = sketchbook_filter,
			.arguments = {
				{ .name = "system", .tip = "The system that drew them, by the name of its function" },
				{ .name = "entity", .kind = argument_kind::ENTITY, .tip = "The entity they are about, as @id" },
				{ .name = "side", .kind = argument_kind::CHOICE, .tip = "Whose sketches every view shows in a networked game: each player's own or the server's", .fallback = "player", .choices = "player server" }
			}
		},
		{
			.name = "play_sketch_clear",
			.title = "Clear the sketches",
			.shape = gui::glyph::REMOVE,
			.description = "Forgets every sketch that is kept, those of earlier ticks included.",
			.menu = "Play/Sketches/Clear the sketches",
			.keywords = "debug drawing sketch empty forget",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = sketchbook_clear
		},
		{
			.name = "play_sketches_show",
			.title = "Show Sketches",
			.shape = gui::glyph::OUTLINE,
			.description = "Opens the Sketches view: the names systems draw under, each with a switch, and what is drawn at the tick the game is on.",
			.menu = "Play/Sketches/Show Sketches",
			.keywords = "debug drawing sketch view list",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = sketchbook_show
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::sketchbook_show ( action_context& at, const action_values& given, action_result& out ) {

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::SKETCHES ) );
	out.message = stock::text ( "showing the sketches" );

	return true;

}

bool workshop::sketchbook_read ( action_context& at, const action_values& given, action_result& out ) {

	const play::sketches_state& of = sketchbook_of ( *at.play, at.network );
	stock::text name ( given.get ( "name" ) );
	int64_t most = playing_whole ( given.get ( "last" ) );
	stock::list < play::sketch_seen > seen;
	stock::list < int32_t > found;
	stock::writer said;

	play::sketches_shown ( of, seen );

	for ( int32_t i = seen.count ( ) - 1; i >= 0 && found.count ( ) < most; i-- )
		if ( name.empty ( ) || of.names [ seen [ i ].mark->name ].name == name )
			found.push ( i );

	for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
		sketchbook_line ( of, seen [ found [ i ] ], said );

	out.message = found.empty ( ) ? stock::writer ( ).add ( "nothing is drawn at tick " ).number ( of.now ).add ( of.choice.off ? "; sketches are off" : "" ).take ( ) : stock::text ( said.get ( ), said.size ( ) - 1 );

	return true;

}

bool workshop::sketchbook_turn ( action_context& at, const action_values& given, action_result& out ) {

	play::sketch_choice choice = at.play->sketches.choice;
	stock::text name ( given.get ( "name" ) );
	stock::text wanted ( given.get ( "on" ) );
	bool on = wanted.empty ( ) ? name.empty ( ) ? choice.off : play::sketches_off ( choice, name ) : wanted == "on";

	play::sketches_turn ( choice, name, on );
	sketchbook_choose ( at, choice );
	out.message = stock::writer ( ).add ( name.empty ( ) ? "all sketches" : "sketches named " ).add ( name ).add ( on ? " are on" : " are off" ).take ( );

	if ( !at.hiding )
		return true;

	at.hiding->sketches_hidden = choice.off;
	at.hiding->sketches_off = choice.names_off;

	return hiding_keep ( at, out );

}

bool workshop::sketchbook_filter ( action_context& at, const action_values& given, action_result& out ) {

	play::sketch_choice choice = at.play->sketches.choice;

	choice.system = stock::text ( given.get ( "system" ) );
	choice.entity = actions_id ( given.get ( "entity" ) );
	choice.server = stock::equal ( given.get ( "side" ), "server" );
	sketchbook_choose ( at, choice );

	stock::writer said;

	said.add ( "showing the sketches" );

	if ( choice.server )
		said.add ( " of the server" );

	if ( !choice.system.empty ( ) )
		said.add ( " that " ).add ( choice.system ).add ( " drew" );

	if ( choice.entity != 0 )
		said.add ( " about @" ).natural ( choice.entity );

	out.message = said.take ( );

	return true;

}

bool workshop::sketchbook_clear ( action_context& at, const action_values& given, action_result& out ) {

	play::sketches_clear ( at.play->sketches );

	if ( at.network && at.network->running ) {

		play::sketches_clear ( at.network->served->play.sketches );

		for ( match::joined* guest : at.network->guests )
			play::sketches_clear ( guest->play->sketches );

	}

	out.message = stock::text ( "no sketches are kept" );

	return true;

}

const play::sketches_state& workshop::sketchbook_of ( const play::play_state& play, const network_play* network ) {

	return play::sketches_source ( network && network->running ? network->guests [ network->steered ]->play->sketches : play.sketches );

}

void workshop::sketchbook_choose ( action_context& at, const play::sketch_choice& choice ) {

	play::sketches_choose ( at.play->sketches, choice );

	if ( !at.network || !at.network->running )
		return;

	play::sketches_choose ( at.network->served->play.sketches, choice );

	for ( match::joined* guest : at.network->guests )
		play::sketches_choose ( guest->play->sketches, choice );

}

void workshop::sketchbook_names ( const play::sketches_state& of, stock::list < play::sketch_name >& out ) {

	out = of.names;

	for ( const stock::text& name : of.choice.names_off ) {

		bool known = false;

		for ( const play::sketch_name& one : of.names )
			known = known || one.name == name;

		if ( known )
			continue;

		play::sketch_name made;

		made.name = name;
		made.on = false;
		play::sketches_hue ( name, made.color );
		out.push ( stock::move ( made ) );

	}

}

void workshop::sketchbook_said ( const play::sketch_seen& one, stock::writer& out ) {

	const play::sketch_mark& mark = *one.mark;
	auto place = [ & ] ( stock::vector3d at ) {

		out.fixed ( at.x, 2 ).add ( ", " ).fixed ( at.y, 2 );

		if ( !mark.flat )
			out.add ( ", " ).fixed ( at.z, 2 );

	};

	if ( mark.kind == lathe::sketch_kind::WORDS ) {

		for ( int32_t i = 0; i < mark.count; i++ ) {

			char letter = one.sheet->letters [ mark.first + i ];

			out.letter ( letter == '\n' ? ' ' : letter );

		}

		return;

	}

	if ( mark.kind == lathe::sketch_kind::GRAPH ) {

		out.number ( mark.count ).add ( mark.count == 1 ? " value" : " values" );

		if ( mark.count > 0 )
			out.add ( ", last " ).real ( one.sheet->numbers [ mark.first + mark.count - 1 ] );

		return;

	}

	place ( mark.from );

	if ( mark.kind == lathe::sketch_kind::SPHERE ) {

		out.add ( ", radius " ).fixed ( mark.to.x, 2 );

		return;

	}

	out.add ( mark.kind == lathe::sketch_kind::BOX ? ", size " : " to " );
	place ( mark.to );

}

void workshop::sketchbook_line ( const play::sketches_state& of, const play::sketch_seen& one, stock::writer& out ) {

	const play::sketch_mark& mark = *one.mark;

	out.add ( "tick " ).number ( mark.tick ).add ( ", " ).add ( of.names [ mark.name ].name ).add ( ", " ).add ( play::sketches_kinds [ static_cast < int32_t > ( mark.kind ) % SKETCHES_KINDS ] ).add ( ", " ).add ( of.systems [ mark.system ] );

	if ( mark.who >= 0 )
		out.add ( ", " ).add ( of.whos [ mark.who ].label ).add ( " @" ).natural ( of.whos [ mark.who ].id );

	out.add ( ": " );
	sketchbook_said ( one, out );
	out.letter ( '\n' );

}