#include "workshop/retaining/retaining.h"
#include "workshop/journal/journal.h"
#include "world/leftovers/leftovers.h"
#include "world/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::retaining_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "leftovers_list",
			.title = "Values without code",
			.description = "Lists the values in the scene that the game's code has no place for, one per line as they stand in the scene file. They are kept and saved, and go back in place when the code has their component and field again.",
			.keywords = "leftover missing script component field removed renamed unknown",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = retaining_list
		},
		{
			.name = "leftovers_drop",
			.title = "Drop values without code",
			.description = "Removes the values that the game's code has no place for from the scene, from one entity or from all of them.",
			.keywords = "leftover missing script component field clean up remove",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = retaining_drop,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity; without one, every entity of the scene" },
				{ .name = "type", .tip = "Only the values of this component, such as game::enemy" }
			}
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::retaining_words ( const world::world& in ) {

	int32_t count = world::leftovers_count ( in );

	if ( count == 0 )
		return stock::text ( );

	return stock::writer ( ).number ( count ).add ( count == 1 ? " value has no place in the game's code; it is kept" : " values have no place in the game's code; they are kept" ).add ( " and listed by leftovers_list" ).take ( );

}

bool workshop::retaining_list ( action_context& at, const action_values&, action_result& out ) {

	const world::world& in = *at.doc->in;
	stock::lines_writer lines;

	for ( const world::leftover_set& set : in.leftovers.sets.values )
		world::leftovers_write ( in, set.holder, nullptr, lines );

	int32_t count = world::leftovers_count ( in );

	out.value = lines.out.take ( );
	out.message = count == 0 ? stock::text ( "every value of the scene has its place in the code" ) : stock::writer ( ).number ( count ).add ( count == 1 ? " value without code" : " values without code" ).take ( );

	return true;

}

bool workshop::retaining_drop ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t only = given.get ( "id" ) ? actions_id ( given.get ( "id" ) ) : 0;
	const char* type = given.get ( "type" ) && *given.get ( "type" ) ? given.get ( "type" ) : nullptr;
	int32_t before = world::leftovers_count ( in );
	stock::list < uint64_t > ids;

	for ( const world::leftover_set& set : in.leftovers.sets.values )
		if ( only == 0 || world::scene_key ( in, set.holder ) == only )
			ids.push ( world::scene_key ( in, set.holder ) );

	for ( uint64_t id : ids )
		retaining_drop_from ( *at.doc, id, type );

	int32_t dropped = before - world::leftovers_count ( in );

	out.message = dropped == 0 ? stock::text ( "there is no such value" ) : stock::writer ( ).add ( "dropped " ).number ( dropped ).add ( dropped == 1 ? " value" : " values" ).take ( );

	return dropped > 0;

}

void workshop::retaining_drop_from ( document& doc, uint64_t id, const char* type ) {

	journal_op op;
	world::entity one = journal_entity ( doc, id );
	bool own = !doc.open;

	op.id = id;
	op.before = journal_capture ( *doc.in, one, TYPES_NONE );

	if ( world::leftovers_drop ( *doc.in, one, type ) == 0 )
		return;

	op.after = journal_capture ( *doc.in, one, TYPES_NONE );

	if ( own )
		journal_begin ( doc, "Drop values without code", "" );

	doc.pending.ops.push ( stock::move ( op ) );

	if ( own )
		journal_end ( doc );

}