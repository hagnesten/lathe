#include "workshop/overseeing/overseeing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/latching/latching.h"
#include "workshop/playing/playing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/picture/picture.h"
#include "play/session/session.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"

void workshop::overseeing_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	const action_row rows [ ] = {
		{
			.name = "overhead_make",
			.title = "Create overhead picture",
			.description = "Adds an area above the whole level, or above what is selected, that overhead_draw draws from straight above into a picture, for a map in the game. It is one step.",
			.menu = "Entity/World/New overhead picture",
			.keywords = "minimap map overview radar top down orthographic picture level floor plan",
			.needs = editing,
			.run = overseeing_make
		},
		{
			.name = "overhead_draw",
			.title = "Draw overhead pictures",
			.description = "Draws every overhead_3d of the scene, or only one, into its picture file as the level looks now.",
			.menu = "Entity/World/Draw overhead pictures",
			.keywords = "minimap map overview radar render update refresh top down",
			.needs = editing,
			.run = overseeing_draw,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the overhead_3d, as @id; none for all", .fallback = "none" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::overseeing_box ( action_context& at, stock::vector3d& least, stock::vector3d& most ) {

	const world::world& in = *at.doc->in;
	latch_shelf shelf;
	bool chosen = false;
	bool any = false;

	latching_root ( shelf, browsing_root ( *at.game ) );

	for ( int32_t pass = 0; pass < 2 && !any; pass++ ) {

		chosen = pass == 0;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || !world::world_shown ( in, one ) || ( chosen && at.selection.find ( world::scene_key ( in, one ) ) < 0 ) )
				continue;

			world::placed_transform placed = play::drawing_place ( in, one );
			stock::vector3 low;
			stock::vector3 high;
			lathe::heights_3d ground;

			if ( world::cells_read ( in, one, in.types.heights_3d, ground ) ) {

				low = { ground.size.x * -0.5f, 0.0f, ground.size.z * -0.5f };
				high = { ground.size.x * 0.5f, ground.size.y, ground.size.z * 0.5f };

			} else {

				const latch_mesh* mesh = latching_mesh ( shelf, in, one );

				if ( !mesh )
					continue;

				low = mesh->low;
				high = mesh->high;

			}

			for ( int32_t corner = 0; corner < 8; corner++ ) {

				double spot [ 3 ] = { };

				latching_place ( placed, { corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y, corner & 4 ? high.z : low.z }, spot );
				least = any ? stock::vector3d { stock::min ( least.x, spot [ 0 ] ), stock::min ( least.y, spot [ 1 ] ), stock::min ( least.z, spot [ 2 ] ) } : stock::vector3d { spot [ 0 ], spot [ 1 ], spot [ 2 ] };
				most = any ? stock::vector3d { stock::max ( most.x, spot [ 0 ] ), stock::max ( most.y, spot [ 1 ] ), stock::max ( most.z, spot [ 2 ] ) } : least;
				any = true;

			}

		}

	}

	return any;

}

bool workshop::overseeing_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	stock::vector3d least;
	stock::vector3d most;

	if ( !overseeing_box ( at, least, most ) ) {

		out.message = stock::text ( "there is nothing in 3D to look down on" );

		return false;

	}

	uint64_t id = journal_create ( doc );
	stock::text file = stock::writer ( ).add ( OVERSEEING_FOLDER ).add ( stock::path_stem ( at.game->scene ) ).letter ( '-' ).natural ( id ).add ( ".png" ).take ( );
	double wide = stock::max ( ( most.x - least.x ) * OVERSEEING_ROOM, 1.0 );
	double deep = stock::max ( ( most.z - least.z ) * OVERSEEING_ROOM, 1.0 );
	double tall = stock::max ( most.y - least.y, 1.0 ) + 1.0;
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Overhead picture\"" ) && journal_set ( doc, id, "position.value", stock::writer ( ).fixed ( ( least.x + most.x ) * 0.5, 3 ).letter ( ' ' ).fixed ( most.y + 0.5, 3 ).letter ( ' ' ).fixed ( ( least.z + most.z ) * 0.5, 3 ).get ( ) );

	fine = fine && journal_set ( doc, id, "overhead_3d.size", stock::writer ( ).fixed ( wide, 2 ).letter ( ' ' ).fixed ( deep, 2 ).get ( ) );
	fine = fine && journal_set ( doc, id, "overhead_3d.height", stock::writer ( ).fixed ( tall, 2 ).get ( ) );
	fine = fine && journal_set ( doc, id, "overhead_3d.file", actions_quoted ( file ).get ( ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "overhead_draw draws it; lower the entity under a ceiling to see the floor below" );

	return true;

}

void workshop::overseeing_clear ( world::world& in ) {

	const int32_t types [ 4 ] = { in.types.camera_3d, in.types.camera_2d, in.types.fog_3d, in.types.mist_3d };

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		for ( int32_t type : types )
			if ( one.valid ( ) && type >= 0 && world::world_has ( in, one, type ) )
				world::world_remove ( in, one, type );

	}

}

bool workshop::overseeing_shoot ( action_context& at, uint64_t id, stock::text& path, stock::text& why ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	lathe::overhead_3d what;

	if ( !world::cells_read ( in, one, in.types.overhead_3d, what ) || !( what.size.x > 0.0f ) || !( what.size.y > 0.0f ) || !( what.height > 0.0f ) ) {

		why = stock::text ( "the entity has no overhead_3d with a size and a height" );

		return false;

	}

	path = stock::text ( world::cells_text ( in, what.file ) );

	if ( !path.ends ( ".png" ) ) {

		why = stock::text ( "file has to name a .png in the game's folder" );

		return false;

	}

	stock::text full = stock::path_join ( browsing_root ( *at.game ), path );
	world::placed_transform placed = play::drawing_place ( in, one );
	stock::list < code::module_entry > none;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > whole;
	float longer = stock::max ( what.size.x, what.size.y );
	float side = static_cast < float > ( stock::clamp < uint32_t > ( what.pixels, 16, 4096 ) );
	int32_t width = stock::max ( 16, static_cast < int32_t > ( side * what.size.x / longer + 0.5f ) );
	int32_t height = stock::max ( 16, static_cast < int32_t > ( side * what.size.y / longer + 0.5f ) );
	play::play_state& play = *at.play;

	if ( !play::play_start ( play, in, none ) ) {

		why = play.problem;
		play::play_stop ( play );

		return false;

	}

	world::world& copy = *play.in;

	overseeing_clear ( copy );

	world::entity eye = world::world_create ( copy );
	lathe::camera_3d lens;
	lathe::position spot;
	lathe::rotation turn;
	stock::quaternion down = placed.rotation * stock::quaternion { -0.70710678f, 0.0f, 0.0f, 0.70710678f };

	world::world_add ( copy, eye, copy.types.position );
	world::world_add ( copy, eye, copy.types.rotation );
	world::world_add ( copy, eye, copy.types.camera_3d );
	spot.value = { placed.position.x, placed.position.y, placed.position.z };
	turn.value = { down.x, down.y, down.z, down.w };
	lens.height = what.size.y;
	lens.near = OVERSEEING_NEAR;
	lens.far = what.height;

	bool fine = world::cells_write ( copy, eye, copy.types.position, spot ) && world::cells_write ( copy, eye, copy.types.rotation, turn ) && world::cells_write ( copy, eye, copy.types.camera_3d, lens );

	fine = fine && play::play_picture ( play, width, height, pixels, why, nullptr, false, true );
	play::play_stop ( play );

	if ( !fine )
		return false;

	os::folder_ready ( stock::path_parent ( full ) );

	if ( play::picture_png ( pixels, width, height, whole ) && os::file_save ( full, whole ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool workshop::overseeing_draw ( action_context& at, const action_values& given, action_result& out ) {

	if ( playing_waits ( at, "overhead_draw", given, out ) )
		return true;

	const world::world& in = *at.doc->in;
	uint64_t wanted = actions_id ( given.get ( "id" ) );
	stock::list < uint64_t > ids;
	stock::writer files;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && in.types.overhead_3d >= 0 && world::world_has ( in, one, in.types.overhead_3d ) && journal_holds ( *at.doc, world::scene_of ( in, one ) ) && ( !wanted || world::scene_key ( in, one ) == wanted ) )
			ids.push ( world::scene_key ( in, one ) );

	}

	if ( ids.empty ( ) ) {

		out.message = stock::text ( "there is no overhead_3d to draw; overhead_make adds one" );

		return false;

	}

	for ( uint64_t id : ids ) {

		stock::text path;
		stock::text why;

		if ( !overseeing_shoot ( at, id, path, why ) ) {

			out.message = stock::writer ( ).letter ( '@' ).natural ( id ).add ( ": " ).add ( why ).take ( );

			return false;

		}

		files.add ( files.size ( ) > 0 ? "\n" : "" ).add ( path );

	}

	out.value = files.take ( );
	out.message = stock::writer ( ).add ( "drew " ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " picture" : " pictures" ).take ( );

	return true;

}