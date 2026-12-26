#include "workshop/charts/charts.h"
#include "graphics/baked/dotting/dotting.h"
#include "graphics/baked/keeping/keeping.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/charting/charting.h"
#include "play/drawing/drawing.h"
#include "play/staying/staying.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/echoing/echoing.h"
#include "workshop/exporting/exporting.h"
#include "workshop/journal/journal.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"

void workshop::charts_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "light_bake_create",
			.title = "Create baked light",
			.description = "Makes an entity named Baked light with a bake_3d, which says how finely the scene's light is baked and where it is kept. A scene needs one. Then mark what never moves and bake.",
			.menu = "Entity/Light/Baked light",
			.keywords = "bake lightmap light baked global bounce indirect static add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = charts_create
		},
		{
			.name = "light_bake_mark",
			.title = "Hold baked light",
			.description = "Gives each selected mesh, model and lamp a baked_3d. A mesh or model then holds baked light and throws it on others, and a lamp's own light and shadows are baked too. Use it on what never moves. It is one step.",
			.menu = "Entity/Light/Hold baked light",
			.keywords = "bake lightmap static mark baked light hold",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = charts_mark
		},
		{
			.name = "light_bake_grid",
			.title = "Create light grid",
			.description = "Makes an entity named Light grid with a light_grid_3d, a box of points at which the next bake keeps the light that comes from all sides. People, doors and other things that move through the box are then lit by it.",
			.menu = "Entity/Light/Light grid",
			.keywords = "bake light probes probe volume grid moving characters indirect bounce add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = charts_grid
		},
		{
			.name = "light_bake",
			.title = "Bake light",
			.description = "Works out the light that comes from the sky and from other things for everything that is still or has a baked_3d, and keeps it in the file of the scene's bake_3d. The sun's own light stays live, and so does that of each lamp without a baked_3d. It is one step.",
			.menu = "Entity/Light/Bake light",
			.keywords = "bake lightmap light global bounce indirect static",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = charts_bake
		},
		{
			.name = "light_bake_stop",
			.title = "Stop baking light",
			.description = "Stops the light being baked. The scene and its file stay as they were.",
			.menu = "Entity/Light/Stop baking light",
			.keywords = "bake lightmap light stop cancel",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = charts_stop
		}

	};

	actions_rows ( registry, rows );

}

world::entity workshop::charts_find ( const document& doc ) {

	const world::world& in = *doc.in;
	stock::list < world::entity > known;
	world::entity found;

	echoing_points ( in, doc.scene, in.types.bake_3d, known );

	for ( world::entity one : known )
		if ( !found.valid ( ) || world::scene_key ( in, one ) < world::scene_key ( in, found ) )
			found = one;

	return found;

}

bool workshop::charts_create ( action_context& at, const action_values&, action_result& out ) {

	if ( charts_find ( *at.doc ).valid ( ) ) {

		out.message = stock::text ( "the scene already has a bake_3d" );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );

	if ( !journal_set ( *at.doc, id, "name.value", "\"Baked light\"" ) || !journal_add ( *at.doc, id, "bake_3d" ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "made the scene's baked light; mark what never moves, then bake" );

	return true;

}

bool workshop::charts_mark ( action_context& at, const action_values&, action_result& out ) {

	const world::world& in = *at.doc->in;
	int32_t marked = 0;

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || world::world_has ( in, one, in.types.baked_3d ) || !charts_can_hold ( in, one ) )
			continue;

		if ( !journal_add ( *at.doc, id, "baked_3d" ) )
			return false;

		marked++;

	}

	if ( marked == 0 ) {

		out.message = stock::text ( "select meshes, models or lamps that do not hold baked light yet; the sun stays live" );

		return false;

	}

	out.message = stock::writer ( ).number ( marked ).add ( marked == 1 ? " thing holds" : " things hold" ).add ( " baked light once it is baked" ).take ( );

	return true;

}

bool workshop::charts_grid ( action_context& at, const action_values&, action_result& out ) {

	uint64_t id = journal_create ( *at.doc );

	if ( !journal_set ( *at.doc, id, "name.value", "\"Light grid\"" ) || !journal_set ( *at.doc, id, "position.value", "0 2 0" ) || !journal_add ( *at.doc, id, "light_grid_3d" ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "made a light grid; make it fit where things move, then bake" );

	return true;

}

void workshop::charts_grids ( world::world& in, uint32_t scene, stock::list < graphics::baked_grid >& out ) {

	stock::list < world::entity > known;

	echoing_points ( in, scene, in.types.light_grid_3d, known );

	for ( world::entity one : known ) {

		lathe::light_grid_3d grid;
		graphics::baked_grid made;
		world::placed_transform placed = play::drawing_place ( in, one );

		world::cells_read ( in, one, in.types.light_grid_3d, grid );
		made.place = placed.position;
		made.turned = placed.rotation;
		made.size = { stock::abs ( grid.size.x * placed.scale.x ), stock::abs ( grid.size.y * placed.scale.y ), stock::abs ( grid.size.z * placed.scale.z ) };

		if ( !( made.size.x > 0.0f && made.size.y > 0.0f && made.size.z > 0.0f ) || !world::world_shown ( in, one ) )
			continue;

		graphics::dotting_count ( made.size, grid.apart, made.count );

		int32_t at = out.count ( );

		out.push ( made );

		for ( ; at > 0 && out [ at - 1 ].size.x * out [ at - 1 ].size.y * out [ at - 1 ].size.z > made.size.x * made.size.y * made.size.z; at-- )
			out [ at ] = out [ at - 1 ];

		out [ at ] = made;

	}

}

bool workshop::charts_can_hold ( const world::world& in, world::entity one ) {

	lathe::light_3d light;

	if ( world::world_has ( in, one, in.types.mesh_3d ) || world::world_has ( in, one, in.types.model_3d ) )
		return true;

	return world::cells_read ( in, one, in.types.light_3d, light ) && ( light.kind == lathe::LIGHT_3D_POINT || light.kind == lathe::LIGHT_3D_SPOT || light.kind == lathe::LIGHT_3D_AREA );

}

bool workshop::charts_item ( world::world& in, world::entity one, const stock::vector3d& origin, graphics::mesh_item& out ) {

	if ( !world::world_has ( in, one, in.types.model_3d ) )
		return play::drawing_solid_read ( in, one, origin, LATHE_LAYERS_ALL, out );

	stock::list < graphics::mesh_item > found;

	play::drawing_file_read ( in, one, origin, LATHE_LAYERS_ALL, found );

	if ( found.count ( ) != 1 || found [ 0 ].animated || !found [ 0 ].pose.empty ( ) )
		return false;

	out = found [ 0 ];

	return true;

}

void workshop::charts_marked ( world::world& in, uint32_t scene, stock::list < world::entity >& out ) {

	stock::list < world::entity > resting;

	echoing_points ( in, scene, in.types.baked_3d, out );
	echoing_points ( in, scene, in.types.still, resting );

	for ( world::entity one : resting ) {

		play::staying_push push;
		graphics::mesh_item item;
		lathe::still still;

		world::cells_read ( in, one, in.types.still, still );

		if ( !still.light || world::world_has ( in, one, in.types.baked_3d ) || !( world::world_has ( in, one, in.types.mesh_3d ) || world::world_has ( in, one, in.types.model_3d ) ) )
			continue;

		if ( !play::staying_pushed ( in, one, push ) && charts_item ( in, one, play::drawing_place ( in, one ).position, item ) )
			out.push ( one );

	}

}

void workshop::charts_order ( world::world& in, const stock::list < world::entity >& marked, const lathe::bake_3d& bake, graphics::bake_order& out ) {

	stock::vector3d origin = play::drawing_place ( in, marked [ 0 ] ).position;
	play::drawing_eye eye;

	play::drawing_find_eye ( in, eye );
	play::drawing_light ( in, origin, eye.photo, out.light );
	out.fine = stock::clamp ( bake.texels, 0.25f, 128.0f );
	out.samples = static_cast < int32_t > ( stock::clamp ( static_cast < double > ( bake.samples ), 1.0, 16384.0 ) );
	out.bounces = static_cast < int32_t > ( stock::clamp ( static_cast < double > ( bake.bounces ), 1.0, 32.0 ) );
	out.most = static_cast < int32_t > ( stock::clamp ( static_cast < double > ( bake.widest ), 64.0, static_cast < double > ( KEEPING_WIDEST ) ) );
	out.pages = static_cast < int32_t > ( stock::clamp ( static_cast < double > ( bake.pages ), 1.0, static_cast < double > ( BAKING_PAGES_MOST ) ) );

	for ( world::entity one : marked ) {

		graphics::bake_source source;
		lathe::baked_3d held;

		if ( !charts_item ( in, one, origin, source.item ) )
			continue;

		world::cells_read ( in, one, in.types.baked_3d, held );
		source.finer = stock::clamp ( held.finer, 0.0625f, 16.0f );
		source.key = play::charting_key ( in, one, source.item );
		out.sources.push ( stock::move ( source ) );

	}

}

stock::text workshop::charts_file ( const stock::text& root, const document& doc ) {

	stock::text name = stock::path_stem ( stock::path_normalize ( doc.name ) );

	if ( name.empty ( ) )
		name = stock::text ( "scene" );

	return exporting_free ( root, stock::path_join ( CHARTS_FOLDER, stock::writer ( ).add ( name ).add ( KEEPING_ENDING ).take ( ) ), stock::text ( &KEEPING_ENDING [ 1 ] ) );

}

int32_t workshop::charts_slot ( world::world& in, world::entity one, const stock::vector3d& origin, const graphics::mesh_light& light, const graphics::baked_light& made ) {

	graphics::mesh_item item;
	uint64_t key = charts_item ( in, one, origin, item ) ? play::charting_key ( in, one, item ) : 0;

	for ( int32_t i = 0; key && i < made.items.count ( ); i++ )
		if ( made.items [ i ].key == key )
			return i;

	for ( const graphics::mesh_lamp& lamp : light.lamps )
		for ( int32_t i = 0; lamp.baked && lamp.key == world::scene_key ( in, one ) && i < made.lamps.count ( ); i++ )
			if ( made.lamps [ i ] == lamp.baked )
				return i;

	return -1;

}

int32_t workshop::charts_slots ( document& doc, const stock::list < world::entity >& marked, const graphics::baked_light& made ) {

	world::world& in = *doc.in;
	stock::vector3d origin = play::drawing_place ( in, marked [ 0 ] ).position;
	graphics::mesh_light light;
	int32_t held = 0;

	play::drawing_light ( in, origin, lathe::photo_3d ( ), light );

	for ( world::entity one : marked ) {

		lathe::baked_3d now;
		int32_t slot = charts_slot ( in, one, origin, light, made );

		held += slot >= 0 ? 1 : 0;
		world::cells_read ( in, one, in.types.baked_3d, now );

		if ( !world::world_has ( in, one, in.types.baked_3d ) && ( slot < 0 || !journal_add ( doc, world::scene_key ( in, one ), "baked_3d" ) ) )
			continue;

		if ( now.slot == slot )
			continue;

		stock::text before = journal_capture ( in, one, in.types.baked_3d );

		now.slot = slot;
		stock::bytes_copy ( world::world_write ( in, one, in.types.baked_3d ), &now, sizeof ( now ) );
		journal_record ( doc, world::scene_key ( in, one ), in.types.baked_3d, before, "Bake light" );

	}

	return held;

}

bool workshop::charts_bake ( action_context& at, const action_values&, action_result& out ) {

	world::world& in = *at.doc->in;
	world::entity kept = charts_find ( *at.doc );
	stock::list < world::entity > marked;
	charts_run own;
	charts_run& run = at.charts ? *at.charts : own;
	lathe::bake_3d bake;

	if ( run.job.busy ) {

		out.message = stock::text ( "light is being baked already; light_bake_stop stops it" );

		return false;

	}

	if ( !kept.valid ( ) ) {

		out.message = stock::text ( "there is no bake_3d in the scene; Entity, Light, Baked light makes one" );

		return false;

	}

	charts_marked ( in, at.doc->scene, marked );

	if ( marked.empty ( ) ) {

		out.message = stock::text ( "nothing holds baked light; select what never moves and use Entity, Still or moving" );

		return false;

	}

	world::cells_read ( in, kept, in.types.bake_3d, bake );

	if ( !charts_file_fine ( stock::text ( world::cells_text ( in, bake.file ) ) ) ) {

		out.message = stock::text ( "the file of bake_3d must be inside the game's folder and end in " KEEPING_ENDING );

		return false;

	}

	graphics::working_clear ( run.job );
	charts_order ( in, marked, bake, run.job.order );
	charts_grids ( in, at.doc->scene, run.job.order.grids );
	run.job.order.root = browsing_root ( *at.game );
	run.scene = at.doc->scene;
	run.name = at.doc->name;
	graphics::working_begin ( run.job );

	if ( at.charts ) {

		out.message = charts_progress ( run );

		return true;

	}

	while ( !graphics::working_take ( run.job ) )
		run.job.worker.join ( );

	return charts_keep ( *at.doc, run, out );

}

bool workshop::charts_stop ( action_context& at, const action_values&, action_result& out ) {

	bool busy = at.charts && at.charts->job.busy;

	if ( busy )
		at.charts->job.order.stopping.store ( 1 );

	out.message = stock::text ( busy ? "stopping the bake" : "no light is being baked" );

	return true;

}

bool workshop::charts_file_fine ( const stock::text& file ) {

	if ( file.empty ( ) )
		return true;

	stock::text plain = stock::path_normalize ( file );

	return file.ends ( KEEPING_ENDING ) && !stock::path_is_absolute ( file ) && file.find ( ":" ) < 0 && !plain.starts ( ".." );

}

stock::text workshop::charts_progress ( const charts_run& run ) {

	return stock::writer ( ).add ( "Baking light, " ).number ( graphics::working_percent ( run.job ) ).add ( " %" ).take ( );

}

bool workshop::charts_keep ( document& doc, charts_run& run, action_result& out ) {

	world::world& in = *doc.in;
	const graphics::baked_light& made = run.job.made;
	stock::list < world::entity > marked;
	stock::list < uint8_t > bytes;
	lathe::bake_3d bake;

	if ( !run.job.fine ) {

		out.message = stock::writer ( ).add ( "No light was baked: " ).add ( run.job.why ).take ( );

		return false;

	}

	world::entity kept = charts_find ( doc );

	charts_marked ( in, doc.scene, marked );

	if ( doc.scene != run.scene || !( doc.name == run.name ) || !kept.valid ( ) || marked.empty ( ) ) {

		out.message = stock::text ( "The baked light was dropped, as its scene is no longer open" );

		return false;

	}

	world::cells_read ( in, kept, in.types.bake_3d, bake );

	stock::text file ( world::cells_text ( in, bake.file ) );
	bool named = !file.empty ( );

	if ( !named )
		file = charts_file ( run.job.order.root, doc );

	stock::text whole = stock::path_join ( run.job.order.root, file );

	if ( file.empty ( ) || !charts_file_fine ( file ) || !os::folder_ready ( stock::path_parent ( whole ) ) || !graphics::keeping_write ( made, bytes ) || os::file_replace ( whole, bytes ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( file ).add ( " could not be written" ).take ( );

		return false;

	}

	if ( !named && !journal_set ( doc, world::scene_key ( in, kept ), "bake_3d.file", stock::writer ( ).letter ( '"' ).add ( file ).letter ( '"' ).get ( ) ) )
		return false;

	int32_t held = charts_slots ( doc, marked, made );
	stock::writer said;

	said.add ( "baked light for " ).number ( held ).add ( held == 1 ? " thing" : " things" ).add ( ", " );

	if ( made.pages > 1 )
		said.number ( made.pages ).add ( " pictures of " );

	said.number ( made.width ).add ( " by " ).number ( made.height / made.pages ).add ( " texels, " ).fixed ( static_cast < double > ( made.fine ), 1 ).add ( " a meter" );

	if ( !made.grids.empty ( ) )
		said.add ( "; " ).number ( made.dots.count ( ) / DOTTING_WORDS ).add ( " points for what moves" );

	if ( held < marked.count ( ) )
		said.add ( "; " ).number ( marked.count ( ) - held ).add ( " could not hold any" );

	out.value = file;
	out.message = said.take ( );

	return true;

}