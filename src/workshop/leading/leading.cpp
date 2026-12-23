#include "workshop/leading/leading.h"
#include "play/following/following.h"
#include "world/cells/cells.h"
#include "workshop/journal/journal.h"
#include "workshop/selecting/selecting.h"
#include "stock/strings/writer/writer.h"

void workshop::leading_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "entity_follow",
			.title = "Follow from here",
			.menu = "Entity/Follow from here",
			.description = "Makes entities follow another one from where they are now, or takes their present place as the one to keep when they follow something already.",
			.keywords = "follow constraint attach aim look at track copy parent offset",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = leading_follow,
			.arguments = {
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "What to follow, as @id; left out, what they follow already" },
				{ .name = "turn", .kind = argument_kind::CHOICE, .tip = "keep their own turn, copy the target's, or face it; same leaves it as it is", .fallback = "same", .choices = "same keep copy face" },
				{ .name = "ids", .tip = "The entities, as @id split by spaces or commas; the selection when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::leading_follow ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	int32_t type = in.types.follow;
	const char* named = given.get ( "target" );
	stock::text turn ( given.get ( "turn" ) );
	stock::list < uint64_t > ids;
	world::entity target;

	if ( !selecting_ids ( at, given, ids, out ) )
		return false;

	if ( named [ 0 ] != 0 ) {

		target = journal_entity ( *at.doc, actions_id ( named ) );

		if ( !target.valid ( ) || !world::transforms_placed ( in, target ) ) {

			out.message = stock::writer ( ).add ( named ).add ( target.valid ( ) ? " has no place in the scene to follow" : " is not an entity of the document" ).take ( );

			return false;

		}

	}

	for ( uint64_t id : ids ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !world::transforms_placed ( in, one ) || ( !target.valid ( ) && !world::world_has ( in, one, type ) ) ) {

			out.message = stock::writer ( ).add ( "@" ).natural ( id ).add ( world::transforms_placed ( in, one ) ? " follows nothing yet; name a target" : " has no place in the scene" ).take ( );

			return false;

		}

		if ( target.valid ( ) && play::following_leads ( in, target, one ) ) {

			out.message = stock::writer ( ).add ( "@" ).natural ( id ).add ( " cannot follow " ).add ( named ).add ( ", which moves with it" ).take ( );

			return false;

		}

	}

	for ( uint64_t id : ids ) {

		world::entity one = journal_entity ( *at.doc, id );
		lathe::follow how;

		if ( !world::world_has ( in, one, type ) && !journal_add ( *at.doc, id, "follow" ) ) {

			out.message = at.doc->problem;

			return false;

		}

		stock::text before = journal_capture ( in, one, type );

		world::cells_read ( in, one, type, how );

		if ( target.valid ( ) )
			how.targets [ 0 ] = world::cells_entity ( target );

		if ( turn == "keep" )
			how.turn = lathe::FOLLOW_KEEP;
		else if ( turn == "copy" )
			how.turn = lathe::FOLLOW_COPY;
		else if ( turn == "face" )
			how.turn = lathe::FOLLOW_FACE;

		play::following_hold ( in, one, how );
		world::cells_write ( in, one, type, how );
		journal_record ( *at.doc, id, type, before, "Follow from here" );

	}

	out.message = stock::writer ( ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity follows from here" : " entities follow from here" ).take ( );

	return true;

}