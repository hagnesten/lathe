#include "workshop/splitting/splitting.h"
#include "workshop/journal/journal.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::splitting_place workshop::splitting_places [ SPLITTING_PLACES ] = {
	{ "whole", "0 0 1 1" },
	{ "left", "0 0 0.5 1" },
	{ "right", "0.5 0 0.5 1" },
	{ "top", "0 0 1 0.5" },
	{ "bottom", "0 0.5 1 0.5" },
	{ "top_left", "0 0 0.5 0.5" },
	{ "top_right", "0.5 0 0.5 0.5" },
	{ "bottom_left", "0 0.5 0.5 0.5" },
	{ "bottom_right", "0.5 0.5 0.5 0.5" },
	{ "inset", "0.7 0.05 0.25 0.25" }
};

void workshop::splitting_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "camera_part",
			.title = "Show camera on part of the screen",
			.description = "Has a 2D or 3D camera fill a half, a quarter or a corner of the screen instead of all of it, for split screen or a picture in the picture. It is one step.",
			.menu = "Entity/Camera/Camera part",
			.keywords = "split screen camera view half quarter picture in picture inset minimap player",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = splitting_run,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The camera, as @id", .required = true },
				{ .name = "place", .kind = argument_kind::CHOICE, .tip = "The part of the screen: all of it, a half, a quarter, or an inset near the top right corner", .required = true, .choices = "whole left right top bottom top_left top_right bottom_left bottom_right inset" }
			}
		},
		{
			.name = "camera_parting",
			.title = "Split screen when players part",
			.description = "Lets two cameras share the screen while two players are near each other and give each half when they part, with a line that moves in from the edge. It goes on the first player's camera and is one step.",
			.menu = "Entity/Camera/Split screen when players part",
			.keywords = "split screen dynamic line two players coop camera half merge",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = splitting_part,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The first player's camera, as @id", .required = true },
				{ .name = "other", .kind = argument_kind::ENTITY, .tip = "The second player's camera, as @id", .required = true },
				{ .name = "first", .kind = argument_kind::ENTITY, .tip = "The first player, as @id", .required = true },
				{ .name = "second", .kind = argument_kind::ENTITY, .tip = "The second player, as @id", .required = true },
				{ .name = "stacked", .kind = argument_kind::CHOICE, .tip = "Whether the first camera is above the other instead of beside it", .fallback = "false", .choices = "false true" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::splitting_run ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity camera = journal_entity ( *at.doc, id );
	bool flat = camera.valid ( ) && world::world_has ( in, camera, in.types.camera_2d );
	bool solid = camera.valid ( ) && world::world_has ( in, camera, in.types.camera_3d );
	const char* asked = given.get ( "place" );
	const splitting_place* place = nullptr;

	for ( const splitting_place& one : splitting_places )
		if ( stock::equal ( asked, one.name ) )
			place = &one;

	if ( !place || ( !flat && !solid ) ) {

		out.message = stock::text ( place ? "that is no entity with a camera_2d or a camera_3d" : "the place is whole, left, right, top, bottom, top_left, top_right, bottom_left, bottom_right or inset" );

		return false;

	}

	out.message = stock::writer ( ).add ( "the camera fills this part of the screen: " ).add ( place->name ).take ( );

	return ( !flat || journal_set ( *at.doc, id, "camera_2d.view", place->view ) ) && ( !solid || journal_set ( *at.doc, id, "camera_3d.view", place->view ) );

}

bool workshop::splitting_camera ( const action_context& at, uint64_t id ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );

	return one.valid ( ) && ( world::world_has ( in, one, in.types.camera_2d ) || world::world_has ( in, one, in.types.camera_3d ) );

}

bool workshop::splitting_part ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	uint64_t other = actions_id ( given.get ( "other" ) );
	uint64_t first = actions_id ( given.get ( "first" ) );
	uint64_t second = actions_id ( given.get ( "second" ) );

	if ( id == other || !splitting_camera ( at, id ) || !splitting_camera ( at, other ) ) {

		out.message = stock::text ( "id and other are two entities, each with a camera_2d or a camera_3d" );

		return false;

	}

	if ( first == second || !journal_entity ( *at.doc, first ).valid ( ) || !journal_entity ( *at.doc, second ).valid ( ) ) {

		out.message = stock::text ( "first and second are the two players whose distance counts" );

		return false;

	}

	out.message = stock::text ( "the screen splits when the two players part" );

	return journal_set ( *at.doc, id, "parting.other", given.get ( "other" ) )
		&& journal_set ( *at.doc, id, "parting.first", given.get ( "first" ) )
		&& journal_set ( *at.doc, id, "parting.second", given.get ( "second" ) )
		&& journal_set ( *at.doc, id, "parting.stacked", given.get ( "stacked" ) );

}