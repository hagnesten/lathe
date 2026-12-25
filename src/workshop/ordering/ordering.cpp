#include "workshop/ordering/ordering.h"
#include "workshop/journal/journal.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::ordering_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_reorder",
		.title = "Reorder entity",
		.shape = gui::glyph::HIERARCHY,
		.description = "Puts an entity right before or after another under the same parent, or among those without one, numbering all of them again in their new order, as one step.",
		.keywords = "reorder order sibling before after move up down arrange",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
		.run = ordering_reorder,
		.arguments = {
			{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to move", .required = true },
			{ .name = "beside", .kind = argument_kind::ENTITY, .tip = "The sibling it goes next to; it takes that sibling's parent", .required = true },
			{ .name = "after", .kind = argument_kind::TRUTH, .tip = "true puts it after the sibling, false before", .fallback = "false" }
		}
	} );

}

bool workshop::ordering_reorder ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	uint64_t beside = actions_id ( given.get ( "beside" ) );
	const char* after = given.get ( "after" );
	world::entity one = journal_entity ( doc, id );
	world::entity next = journal_entity ( doc, beside );
	world::entity parent = next.valid ( ) ? world::hierarchy_parent ( in, next ) : world::entity ( );

	if ( !one.valid ( ) || !next.valid ( ) || id == beside ) {

		out.message = stock::text ( "name two different entities of the document" );

		return false;

	}

	if ( parent.valid ( ) && ( parent == one || world::hierarchy_descends ( in, parent, one ) ) ) {

		out.message = stock::text ( "an entity cannot move under itself" );

		return false;

	}

	if ( world::scene_of ( in, one ) != world::scene_of ( in, next ) ) {

		out.message = stock::text ( JOURNAL_CROSSES );

		return false;

	}

	stock::list < uint64_t > order;
	stock::list < world::entity > tops;
	const world::entity* children = nullptr;
	int32_t count = 0;

	if ( parent.valid ( ) ) {

		count = world::hierarchy_children ( in, parent, children );

	} else {

		world::scene_tops ( in, world::scene_of ( in, next ), tops );
		children = tops.data ( );
		count = tops.count ( );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t key = world::scene_key ( in, children [ i ] );

		if ( key == id )
			continue;

		if ( key == beside && !( after && stock::text ( after ) == "true" ) )
			order.push ( id );

		order.push ( key );

		if ( key == beside && after && stock::text ( after ) == "true" )
			order.push ( id );

	}

	if ( !parent.valid ( ) ) {

		if ( world::hierarchy_parent ( in, one ).valid ( ) && !journal_move ( doc, id, 0, 0 ) )
			return false;

		for ( int32_t i = 0; i < order.count ( ); i++ )
			if ( !journal_order ( doc, order [ i ], i + 1 ) )
				return false;

		out.message = stock::writer ( ).add ( "now " ).number ( order.find ( id ) + 1 ).add ( " of " ).number ( order.count ( ) ).add ( " at the top" ).take ( );

		return true;

	}

	uint64_t holder = world::scene_key ( in, parent );
	for ( int32_t i = 0; i < order.count ( ); i++ )
		if ( !journal_move ( doc, order [ i ], holder, i ) )
			return false;

	out.message = stock::writer ( ).add ( "now " ).number ( order.find ( id ) + 1 ).add ( " of " ).number ( order.count ( ) ).add ( " under its parent" ).take ( );

	return true;

}