#include "workshop/regioning/regioning.h"
#include "workshop/bodies/bodies.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/naming/naming.h"
#include "workshop/patterning/patterning.h"
#include "workshop/playing/playing.h"
#include "workshop/scening/scening.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/bodies/bodies.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "world/scenes/scenes.h"

void workshop::regioning_register ( action_registry& registry ) {

	const argument_row one = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selected ones when left out" };
	const action_row rows [ ] = {
		{
			.name = "region_make",
			.title = "Move into a region",
			.shape = gui::glyph::BRING,
			.description = "Moves the selected entities and what is under them into a scene file of their own and leaves a scene region in their place. While the game plays, that scene opens when a visitor or a camera comes near and closes when all have left.",
			.menu = "Entity/World/Move into a region",
			.keywords = "stream streaming level world partition sublevel load unload near distance open large split",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = regioning_make,
			.arguments = {
				one,
				{ .name = "path", .tip = "The .scene file to make in the game's folder; none names it after the first entity, in regions" }
			}
		},
		{
			.name = "region_cut",
			.title = "Cut into regions",
			.shape = gui::glyph::BRING,
			.description = "Cuts a large scene into scene regions on a square grid: the selected entities, or everything still when nothing is selected, move into one scene file for each cell of the grid. Entities that point at one in another cell stay where they are.",
			.menu = "Entity/World/Cut into regions",
			.keywords = "stream streaming level world partition grid cells split large load unload",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = regioning_cut,
			.arguments = { { .name = "cell", .kind = argument_kind::NUMBER, .tip = "How wide each cell of the grid is, in units", .fallback = "100", .least = REGIONING_LEAST } }
		},
		{
			.name = "region_edit",
			.title = "Edit region's scene",
			.shape = gui::glyph::SCENE,
			.description = "Opens the scene of a region beside the open one, to see and edit both at once; without an entity, the scenes of all regions.",
			.menu = "Entity/World/Edit region's scene",
			.keywords = "stream streaming open beside load sublevel",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = regioning_edit,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The region, as @id; all of them when left out" } }
		},
		{
			.name = "region_list",
			.title = "List scene regions",
			.shape = gui::glyph::LIST,
			.description = "Lists the scene regions, one a line as the region's id, its scene, its size and whether the file is there, split by tabs.",
			.keywords = "stream streaming level world partition",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = regioning_list
		}
	};

	actions_rows ( registry, rows );

}

world::entity workshop::regioning_root ( const world::world& in, world::entity one ) {

	world::entity at = one;

	for ( world::entity parent = world::hierarchy_parent ( in, at ); parent.valid ( ); parent = world::hierarchy_parent ( in, at ) )
		at = parent;

	return at;

}

void workshop::regioning_links ( const document& doc, const stock::table < uint64_t, int32_t >& owners, stock::list < region_link >& out ) {

	const world::world& in = *doc.in;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		stock::lines_document read;

		if ( !journal_shows ( doc, one ) )
			continue;

		stock::text lines = journal_capture ( in, one, TYPES_NONE );

		if ( !stock::lines_read ( lines.get ( ), lines.size ( ), read ) )
			continue;

		const int32_t* own = owners.find ( world::scene_key ( in, one ) );

		for ( const stock::lines_token& token : read.tokens ) {

			if ( token.kind != stock::lines_kind::REFERENCE )
				continue;

			const int32_t* other = owners.find ( token.reference );

			if ( ( own ? *own : -1 ) != ( other ? *other : -1 ) && ( other || journal_entity ( doc, token.reference ).valid ( ) ) )
				out.push ( { one, journal_entity ( doc, token.reference ) } );

		}

	}

}

bool workshop::regioning_path ( action_context& at, const stock::text& wanted, stock::text& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	if ( !wanted.ends ( ".scene" ) || !making_relative ( root, wanted, out ) ) {

		why = stock::writer ( ).add ( "a region is a .scene file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( os::file_exists ( stock::path_join ( root, out ) ) ) {

		why = stock::writer ( ).add ( out ).add ( " is already there; give another name" ).take ( );

		return false;

	}

	return true;

}

bool workshop::regioning_box ( const world::world& in, const stock::list < world::entity >& roots, stock::vector3d& middle, stock::vector3& size ) {

	stock::list < world::entity > members;
	stock::vector3d least;
	stock::vector3d most;
	bool any = false;

	for ( world::entity root : roots )
		patterning_tree ( in, root, members );

	for ( world::entity one : members ) {

		if ( !world::transforms_placed ( in, one ) )
			continue;

		world::placed_transform placed = world::transforms_world ( in, one );
		physics::bounds box;
		bool flat = world::world_has ( in, one, in.types.position_2d );
		double reach = 0.5 * stock::max ( stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) ), stock::abs ( placed.scale.z ) );

		if ( world::world_has ( in, one, flat ? in.types.collider_2d : in.types.collider_3d ) && play::bodies_extent ( in, one, placed.scale, flat, box ) )
			reach = stock::max ( reach, static_cast < double > ( stock::max ( stock::length ( box.least ), stock::length ( box.most ) ) ) );

		stock::vector3d low = { placed.position.x - reach, placed.position.y - reach, placed.position.z - reach };
		stock::vector3d high = { placed.position.x + reach, placed.position.y + reach, placed.position.z + reach };

		least = any ? stock::vector3d { stock::min ( least.x, low.x ), stock::min ( least.y, low.y ), stock::min ( least.z, low.z ) } : low;
		most = any ? stock::vector3d { stock::max ( most.x, high.x ), stock::max ( most.y, high.y ), stock::max ( most.z, high.z ) } : high;
		any = true;

	}

	middle = { ( least.x + most.x ) * 0.5, ( least.y + most.y ) * 0.5, ( least.z + most.z ) * 0.5 };
	size = { static_cast < float > ( most.x - least.x ), static_cast < float > ( most.y - least.y ), static_cast < float > ( most.z - least.z ) };

	return any;

}

bool workshop::regioning_pack ( action_context& at, region_part& part, stock::text& why ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	stock::list < world::entity > members;
	stock::list < world::own_scene_entry > entries;
	stock::lines_writer lines;
	stock::text full = stock::path_join ( browsing_root ( *at.game ), part.path );

	part.flat = world::world_has ( in, part.roots [ 0 ], in.types.position_2d );

	if ( !regioning_box ( in, part.roots, part.middle, part.size ) ) {

		why = stock::text ( "nothing in it has a place" );

		return false;

	}

	for ( world::entity root : part.roots )
		patterning_tree ( in, root, members );

	uint32_t scene = world::scenes_open ( *doc.set, full.get ( ) );

	for ( world::entity one : members ) {

		world::own_scene_entry entry;

		world::cells_read ( in, one, in.types.scene_entry, entry );
		entries.push ( entry );
		entry.scene = scene;
		world::cells_write ( in, one, in.types.scene_entry, entry );

	}

	world::scenes_save ( in, scene, lines );

	for ( int32_t i = 0; i < members.count ( ); i++ )
		world::cells_write ( in, members [ i ], in.types.scene_entry, entries [ i ] );

	for ( world::entity root : part.roots )
		world::hierarchy_destroy_tree ( in, root );

	part.letters = stock::text ( lines.out.get ( ), lines.out.size ( ) );

	return true;

}

bool workshop::regioning_leave ( action_context& at, const region_part& part, stock::text& why ) {

	document& doc = *at.doc;
	stock::text full = stock::path_join ( browsing_root ( *at.game ), part.path );
	uint32_t active = doc.active;

	doc.active = doc.scene;

	uint64_t id = journal_create ( doc );

	doc.active = active;

	stock::writer place;
	stock::writer wide;
	stock::lines_writer name;

	place.real ( part.middle.x ).letter ( ' ' ).real ( part.middle.y );
	wide.real ( part.size.x ).letter ( ' ' ).real ( part.size.y ).letter ( ' ' ).real ( part.flat ? 0.0f : part.size.z );

	if ( !part.flat )
		place.letter ( ' ' ).real ( part.middle.z );

	stock::lines_text ( name, stock::path_stem ( part.path ).get ( ) );

	bool fine = journal_set ( doc, id, "name.value", name.out.get ( ) ) && journal_set ( doc, id, part.flat ? "position_2d.value" : "position.value", place.get ( ) ) && journal_set ( doc, id, "scene_region.scene", actions_quoted ( part.path ).get ( ) ) && journal_set ( doc, id, "scene_region.size", wide.get ( ) );

	os::folder_ready ( stock::path_parent ( full ) );
	fine = fine && journal_file ( doc, full.get ( ), stock::text ( ), part.letters, bodies_write, "Make scene region" );

	if ( !fine )
		why = doc.problem;

	return fine;

}

bool workshop::regioning_store ( action_context& at, stock::list < region_part >& parts, stock::text& why ) {

	pattern_snapshot before;
	bool fine = true;

	patterning_look ( *at.doc, before );

	for ( int32_t i = 0; fine && i < parts.count ( ); i++ )
		fine = regioning_pack ( at, parts [ i ], why );

	patterning_record ( *at.doc, before );
	at.doc->follows = false;

	for ( int32_t i = 0; fine && i < parts.count ( ); i++ )
		fine = regioning_leave ( at, parts [ i ], why );

	return fine;

}

bool workshop::regioning_ready ( const action_context& at, stock::text& why ) {

	if ( !at.doc->shared )
		return true;

	why = stock::text ( "a shared scene is not split; do it before sharing" );

	return false;

}

bool workshop::regioning_roots ( action_context& at, const action_values& given, stock::list < world::entity >& out, stock::text& why ) {

	const world::world& in = *at.doc->in;
	uint64_t only = actions_id ( given.get ( "id" ) );
	stock::list < uint64_t > asked = at.selection;

	if ( only ) {

		asked.clear ( );
		asked.push ( only );

	}

	for ( uint64_t id : asked ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || out.find ( one ) >= 0 )
			continue;

		if ( world::hierarchy_parent ( in, one ).valid ( ) ) {

			world::entity root = regioning_root ( in, one );

			if ( asked.find ( world::scene_key ( in, root ) ) >= 0 )
				continue;

			why = stock::writer ( ).add ( naming_title ( in, one ) ).add ( " is under " ).add ( naming_title ( in, root ) ).add ( "; move that one, or take this out from under it first" ).take ( );

			return false;

		}

		if ( world::scene_of ( in, one ) != at.doc->scene ) {

			why = stock::writer ( ).add ( naming_title ( in, one ) ).add ( " is in a scene of its own already" ).take ( );

			return false;

		}

		out.push ( one );

	}

	return true;

}

bool workshop::regioning_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	const char* wanted = given.get ( "path" );
	stock::table < uint64_t, int32_t > owners;
	stock::list < region_link > links;
	stock::list < world::entity > members;
	stock::list < region_part > parts;
	region_part made;

	if ( !regioning_ready ( at, out.message ) || !regioning_roots ( at, given, made.roots, out.message ) )
		return false;

	if ( made.roots.empty ( ) ) {

		out.message = stock::text ( "select what goes into the region" );

		return false;

	}

	stock::text title = naming_title ( in, made.roots [ 0 ] );
	stock::text path = wanted && wanted [ 0 ] ? stock::text ( wanted ) : stock::writer ( ).add ( "regions/" ).add ( title.empty ( ) ? stock::text ( "region" ) : title ).add ( ".scene" ).take ( );

	if ( !regioning_path ( at, path, made.path, out.message ) )
		return false;

	for ( world::entity root : made.roots )
		patterning_tree ( in, root, members );

	for ( world::entity one : members )
		owners.set ( world::scene_key ( in, one ), 0 );

	regioning_links ( doc, owners, links );

	if ( !links.empty ( ) ) {

		out.message = stock::writer ( ).add ( naming_title ( in, links [ 0 ].from ) ).add ( " points at " ).add ( naming_title ( in, links [ 0 ].to ) ).add ( ", and a scene cannot point into another. Move both, or clear that field first" ).take ( );

		return false;

	}

	int32_t count = members.count ( );

	out.value = made.path;
	parts.push ( stock::move ( made ) );

	if ( !regioning_store ( at, parts, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "moved " ).number ( count ).add ( count == 1 ? " entity into " : " entities into " ).add ( out.value ).take ( );

	return true;

}

bool workshop::regioning_cut ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	double cell = stock::max ( REGIONING_LEAST, static_cast < double > ( playing_real ( given.get ( "cell" ) ) ) );
	stock::text stem = stock::path_stem ( doc.name );
	stock::list < world::entity > roots;
	stock::table < uint64_t, int32_t > owners;
	stock::table < uint64_t, int32_t > staying;
	stock::list < region_link > links;
	stock::list < region_part > parts;
	int32_t moved = 0;
	int32_t left = 0;

	if ( !regioning_ready ( at, out.message ) || !regioning_roots ( at, given, roots, out.message ) )
		return false;

	if ( at.selection.empty ( ) ) {

		world::query_walk walk;
		world::query_chunk chunk;

		while ( in.types.still >= 0 && world::query_each ( in, in.types.still, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				if ( !world::hierarchy_parent ( in, chunk.ids [ r ] ).valid ( ) && world::scene_of ( in, chunk.ids [ r ] ) == doc.scene )
					roots.push ( chunk.ids [ r ] );

		stock::sort_stable ( roots, [ & ] ( world::entity a, world::entity b ) { return world::scene_before ( in, a, b ); } );

	}

	if ( roots.empty ( ) ) {

		out.message = stock::text ( "select what to cut, or mark what never moves as still first" );

		return false;

	}

	for ( int32_t i = 0; i < roots.count ( ); i++ ) {

		stock::list < world::entity > members;

		patterning_tree ( in, roots [ i ], members );

		for ( world::entity one : members )
			owners.set ( world::scene_key ( in, one ), i );

	}

	regioning_links ( doc, owners, links );

	for ( const region_link& link : links ) {

		staying.set ( world::scene_key ( in, regioning_root ( in, link.from ) ), 0 );
		staying.set ( world::scene_key ( in, regioning_root ( in, link.to ) ), 0 );

	}

	for ( world::entity root : roots ) {

		if ( staying.find ( world::scene_key ( in, root ) ) || !world::transforms_placed ( in, root ) ) {

			left++;

			continue;

		}

		stock::vector3d place = world::transforms_world ( in, root ).position;
		bool flat = world::world_has ( in, root, in.types.position_2d );
		int64_t across = static_cast < int64_t > ( stock::floor ( place.x / cell ) );
		int64_t along = static_cast < int64_t > ( stock::floor ( ( flat ? place.y : place.z ) / cell ) );
		region_part* into = nullptr;

		for ( region_part& one : parts )
			if ( one.across == across && one.along == along && world::world_has ( in, one.roots [ 0 ], in.types.position_2d ) == flat )
				into = &one;

		if ( !into ) {

			region_part made;

			made.across = across;
			made.along = along;
			parts.push ( stock::move ( made ) );
			into = &parts.back ( );

			stock::text path = stock::writer ( ).add ( "regions/" ).add ( stem ).letter ( '_' ).number ( across ).letter ( '_' ).number ( along ).add ( flat ? "_flat.scene" : ".scene" ).take ( );

			if ( !regioning_path ( at, path, into->path, out.message ) )
				return false;

		}

		into->roots.push ( root );
		moved++;

		if ( parts.count ( ) > REGIONING_MOST ) {

			out.message = stock::writer ( ).add ( "that makes more than " ).number ( REGIONING_MOST ).add ( " regions; use a larger cell" ).take ( );

			return false;

		}

	}

	if ( parts.empty ( ) ) {

		out.message = stock::text ( "everything points at something outside its cell, so nothing was moved" );

		return false;

	}

	if ( !regioning_store ( at, parts, out.message ) )
		return false;

	stock::writer said;

	said.add ( "moved " ).number ( moved ).add ( moved == 1 ? " entity into " : " entities into " ).number ( parts.count ( ) ).add ( parts.count ( ) == 1 ? " region" : " regions" );

	if ( left > 0 )
		said.add ( "; " ).number ( left ).add ( left == 1 ? " stayed, as it is linked with one outside its own tree or has no place" : " stayed, as they are linked with one outside their own tree or have no place" );

	out.message = said.take ( );

	return true;

}

bool workshop::regioning_edit ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t only = actions_id ( given.get ( "id" ) );
	stock::list < stock::text > paths;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t opened = 0;
	int32_t found = 0;

	if ( !scening_ready ( *at.doc, out.message ) )
		return false;

	while ( in.types.scene_region >= 0 && world::query_each ( in, in.types.scene_region, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::scene_region what;

			if ( ( only && world::scene_key ( in, chunk.ids [ r ] ) != only ) || !world::cells_read ( in, chunk.ids [ r ], in.types.scene_region, what ) )
				continue;

			found++;
			paths.push ( scening_path ( at, world::cells_text ( in, what.scene ) ) );

		}

	}

	for ( const stock::text& path : paths ) {

		if ( scening_find ( *at.doc, path ) != SCENE_NONE )
			continue;

		if ( !scening_open ( *at.doc, path, out.message ) )
			return false;

		opened++;

	}

	if ( found == 0 ) {

		out.message = stock::text ( only ? "that entity is not a scene region" : "the scene has no regions" );

		return false;

	}

	out.message = opened == 0 ? stock::text ( "open already" ) : stock::writer ( ).add ( "opened " ).number ( opened ).add ( opened == 1 ? " scene beside this one" : " scenes beside this one" ).take ( );

	return true;

}

bool workshop::regioning_list ( action_context& at, const action_values&, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::list < world::entity > found;
	stock::writer lines;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t missing = 0;

	while ( in.types.scene_region >= 0 && world::query_each ( in, in.types.scene_region, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			found.push ( chunk.ids [ r ] );

	stock::sort_stable ( found, [ & ] ( world::entity a, world::entity b ) { return world::scene_before ( in, a, b ); } );

	for ( world::entity one : found ) {

		lathe::scene_region what;

		world::cells_read ( in, one, in.types.scene_region, what );

		const char* name = world::cells_text ( in, what.scene );
		bool there = name [ 0 ] && os::file_exists ( scening_path ( at, name ) );

		missing += there ? 0 : 1;
		lines.letter ( '@' ).natural ( world::scene_key ( in, one ) ).letter ( '\t' ).add ( name ).letter ( '\t' );
		lines.real ( what.size.x ).letter ( ' ' ).real ( what.size.y ).letter ( ' ' ).real ( what.size.z ).letter ( '\t' ).add ( there ? "there" : "missing" ).letter ( '\n' );

	}

	stock::writer said;

	said.number ( found.count ( ) ).add ( found.count ( ) == 1 ? " region" : " regions" );

	if ( missing > 0 )
		said.add ( ", " ).number ( missing ).add ( missing == 1 ? " with a missing scene" : " with missing scenes" );

	out.message = said.take ( );
	out.value = lines.take ( );

	return true;

}