#include "workshop/staying/staying.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "play/staying/staying.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/writer/writer.h"

void workshop::staying_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "still_mark",
			.title = "Still or moving",
			.shape = gui::glyph::LOCK,
			.description = "Marks the selected entities and what is under them as still, which says that they never move, or takes the mark off when the first of them has it. Baked light, drawing and navigation go by it, and the log warns when one moves anyway. What a body or a walker moves is left out.",
			.menu = "Entity/Still or moving",
			.keywords = "static still never move moves movable stationary fixed bake lightmap navigation",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = staying_mark,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selected ones when left out" },
				{ .name = "still", .kind = argument_kind::CHOICE, .tip = "The other one when left out", .choices = "on off" },
				{ .name = "below", .kind = argument_kind::CHOICE, .tip = "Whether what is under them is marked too", .fallback = "on", .choices = "on off" }
			}
		},
		{
			.name = "still_list",
			.title = "List still entities",
			.shape = gui::glyph::LIST,
			.description = "Lists the still entities of the open scenes, one a line as the entity's id, its name and, if something moves it anyway, what does, split by tabs.",
			.keywords = "static still never move stationary fixed",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = staying_list
		}
	};

	actions_rows ( registry, rows );

}

void workshop::staying_gather ( const world::world& in, world::entity top, bool below, stock::group < uint64_t >& known, stock::list < world::entity >& out ) {

	int32_t from = out.count ( );

	if ( !known.add ( world::entity_bits ( top ) ) )
		return;

	out.push ( top );

	for ( int32_t i = from; below && i < out.count ( ); i++ ) {

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, out [ i ], children );

		for ( int32_t c = 0; c < count; c++ )
			if ( world::hierarchy_parent ( in, children [ c ] ) == out [ i ] && known.add ( world::entity_bits ( children [ c ] ) ) )
				out.push ( children [ c ] );

	}

}

bool workshop::staying_mark ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t only = actions_id ( given.get ( "id" ) );
	stock::text wanted ( given.get ( "still" ) );
	bool below = !stock::equal ( given.get ( "below" ), "off" );
	stock::list < uint64_t > asked = at.selection;
	stock::list < world::entity > found;
	stock::group < uint64_t > known;
	stock::list < uint64_t > changing;
	world::entity first;
	int32_t moving = 0;

	if ( only ) {

		asked.clear ( );
		asked.push ( only );

	}

	for ( uint64_t id : asked ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) )
			continue;

		first = first.valid ( ) ? first : one;

		staying_gather ( in, one, below, known, found );

	}

	if ( !first.valid ( ) ) {

		out.message = stock::text ( only ? "the scene has no such entity" : "select what never moves" );

		return false;

	}

	bool still = wanted.empty ( ) ? !world::world_has ( in, first, in.types.still ) : wanted == "on";
	stock::text why;

	for ( world::entity one : found ) {

		play::staying_push push;

		if ( still && play::staying_pushed ( in, one, push ) ) {

			if ( moving++ == 0 )
				why = stock::writer ( ).add ( naming_title ( in, one ) ).add ( " cannot be still: " ).add ( play::staying_why ( in, one, push ) ).take ( );

			continue;

		}

		if ( world::world_has ( in, one, in.types.still ) != still )
			changing.push ( world::scene_key ( in, one ) );

	}

	if ( still && moving == found.count ( ) ) {

		out.message = why;

		return false;

	}

	for ( uint64_t id : changing )
		if ( !( still ? journal_add ( *at.doc, id, "still" ) : journal_remove ( *at.doc, id, "still" ) ) )
			return false;

	stock::writer said;

	said.number ( changing.count ( ) ).add ( changing.count ( ) == 1 ? " entity is " : " entities are " ).add ( still ? "now still" : "no longer still" );

	if ( moving > 0 )
		said.add ( "; " ).number ( moving ).add ( " left out, as " ).add ( moving == 1 ? "it moves" : "they move" );

	out.message = said.take ( );

	return true;

}

bool workshop::staying_list ( action_context& at, const action_values&, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::list < world::entity > found;
	stock::writer lines;
	int32_t wrong = 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::world_has ( in, one, in.types.still ) )
			found.push ( one );

	}

	stock::sort_stable ( found, [ & ] ( world::entity a, world::entity b ) { return world::scene_before ( in, a, b ); } );

	for ( world::entity one : found ) {

		play::staying_push push;

		lines.letter ( '@' ).natural ( world::scene_key ( in, one ) ).letter ( '\t' ).add ( naming_title ( in, one ) );

		if ( play::staying_pushed ( in, one, push ) ) {

			lines.letter ( '\t' ).add ( play::staying_why ( in, one, push ) );
			wrong++;

		}

		lines.letter ( '\n' );

	}

	out.value = lines.take ( );

	stock::writer said;

	said.number ( found.count ( ) ).add ( found.count ( ) == 1 ? " still entity" : " still entities" );

	if ( wrong > 0 )
		said.add ( "; " ).number ( wrong ).add ( wrong == 1 ? " is moved anyway" : " are moved anyway" );

	out.message = said.take ( );

	return true;

}

stock::text workshop::staying_wrong ( const world::world& in, world::entity one ) {

	play::staying_push push;

	if ( !play::staying_pushed ( in, one, push ) )
		return stock::text ( );

	return stock::writer ( ).add ( "Not still: " ).add ( play::staying_why ( in, one, push ) ).take ( );

}