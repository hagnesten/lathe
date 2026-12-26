#include "workshop/noting/noting.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/scenes/scenes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/writer/writer.h"

void workshop::noting_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "note_write",
			.title = "Write note",
			.shape = gui::glyph::FLAG,
			.description = "Puts a note on an entity, or changes the words or the color of the one it has. The scene view shows it as a mark with its words. Notes stay out of the shipped game.",
			.menu = "Entity/Write note",
			.keywords = "comment remark annotation sticky todo reminder label mark",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = noting_write,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selected one when left out" },
				{ .name = "words", .tip = "What the note says; a new note says Note when left out" },
				{ .name = "color", .tip = "The mark's color, as red, green, blue and opacity from 0 to 1, such as 1 0.4 0.3 1" },
				{ .name = "author", .tip = "Who wrote it; a new note takes the name used for editing together when left out" }
			}
		},
		{
			.name = "note_close",
			.title = "Mark note as done",
			.shape = gui::glyph::CHECK,
			.description = "Marks a note as done, which hides its mark in the scene view and moves it out of the list of open notes, or opens it again. Left out, done changes to the other one.",
			.keywords = "comment remark annotation todo resolve finish complete",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = noting_close,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the note, as @id; the selected one when left out" },
				{ .name = "done", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "on off" }
			}
		},
		{
			.name = "note_list",
			.title = "List notes",
			.shape = gui::glyph::LIST,
			.description = "Lists the notes of the open scenes, one a line as the entity's id, its name, open or done, who wrote it and the words, split by tabs.",
			.keywords = "comment remark annotation todo",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = noting_list,
			.arguments = {
				{ .name = "which", .kind = argument_kind::CHOICE, .tip = "Which notes to list", .fallback = "all", .choices = "open done all" },
				{ .name = "author", .tip = "Only those of this author" }
			}
		},
		{
			.name = "note_go",
			.title = "Go to note",
			.shape = gui::glyph::TARGET,
			.description = "Selects an entity with a note and moves the scene view to it.",
			.keywords = "comment remark annotation jump find",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = noting_go,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the note, as @id", .required = true } }
		},
		{
			.name = "note_show",
			.title = "Show notes",
			.shape = gui::glyph::EYE,
			.description = "Shows the notes in the scene view, or hides them. Left out, shown changes to the other one.",
			.keywords = "comment remark annotation hide marks scene view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = noting_show,
			.arguments = { { .name = "shown", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "on off" } }
		}
	};

	actions_rows ( registry, rows );

}

void workshop::noting_gather ( const world::world& in, stock::list < scene_remark >& out ) {

	out.clear ( );

	if ( in.types.scene_note < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		lathe::scene_note note;
		scene_remark made;

		made.one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !made.one.valid ( ) || !world::cells_read ( in, made.one, in.types.scene_note, note ) )
			continue;

		made.id = world::scene_key ( in, made.one );
		made.words = stock::text ( world::cells_text ( in, note.words ) );
		made.author = stock::text ( world::cells_text ( in, note.author ) );
		made.done = note.done;
		made.color [ 0 ] = note.color.x;
		made.color [ 1 ] = note.color.y;
		made.color [ 2 ] = note.color.z;
		made.color [ 3 ] = 1.0f;
		out.push ( stock::move ( made ) );

	}

	stock::sort_stable ( out, [ & ] ( const scene_remark& a, const scene_remark& b ) { return world::scene_before ( in, a.one, b.one ); } );

}

stock::text workshop::noting_line ( const stock::text& words ) {

	stock::writer made;

	for ( int32_t i = 0; i < words.size ( ); i++ )
		made.letter ( words.get ( ) [ i ] == '\n' || words.get ( ) [ i ] == '\t' || words.get ( ) [ i ] == '\r' ? ' ' : words.get ( ) [ i ] );

	return made.take ( );

}

bool workshop::noting_write ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	stock::text words ( given.get ( "words" ) );
	stock::text color ( given.get ( "color" ) );
	stock::text author ( given.get ( "author" ) );

	if ( !id && !at.selection.empty ( ) )
		id = at.selection.back ( );

	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( id ? "the scene has no such entity" : "select the entity the note is for" );

		return false;

	}

	bool had = world::world_has ( in, one, in.types.scene_note );
	stock::lines_writer quoted;
	stock::lines_writer named;

	if ( !had && author.empty ( ) && at.person )
		author = *at.person;

	stock::lines_text ( quoted, words.empty ( ) ? NOTING_FIRST : words.get ( ) );

	if ( ( !had || !words.empty ( ) ) && !journal_set ( *at.doc, id, NOTING_WORDS, quoted.out.get ( ) ) )
		return false;

	if ( !color.empty ( ) && !journal_set ( *at.doc, id, NOTING_COLOR, color.get ( ) ) )
		return false;

	stock::lines_text ( named, author.get ( ) );

	if ( !author.empty ( ) && !journal_set ( *at.doc, id, NOTING_AUTHOR, named.out.get ( ) ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( had ? "changed the note on " : "put a note on " ).add ( naming_title ( in, one ) ).take ( );

	return true;

}

bool workshop::noting_wanted ( const scene_remark& one, int32_t which, const stock::text& author ) {

	return ( which == NOTING_EVERY || one.done == ( which == NOTING_CLOSED ) ) && ( author.empty ( ) || one.author == author );

}

bool workshop::noting_close ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	const char* done = given.get ( "done" );
	lathe::scene_note note;

	if ( !id && !at.selection.empty ( ) )
		id = at.selection.back ( );

	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.scene_note, note ) ) {

		out.message = stock::text ( one.valid ( ) ? "that entity has no note" : id ? "the scene has no such entity" : "select the entity with the note" );

		return false;

	}

	bool closed = done && done [ 0 ] ? stock::equal ( done, "on" ) : !note.done;

	if ( closed != note.done && !journal_set ( *at.doc, id, NOTING_DONE, closed ? "true" : "false" ) )
		return false;

	out.message = stock::writer ( ).add ( closed ? "the note is done on " : "the note is open again on " ).add ( naming_title ( in, one ) ).take ( );

	return true;

}

bool workshop::noting_list ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	stock::list < scene_remark > notes;
	stock::writer lines;
	const char* asked = given.get ( "which" );
	stock::text author ( given.get ( "author" ) );
	int32_t which = stock::equal ( asked, "open" ) ? NOTING_OPEN : stock::equal ( asked, "done" ) ? NOTING_CLOSED : NOTING_EVERY;
	int32_t count = 0;

	noting_gather ( in, notes );

	for ( const scene_remark& one : notes ) {

		if ( !noting_wanted ( one, which, author ) )
			continue;

		lines.letter ( '@' ).natural ( one.id ).letter ( '\t' ).add ( naming_title ( in, one.one ) ).letter ( '\t' ).add ( one.done ? "done" : "open" ).letter ( '\t' ).add ( noting_line ( one.author ) ).letter ( '\t' ).add ( noting_line ( one.words ) ).letter ( '\n' );
		count++;

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " note" : " notes" ).take ( );

	return true;

}

bool workshop::noting_go ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) || !world::world_has ( in, one, in.types.scene_note ) ) {

		out.message = stock::text ( one.valid ( ) ? "that entity has no note" : "the scene has no such entity" );

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	at.handles->frame = true;
	out.message = stock::writer ( ).add ( "went to the note on " ).add ( naming_title ( in, one ) ).take ( );

	return true;

}

bool workshop::noting_show ( action_context& at, const action_values& given, action_result& out ) {

	const char* shown = given.get ( "shown" );

	at.handles->notes = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !at.handles->notes;
	out.message = stock::text ( at.handles->notes ? "the scene view shows the notes" : "the scene view hides the notes" );

	return true;

}