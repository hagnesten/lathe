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
			.menu = "Entity/Camera part",
			.keywords = "split screen camera view half quarter picture in picture inset minimap player",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = splitting_run,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The camera, as @id", .required = true },
				{ .name = "place", .kind = argument_kind::CHOICE, .tip = "The part of the screen: all of it, a half, a quarter, or an inset near the top right corner", .required = true, .choices = "whole left right top bottom top_left top_right bottom_left bottom_right inset" }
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