#include "workshop/stenciling/stenciling.h"
#include "workshop/journal/journal.h"
#include "workshop/selecting/selecting.h"
#include "stock/strings/writer/writer.h"

void workshop::stenciling_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "entity_cut",
			.title = "Cut by a stencil",
			.description = "Draws 2D entities, with all under them, only inside or only outside what another entity draws, which becomes their stencil. It is one step.",
			.keywords = "mask clip stencil reveal hole window sprite 2d draw",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stenciling_cut,
			.arguments = {
				{ .name = "by", .kind = argument_kind::ENTITY, .tip = "The entity whose drawing cuts, as @id", .required = true },
				{ .name = "ids", .tip = "The entities to cut, as @id split by spaces or commas; the selection when left out" },
				{ .name = "outside", .kind = argument_kind::TRUTH, .tip = "Show what lies outside the stencil instead of inside it", .fallback = "false" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::stenciling_cut ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t by = actions_id ( given.get ( "by" ) );
	world::entity stencil = journal_entity ( *at.doc, by );
	const char* outside = stock::equal ( given.get ( "outside" ), "true" ) ? "true" : "false";
	stock::text name = stock::writer ( ).letter ( '@' ).natural ( by ).take ( );
	stock::list < uint64_t > ids;
	int32_t cut = 0;

	if ( !by || !stencil.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( !selecting_ids ( at, given, ids, out ) )
		return false;

	for ( uint64_t id : ids ) {

		if ( id == by )
			continue;

		if ( !journal_set ( *at.doc, id, "cut_2d.by", name.get ( ) ) || !journal_set ( *at.doc, id, "cut_2d.outside", outside ) )
			return false;

		cut++;

	}

	if ( cut == 0 ) {

		out.message = stock::text ( "an entity cannot cut itself; select the ones to cut" );

		return false;

	}

	if ( !world::world_has ( in, stencil, in.types.stencil_2d ) && !journal_set ( *at.doc, by, "stencil_2d.edge", "0" ) )
		return false;

	out.message = stock::writer ( ).number ( cut ).add ( cut == 1 ? " entity is cut by " : " entities are cut by " ).add ( name.get ( ) ).take ( );

	return true;

}