#include "workshop/ordering/ordering.h"
#include "workshop/journal/journal.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::ordering_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = true;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to move", true, "" ) );
	made.arguments.push ( actions_argument ( "beside", argument_kind::ENTITY, "The sibling it goes next to; it takes that sibling's parent", true, "" ) );
	made.arguments.push ( actions_argument ( "after", argument_kind::TRUTH, "true puts it after the sibling, false before", false, "false" ) );
	made.name = stock::text ( "entity_reorder" );
	made.title = stock::text ( "Reorder entity" );
	made.description = stock::text ( "Puts an entity right before or after another under the same parent, numbering every child of that parent again in their new order, as one step." );
	made.keywords = stock::text ( "reorder order sibling before after move up down arrange" );
	made.run = ordering_reorder;
	actions_register ( registry, made, why );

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

	if ( !parent.valid ( ) ) {

		out.message = stock::text ( "top entities keep the order of their ids; only children can be put in order" );

		return false;

	}

	if ( parent == one || world::hierarchy_descends ( in, parent, one ) ) {

		out.message = stock::text ( "an entity cannot move under itself" );

		return false;

	}

	stock::list < uint64_t > order;
	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( in, parent, children );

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

	uint64_t holder = world::scene_key ( in, parent );

	for ( int32_t i = 0; i < order.count ( ); i++ )
		if ( !journal_move ( doc, order [ i ], holder, i ) )
			return false;

	out.message = stock::text ( stock::writer ( ).add ( "now " ).number ( order.find ( id ) + 1 ).add ( " of " ).number ( order.count ( ) ).add ( " under its parent" ).get ( ) );

	return true;

}