#include "workshop/switching/switching.h"
#include "workshop/journal/journal.h"
#include "workshop/selecting/selecting.h"
#include "stock/strings/writer/writer.h"

void workshop::switching_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "entity_turn",
			.title = "Turn on or off",
			.description = "Turns entities off or on again. While one is off, it and everything under it keeps its values but is neither drawn, heard, simulated nor seen by the game's queries.",
			.menu = "Entity/Turn on or off",
			.shortcut = "Alt+Shift+A",
			.keywords = "turn switch on off enable disable active inactive deactivate activate",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = switching_turn,
			.arguments = {
				{ .name = "ids", .tip = "The entities, as @id split by spaces or commas; the selection when left out" },
				{ .name = "on", .kind = argument_kind::CHOICE, .tip = "toggle turns them off unless all are off already", .fallback = "toggle", .choices = "toggle true false" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::switching_turn ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < uint64_t > ids;
	stock::text wanted ( given.get ( "on" ) );

	if ( !selecting_ids ( at, given, ids, out ) )
		return false;

	const world::world& in = *at.doc->in;
	const char* type = in.types.types [ in.types.switched_off ].name.get ( );
	bool off = true;
	int32_t turned = 0;

	for ( uint64_t id : ids )
		off = off && world::world_has ( in, journal_entity ( *at.doc, id ), in.types.switched_off );

	bool on = wanted == "true" || ( !( wanted == "false" ) && off );

	for ( uint64_t id : ids ) {

		if ( world::world_has ( in, journal_entity ( *at.doc, id ), in.types.switched_off ) != on )
			continue;

		if ( !( on ? journal_remove ( *at.doc, id, type ) : journal_add ( *at.doc, id, type ) ) ) {

			out.message = at.doc->problem;

			return false;

		}

		turned++;

	}

	out.message = stock::writer ( ).add ( "Turned " ).add ( on ? "on " : "off " ).number ( turned ).add ( turned == 1 ? " entity" : " entities" ).take ( );

	return true;

}