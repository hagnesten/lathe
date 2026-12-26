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
				{ .name = "color", .tip = "The mark's color, as red, green, blue and opacity from 0 to 1, such as 1 0.4 0.3 1" }
			}
		},
		{
			.name = "note_list",
			.title = "List notes",
			.shape = gui::glyph::LIST,
			.description = "Lists the notes of the open scenes, one a line as the entity's id, its name and the words, split by tabs.",
			.keywords = "comment remark annotation todo",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = noting_list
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

	world::query_walk walk;
	world::query_chunk chunk;

	out.clear ( );

	if ( in.types.scene_note < 0 )
		return;

	while ( world::query_each ( const_cast < world::world& > ( in ), in.types.scene_note, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			lathe::scene_note note;
			scene_remark made;

			if ( !world::cells_read ( in, chunk.ids [ i ], in.types.scene_note, note ) )
				continue;

			made.one = chunk.ids [ i ];
			made.id = world::scene_key ( in, made.one );
			made.words = stock::text ( world::cells_text ( in, note.words ) );
			made.color [ 0 ] = note.color.x;
			made.color [ 1 ] = note.color.y;
			made.color [ 2 ] = note.color.z;
			made.color [ 3 ] = 1.0f;
			out.push ( stock::move ( made ) );

		}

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

	if ( !id && !at.selection.empty ( ) )
		id = at.selection.back ( );

	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( id ? "the scene has no such entity" : "select the entity the note is for" );

		return false;

	}

	bool had = world::world_has ( in, one, in.types.scene_note );
	stock::lines_writer quoted;

	stock::lines_text ( quoted, words.empty ( ) ? NOTING_FIRST : words.get ( ) );

	if ( ( !had || !words.empty ( ) ) && !journal_set ( *at.doc, id, NOTING_WORDS, quoted.out.get ( ) ) )
		return false;

	if ( !color.empty ( ) && !journal_set ( *at.doc, id, NOTING_COLOR, color.get ( ) ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( had ? "changed the note on " : "put a note on " ).add ( naming_title ( in, one ) ).take ( );

	return true;

}

bool workshop::noting_list ( action_context& at, const action_values&, action_result& out ) {

	const world::world& in = *at.doc->in;
	stock::list < scene_remark > notes;
	stock::writer lines;

	noting_gather ( in, notes );

	for ( const scene_remark& one : notes )
		lines.letter ( '@' ).natural ( one.id ).letter ( '\t' ).add ( naming_title ( in, one.one ) ).letter ( '\t' ).add ( noting_line ( one.words ) ).letter ( '\n' );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( notes.count ( ) ).add ( notes.count ( ) == 1 ? " note" : " notes" ).take ( );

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