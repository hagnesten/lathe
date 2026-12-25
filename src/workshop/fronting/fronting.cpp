#include "workshop/fronting/fronting.h"
#include "workshop/journal/journal.h"
#include "workshop/selecting/selecting.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "sdk/lathe/lathe.h"

void workshop::fronting_register ( action_registry& registry ) {

	const argument_row ids = { .name = "ids", .tip = "The entities, as @id split by spaces or commas; the selection when left out" };
	const action_row rows [ ] = {
		{
			.name = "entity_front",
			.title = "Draw one layer nearer",
			.description = "Moves 2D entities, with all under them, one drawing layer up, so they draw over everything on the layers below whatever its depth. It is one step.",
			.menu = "Entity/2D tools/Draw nearer",
			.keywords = "layer order front forward raise above sort 2d sprite draw",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = fronting_raise,
			.arguments = { ids }
		},
		{
			.name = "entity_behind",
			.title = "Draw one layer farther",
			.description = "Moves 2D entities, with all under them, one drawing layer down, so everything on the layers above draws over them whatever its depth. It is one step.",
			.menu = "Entity/2D tools/Draw farther",
			.keywords = "layer order back backward behind lower below sort 2d sprite draw",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = fronting_lower,
			.arguments = { ids }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::fronting_raise ( action_context& at, const action_values& given, action_result& out ) {

	return fronting_move ( at, given, 1, out );

}

bool workshop::fronting_lower ( action_context& at, const action_values& given, action_result& out ) {

	return fronting_move ( at, given, -1, out );

}

bool workshop::fronting_move ( action_context& at, const action_values& given, int32_t by, action_result& out ) {

	const world::world& in = *at.doc->in;
	stock::list < uint64_t > ids;
	int32_t layer = 0;

	if ( !selecting_ids ( at, given, ids, out ) )
		return false;

	for ( uint64_t id : ids ) {

		lathe::order_2d order;

		world::cells_read ( in, journal_entity ( *at.doc, id ), in.types.order_2d, order );
		layer = stock::clamp ( order.layer, -FRONTING_LAYER_MOST, FRONTING_LAYER_MOST ) + by;

		if ( !journal_set ( *at.doc, id, "order_2d.layer", stock::writer ( ).number ( layer ).take ( ).get ( ) ) )
			return false;

	}

	stock::writer said;

	if ( ids.count ( ) == 1 )
		out.message = said.add ( "it draws on layer " ).number ( layer ).take ( );
	else
		out.message = said.number ( ids.count ( ) ).add ( by > 0 ? " entities draw one layer nearer" : " entities draw one layer farther" ).take ( );

	return true;

}