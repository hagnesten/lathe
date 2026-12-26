#include "workshop/patterning/patterning.h"
#include "workshop/bodies/bodies.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/naming/naming.h"
#include "workshop/placing/placing.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/nesting/nesting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::patterning_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "pattern_make",
			.title = "Make pattern",
			.shape = gui::glyph::SCENE,
			.description = "Saves an entity and everything under it as a pattern file. The entity becomes the pattern's first copy.",
			.menu = "Entity/Pattern/Make pattern",
			.keywords = "prefab reusable template save tree instance",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_make,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity at the top of the tree, as @id", .required = true },
				{ .name = "path", .tip = "The .pattern file to make in the game's folder; none names it after the entity, in patterns" }
			}
		},
		{
			.name = "pattern_place",
			.title = "Place pattern",
			.description = "Places a copy of a pattern in the scene. The copy follows the pattern's changes and keeps what is changed on it.",
			.keywords = "prefab instantiate instance add spawn",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_place,
			.arguments = {
				{ .name = "path", .tip = "A .pattern or .scene file in the game's folder", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" },
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to place it under, as @id; none for the top", .fallback = "none" }
			}
		},
		{
			.name = "pattern_apply",
			.title = "Apply to pattern",
			.description = "Writes the changes made on a copy to its pattern, and on to every other copy that did not change the same field.",
			.menu = "Entity/Pattern/Apply to pattern",
			.keywords = "prefab overrides save push",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_apply,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "Any entity of the copy, as @id", .required = true } }
		},
		{
			.name = "pattern_revert",
			.title = "Revert to pattern",
			.description = "Gives an entity of a copy its pattern's values back: one component or field, or all of them. Where the copy stands is kept.",
			.menu = "Entity/Pattern/Revert to pattern",
			.keywords = "prefab overrides reset undo",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_revert,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "An entity of the copy, as @id", .required = true },
				{ .name = "path", .tip = "A component or component.field, such as health.amount; none for everything" }
			}
		},
		{
			.name = "pattern_overrides",
			.title = "Pattern changes",
			.description = "Lists what an entity of a copy changed from its pattern, one component or component.field per line.",
			.keywords = "prefab overrides differences modified",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = patterning_overrides,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "An entity of the copy, as @id", .required = true } }
		},
		{
			.name = "pattern_variant",
			.title = "Make variant",
			.description = "Makes a pattern from another. It follows the other's changes and keeps its own values.",
			.keywords = "prefab inherit derive base",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_variant,
			.arguments = {
				{ .name = "base", .tip = "The .pattern file to start from", .required = true },
				{ .name = "path", .tip = "The .pattern file to make", .required = true }
			}
		},
		{
			.name = "pattern_unpack",
			.title = "Unpack pattern",
			.description = "Turns a copy into ordinary entities that no longer follow the pattern.",
			.menu = "Entity/Pattern/Unpack pattern",
			.keywords = "prefab detach break disconnect",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = patterning_unpack,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "Any entity of the copy, as @id", .required = true } }
		},
		{
			.name = "pattern_refresh",
			.title = "Update pattern copies",
			.description = "Brings every copy in the scene up to its pattern's file, keeping what was changed on the copy. Opening a scene does this by itself.",
			.menu = "Entity/Pattern/Update pattern copies",
			.keywords = "prefab sync reload refresh",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = patterning_refresh
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::patterning_show ( action_context& at, uint64_t id, pattern_shown& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	world::pattern_tag tag;
	stock::list < world::entity > members;
	bool fresh = out.entity != id || out.path.empty ( );

	if ( !one.valid ( ) || !world::patterns_tag ( in, one, tag ) ) {

		out.entity = 0;

		return false;

	}

	if ( out.entity == id && out.steps == at.doc->at )
		return true;

	fresh = fresh || out.key != tag.pattern;
	out.entity = id;
	out.key = tag.pattern;
	out.steps = at.doc->at;
	out.changed.clear ( );
	out.copy_changed = false;
	world::patterns_members ( in, tag.pattern, tag.instance, members );

	world::entity top = world::scenes_find ( in, tag.instance );
	stock::text nested = world::nesting_file ( in, top );

	out.scene = !nested.empty ( ) && world::nesting_key ( nested ) == tag.pattern;

	for ( world::entity member : members ) {

		stock::list < stock::text > changed;
		uint64_t key = world::scene_key ( in, member );

		world::patterns_tag ( in, member, tag );
		patterning_split ( tag.overrides, changed );

		for ( const stock::text& each : changed ) {

			if ( patterning_held ( in, tag, key, each ) )
				continue;

			out.copy_changed = out.copy_changed || !out.scene || key != tag.instance || each.starts ( PATTERNS_GONE );

			if ( key == id )
				out.changed.push ( each );

		}

	}

	if ( at.game && fresh && out.scene )
		out.path = os::file_exists ( stock::path_join ( browsing_root ( *at.game ), nested ) ) ? nested : stock::text ( );
	else if ( at.game && fresh ) {

		pattern_shelf shelf;
		stock::text why;

		patterning_open ( at, shelf, why );

		const world::pattern_entry* entry = world::patterns_entry_key ( shelf.library, out.key );

		out.path = entry ? entry->name : stock::text ( );

	}

	return true;

}

bool workshop::patterning_changed ( const pattern_shown& shown, const char* path ) {

	for ( const stock::text& each : shown.changed )
		if ( each == path )
			return true;

	return false;

}

bool workshop::patterning_open ( action_context& at, pattern_shelf& out, stock::text& why, const stock::text& scene ) {

	stock::text root = browsing_root ( *at.game );
	stock::list < os::folder_entry > entries;

	world::patterns_start ( out.library, *at.doc->in, world::scenes_new_id ( *at.doc->in, *at.doc->set ) );
	os::folder_walk ( root, entries );

	for ( const os::folder_entry& entry : entries ) {

		stock::text path;

		if ( entry.folder || !entry.name.ends ( PATTERNS_EXTENSION ) || !making_relative ( root, entry.name, path ) || !os::file_exists ( stock::path_join ( root, path ) ) )
			continue;

		if ( !patterning_take ( root, out, path, why ) )
			return false;

	}

	if ( !patterning_scenes ( at, out, scene, why ) )
		return false;

	world::nesting_follow ( *out.library.store );
	patterning_settle ( out );

	return true;

}

bool workshop::patterning_take ( const stock::text& root, pattern_shelf& out, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( root, path ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( path ).add ( " could not be read" ).take ( );

		return false;

	}

	return patterning_read ( out, path, stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ), why );

}

bool workshop::patterning_read ( pattern_shelf& out, const stock::text& path, const stock::text& letters, stock::text& why ) {

	pattern_source source;

	source.path = path;
	source.file = letters;

	if ( !world::patterns_add ( out.library, path.get ( ), source.file.get ( ), source.file.size ( ), why ) ) {

		why = stock::writer ( ).add ( path ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	if ( path.ends ( NESTING_EXTENSION ) )
		world::nesting_crown ( *out.library.store, out.library.entries.back ( ).scene, path );

	uint64_t key = world::scene_key ( *out.library.store, world::patterns_root ( out.library, out.library.entries.back ( ) ) );
	const world::pattern_entry* twin = world::patterns_entry_key ( out.library, key );

	if ( twin ) {

		why = stock::writer ( ).add ( path ).add ( " is a plain copy of " ).add ( twin->name ).add ( "; make it a variant instead" ).take ( );

		return false;

	}

	out.library.entries.back ( ).key = key;
	source.loaded = patterning_text ( out, path.get ( ) );
	out.sources.push ( stock::move ( source ) );

	return true;

}

uint32_t workshop::patterning_opened ( action_context& at, const stock::text& path ) {

	if ( path.empty ( ) )
		return SCENE_NONE;

	if ( patterning_home ( at, at.doc->scene ) == path )
		return at.doc->scene;

	for ( const scene_beside& one : at.doc->beside )
		if ( patterning_home ( at, one.scene ) == path )
			return one.scene;

	return SCENE_NONE;

}

stock::text workshop::patterning_live ( action_context& at, uint32_t scene ) {

	stock::lines_writer now;

	world::scenes_save ( *at.doc->in, scene, now );

	return stock::text ( now.out.get ( ), now.out.size ( ) );

}

bool workshop::patterning_scenes ( action_context& at, pattern_shelf& out, const stock::text& scene, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::list < stock::text > wanted;

	if ( !scene.empty ( ) )
		wanted.push ( scene );

	world::nesting_files ( *at.doc->in, SCENE_EVERY, wanted );
	world::nesting_files ( *out.library.store, SCENE_EVERY, wanted );

	for ( int32_t i = 0; i < wanted.count ( ); i++ ) {

		stock::text path = wanted [ i ];
		stock::text problem;

		if ( world::patterns_entry_key ( out.library, world::nesting_key ( path ) ) )
			continue;

		uint32_t open = patterning_opened ( at, path );

		if ( open != SCENE_NONE ? patterning_read ( out, path, patterning_live ( at, open ), problem ) : patterning_take ( root, out, path, problem ) ) {

			world::nesting_files ( *out.library.store, out.library.entries.back ( ).scene, wanted );

			continue;

		}

		if ( path == scene ) {

			why = problem;

			return false;

		}

		out.missing.push ( problem );

	}

	return true;

}

void workshop::patterning_settle ( pattern_shelf& shelf ) {

	world::pattern_library& library = shelf.library;
	stock::list < stock::list < int32_t > > uses;

	shelf.order.clear ( );
	shelf.looped.clear ( );
	world::patterns_uses ( library, uses );
	world::patterns_order ( uses, shelf.order );

	for ( int32_t at : shelf.order ) {

		if ( world::patterns_looped ( uses, at ) )
			shelf.looped.push ( library.entries [ at ].key );
		else
			world::patterns_sync ( *library.store, library.set, library, library.entries [ at ].key );

	}

}

stock::text workshop::patterning_text ( const pattern_shelf& shelf, const char* name ) {

	stock::lines_writer out;

	world::patterns_save ( shelf.library, name, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool workshop::patterning_store ( action_context& at, pattern_shelf& shelf, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	for ( const world::pattern_entry& entry : shelf.library.entries ) {

		const pattern_source* known = nullptr;
		stock::text now = patterning_text ( shelf, entry.name.get ( ) );
		stock::text full = stock::path_join ( root, entry.name );

		for ( const pattern_source& source : shelf.sources )
			if ( source.path == entry.name )
				known = &source;

		if ( ( known && known->loaded == now ) || patterning_opened ( at, entry.name ) != SCENE_NONE )
			continue;

		os::folder_ready ( stock::path_parent ( full ) );

		if ( !journal_file ( *at.doc, full.get ( ), known ? known->file : stock::text ( ), now, bodies_write, "Change pattern" ) ) {

			why = at.doc->problem;

			return false;

		}

	}

	return true;

}

void workshop::patterning_look ( const document& doc, pattern_snapshot& out ) {

	const world::world& in = *doc.in;

	out.ids.clear ( );
	out.scenes.clear ( );
	out.texts.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !journal_shows ( doc, one ) )
			continue;

		out.ids.push ( world::scene_key ( in, one ) );
		out.scenes.push ( world::scene_of ( in, one ) );
		out.texts.push ( journal_capture ( in, one, TYPES_NONE ) );

	}

}

stock::text workshop::patterning_bare ( uint64_t id ) {

	return stock::writer ( ).letter ( '@' ).natural ( id ).add ( " entity\n" ).take ( );

}

void workshop::patterning_record ( document& doc, const pattern_snapshot& before ) {

	doc.follows = true;

	pattern_snapshot now;
	stock::table < uint64_t, int32_t > old;
	stock::table < uint64_t, int32_t > fresh;
	stock::list < journal_op > filled;
	stock::list < journal_op > gone;

	patterning_look ( doc, now );

	for ( int32_t i = 0; i < before.ids.count ( ); i++ )
		old.set ( before.ids [ i ], i );

	for ( int32_t i = 0; i < now.ids.count ( ); i++ ) {

		const int32_t* was = old.find ( now.ids [ i ] );
		journal_op op;

		fresh.set ( now.ids [ i ], i );

		if ( was && before.texts [ *was ] == now.texts [ i ] )
			continue;

		op.id = now.ids [ i ];
		op.scene = now.scenes [ i ];
		op.before = was ? before.texts [ *was ] : patterning_bare ( op.id );
		op.after = now.texts [ i ];

		if ( !was ) {

			journal_op made;

			made.id = op.id;
			made.scene = op.scene;
			made.after = op.before;
			doc.pending.ops.push ( stock::move ( made ) );

		}

		filled.push ( stock::move ( op ) );

	}

	for ( int32_t i = 0; i < before.ids.count ( ); i++ ) {

		if ( fresh.find ( before.ids [ i ] ) )
			continue;

		journal_op emptied;
		journal_op removed;

		emptied.id = before.ids [ i ];
		emptied.scene = before.scenes [ i ];
		emptied.before = before.texts [ i ];
		emptied.after = patterning_bare ( emptied.id );
		removed.id = emptied.id;
		removed.scene = emptied.scene;
		removed.before = emptied.after;
		filled.push ( stock::move ( emptied ) );
		gone.push ( stock::move ( removed ) );

	}

	for ( journal_op& op : filled )
		doc.pending.ops.push ( stock::move ( op ) );

	for ( journal_op& op : gone )
		doc.pending.ops.push ( stock::move ( op ) );

}

bool workshop::patterning_placement ( const world::world& in, int32_t type ) {

	return type != TYPES_NONE && ( type == in.types.parent || type == in.types.position || type == in.types.rotation || type == in.types.position_2d || type == in.types.rotation_2d );

}

void workshop::patterning_hold ( world::world& in, world::entity root ) {

	world::pattern_tag tag;

	if ( !world::patterns_tag ( in, root, tag ) )
		return;

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( patterning_placement ( in, type ) )
			world::patterns_mark ( tag, in.types.types [ type ].name.get ( ) );

	world::patterns_tag_set ( in, root, tag );

}

bool workshop::patterning_held ( const world::world& in, const world::pattern_tag& tag, uint64_t id, const stock::text& path ) {

	int32_t dot = path.find ( "." );
	stock::text type = dot >= 0 ? path.part ( 0, dot ) : path;
	const world::type_registry& types = in.types;

	if ( types.types [ types.switched_off ].name == type ) {

		world::entity one = world::scenes_find ( in, id );

		return world::nesting_films ( in, one ) && world::world_has ( in, one, types.switched_off ) && world::world_has ( in, world::scenes_find ( in, tag.instance ), types.nested_scene );

	}

	if ( id != tag.instance )
		return false;

	if ( tag.source == tag.pattern && types.types [ types.nested_scene ].name == type )
		return world::world_has ( in, world::scenes_find ( in, id ), types.nested_scene );

	for ( int32_t each = 0; each < types.types.count ( ); each++ )
		if ( ( patterning_placement ( in, each ) || ( tag.source == tag.pattern && ( each == types.scale || each == types.scale_2d ) ) ) && types.types [ each ].name == type )
			return true;

	return false;

}

void workshop::patterning_split ( const stock::text& overrides, stock::list < stock::text >& out ) {

	int32_t start = 0;

	for ( int32_t i = 0; i <= overrides.size ( ); i++ ) {

		if ( i < overrides.size ( ) && overrides [ i ] != ' ' )
			continue;

		if ( i > start )
			out.push ( overrides.part ( start, i - start ) );

		start = i + 1;

	}

}

void workshop::patterning_tree ( const world::world& in, world::entity root, stock::list < world::entity >& out ) {

	out.push ( root );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, out [ i ], children );

		for ( int32_t child = 0; child < count; child++ )
			out.push ( children [ child ] );

	}

}

bool workshop::patterning_member ( action_context& at, const action_values& given, world::entity& one, world::pattern_tag& tag, action_result& out ) {

	one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );

	if ( one.valid ( ) && world::patterns_tag ( *at.doc->in, one, tag ) )
		return true;

	out.message = stock::text ( one.valid ( ) ? "the entity is not part of a pattern's copy" : "there is no entity with that id in the document" );

	return false;

}

bool workshop::patterning_named ( action_context& at, const char* path, stock::text& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	if ( path && stock::text ( path ).ends ( PATTERNS_EXTENSION ) && making_relative ( root, stock::text ( path ), out ) )
		return true;

	why = stock::writer ( ).add ( "a pattern is a .pattern file inside the game's folder, " ).add ( root ).take ( );

	return false;

}

bool workshop::patterning_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	world::entity top = journal_entity ( doc, actions_id ( given.get ( "id" ) ) );
	const char* wanted = given.get ( "path" );
	stock::text path;
	pattern_shelf shelf;
	world::pattern_tag tag;

	if ( !top.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	uint64_t top_id = world::scene_key ( in, top );

	if ( world::patterns_tag ( in, top, tag ) && tag.instance != top_id ) {

		out.message = stock::text ( "the entity is inside another pattern's copy; unpack that copy first" );

		return false;

	}

	if ( world::world_has ( in, top, in.types.nested_scene ) ) {

		out.message = stock::text ( "a placed scene follows its own file already; put it under an empty entity and make a pattern of that one" );

		return false;

	}

	if ( !wanted || !wanted [ 0 ] ) {

		stock::text name = naming_title ( in, top );

		path = stock::writer ( ).add ( "patterns/" ).add ( name.empty ( ) ? stock::text ( "pattern" ) : name ).add ( PATTERNS_EXTENSION ).take ( );
		wanted = path.get ( );

	}

	stock::text relative;

	if ( !patterning_named ( at, wanted, relative, out.message ) || !patterning_open ( at, shelf, out.message ) )
		return false;

	if ( os::file_exists ( stock::path_join ( browsing_root ( *at.game ), relative ) ) ) {

		out.message = stock::writer ( ).add ( relative ).add ( " is already there; give another name" ).take ( );

		return false;

	}

	world::world& to = *shelf.library.store;
	stock::list < world::entity > members;
	stock::list < world::entity > sources;
	stock::table < uint64_t, world::entity > links;
	pattern_snapshot before;
	world::pattern_entry entry;

	entry.name = relative;
	entry.scene = world::scenes_open ( shelf.library.set, relative.get ( ) );
	patterning_look ( doc, before );
	patterning_tree ( in, top, members );

	for ( world::entity member : members ) {

		world::entity source = world::scenes_create ( to, shelf.library.set, entry.scene );

		links.set ( world::patterns_entity_key ( member ), source );
		sources.push ( source );

	}

	entry.key = world::scene_key ( to, sources [ 0 ] );

	for ( int32_t i = 0; i < members.count ( ); i++ ) {

		for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

			if ( !world::patterns_copied ( type, in ) || !world::world_has ( in, members [ i ], type ) || ( i == 0 && type == in.types.parent ) )
				continue;

			uint8_t* target = world::world_has ( to, sources [ i ], type ) ? world::world_write ( to, sources [ i ], type ) : world::world_add ( to, sources [ i ], type );
			const uint8_t* from = world::world_read ( in, members [ i ], type );

			if ( target && from )
				world::patterns_copy ( in, from, to, target, in.types.types [ type ], links );

		}

		if ( world::patterns_tag ( in, members [ i ], tag ) ) {

			const world::entity* inner = links.find ( world::patterns_entity_key ( journal_entity ( doc, tag.instance ) ) );

			if ( inner ) {

				tag.instance = world::scene_key ( to, *inner );
				world::patterns_tag_set ( to, sources [ i ], tag );

			}

		}

	}

	world::patterns_relink ( to, sources );
	shelf.library.entries.push ( entry );

	for ( int32_t i = 0; i < members.count ( ); i++ ) {

		world::pattern_tag made;

		made.pattern = entry.key;
		made.source = world::scene_key ( to, sources [ i ] );
		made.instance = top_id;
		world::patterns_tag_set ( in, members [ i ], made );

	}

	patterning_hold ( in, top );
	patterning_record ( doc, before );

	if ( !patterning_store ( at, shelf, out.message ) )
		return false;

	out.value = relative;
	out.message = stock::writer ( ).add ( "made " ).add ( relative ).add ( " with " ).number ( members.count ( ) ).add ( members.count ( ) == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::patterning_place ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	stock::text path;
	pattern_shelf shelf;
	pattern_snapshot before;

	bool nested = stock::text ( given.get ( "path" ) ).ends ( NESTING_EXTENSION );

	if ( nested && !making_relative ( browsing_root ( *at.game ), stock::text ( given.get ( "path" ) ), path ) ) {

		out.message = stock::text ( "the scene must be inside the game's folder" );

		return false;

	}

	if ( ( !nested && !patterning_named ( at, given.get ( "path" ), path, out.message ) ) || !patterning_open ( at, shelf, out.message, nested ? path : stock::text ( ) ) )
		return false;

	uint64_t under = actions_id ( given.get ( "parent" ) );
	uint32_t into = under ? journal_home ( doc, under ) : journal_into ( doc );

	if ( !patterning_fits ( at, shelf, path, into, out.message ) )
		return false;

	patterning_look ( doc, before );

	world::entity root = world::patterns_place ( *doc.in, *doc.set, into, shelf.library, path.get ( ), out.message );

	if ( !root.valid ( ) )
		return false;

	uint64_t id = world::scene_key ( *doc.in, root );

	patterning_hold ( *doc.in, root );
	journal_place_last ( doc, id );
	patterning_record ( doc, before );

	if ( !placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) || ( under && !journal_move ( doc, id, under, 0 ) ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( "placed " ).add ( stock::path_stem ( path ) ).take ( );

	return true;

}

bool workshop::patterning_fits ( action_context& at, const pattern_shelf& shelf, const stock::text& path, uint32_t into, stock::text& why ) {

	stock::text home = patterning_home ( at, into );
	const world::pattern_entry* entry = world::patterns_entry ( shelf.library, path.get ( ) );

	if ( entry && shelf.looped.has ( entry->key ) ) {

		why = patterning_circle ( shelf, entry->key );

		return false;

	}

	if ( home.empty ( ) || !world::nesting_reaches ( shelf.library, path, home ) )
		return true;

	why = world::nesting_alike ( path, home ) ? stock::text ( "a scene cannot hold itself" ) : stock::writer ( ).add ( path ).add ( " already holds " ).add ( home ).add ( ", so it cannot go inside it" ).take ( );

	return false;

}

stock::text workshop::patterning_home ( action_context& at, uint32_t scene ) {

	stock::text home = at.doc->name;
	stock::text relative;

	for ( const scene_beside& one : at.doc->beside )
		if ( one.scene == scene )
			home = one.path;

	return making_relative ( browsing_root ( *at.game ), home, relative ) ? relative : stock::text ( );

}

stock::text workshop::patterning_circle ( const pattern_shelf& shelf, uint64_t key ) {

	const world::pattern_entry* entry = world::patterns_entry_key ( shelf.library, key );

	return stock::writer ( ).add ( entry ? entry->name : stock::text ( ) ).add ( " holds itself through the scenes and patterns in it; take one of them out" ).take ( );

}

void workshop::patterning_follow ( document& doc ) {

	pattern_snapshot before;

	patterning_look ( doc, before );

	if ( world::nesting_follow ( *doc.in ) > 0 )
		patterning_record ( doc, before );

}

bool workshop::patterning_apply ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	world::entity one;
	world::pattern_tag tag;
	pattern_shelf shelf;
	pattern_snapshot before;

	patterning_follow ( doc );

	if ( !patterning_member ( at, given, one, tag, out ) || !patterning_open ( at, shelf, out.message ) )
		return false;

	const world::pattern_entry* entry = world::patterns_entry_key ( shelf.library, tag.pattern );

	if ( !entry ) {

		out.message = stock::text ( "the copy's pattern file is gone from the game's folder" );

		return false;

	}

	if ( shelf.looped.has ( entry->key ) ) {

		out.message = patterning_circle ( shelf, entry->key );

		return false;

	}

	world::world& to = *shelf.library.store;
	world::entity source = world::patterns_root ( shelf.library, *entry );
	uint64_t source_id = world::scene_key ( to, source );
	stock::text name = entry->name;
	stock::lines_writer stood;
	bool nested = name.ends ( NESTING_EXTENSION );

	for ( int32_t type = 0; !nested && type < to.types.types.count ( ); type++ )
		if ( patterning_placement ( to, type ) && world::world_has ( to, source, type ) )
			world::scene_write_component ( to, source, type, stood );

	for ( const scene_beside& each : doc.beside ) {

		stock::text beside;

		if ( making_relative ( browsing_root ( *at.game ), each.path, beside ) && beside == name ) {

			out.message = stock::writer ( ).add ( name ).add ( " is open beside this scene; change it there, or close it first" ).take ( );

			return false;

		}

	}

	patterning_look ( doc, before );

	if ( !world::patterns_apply ( in, *doc.set, shelf.library, one, out.message ) )
		return false;

	source = world::scenes_find ( to, source_id );

	for ( int32_t type = 0; !nested && type < to.types.types.count ( ); type++ )
		if ( patterning_placement ( to, type ) && world::world_has ( to, source, type ) )
			world::world_remove ( to, source, type );

	if ( stood.out.size ( ) > 0 && !world::scene_apply ( to, world::scene_of ( to, source ), stood.out.get ( ), stood.out.size ( ), out.message ) )
		return false;

	for ( const world::pattern_entry& each : shelf.library.entries )
		world::patterns_detect ( to, shelf.library, each.key );

	patterning_hold ( in, journal_entity ( doc, tag.instance ) );
	patterning_record ( doc, before );

	if ( !patterning_store ( at, shelf, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "applied to " ).add ( name ).take ( );

	return true;

}

bool workshop::patterning_revert ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const char* path = given.get ( "path" );
	world::entity one;
	world::pattern_tag tag;
	pattern_shelf shelf;
	pattern_snapshot before;
	stock::list < stock::text > changed;
	int32_t reverted = 0;
	bool returned = false;

	patterning_follow ( doc );

	if ( !patterning_member ( at, given, one, tag, out ) || !patterning_open ( at, shelf, out.message ) )
		return false;

	uint64_t id = world::scene_key ( *doc.in, one );

	patterning_look ( doc, before );
	world::patterns_detect ( *doc.in, shelf.library, tag.pattern );
	world::patterns_tag ( *doc.in, one, tag );
	patterning_split ( tag.overrides, changed );

	for ( const stock::text& each : changed ) {

		if ( path && path [ 0 ] && !( each == path ) && !each.starts ( stock::writer ( ).add ( path ).letter ( '.' ).take ( ).get ( ) ) )
			continue;

		if ( each.starts ( PATTERNS_GONE ) ) {

			world::patterns_tag ( *doc.in, one, tag );
			world::patterns_unmark ( tag, each.get ( ) );
			world::patterns_tag_set ( *doc.in, one, tag );
			returned = true;
			reverted++;

			continue;

		}

		if ( !patterning_held ( *doc.in, tag, id, each ) && world::patterns_revert ( *doc.in, shelf.library, one, each.get ( ) ) )
			reverted++;

	}

	if ( returned )
		world::patterns_sync ( *doc.in, *doc.set, shelf.library, tag.pattern );

	patterning_record ( doc, before );
	out.message = stock::writer ( ).add ( "reverted " ).number ( reverted ).add ( reverted == 1 ? " change" : " changes" ).take ( );

	return true;

}

bool workshop::patterning_overrides ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	world::pattern_tag tag;
	stock::list < stock::text > changed;
	stock::writer lines;
	int32_t count = 0;

	if ( !patterning_member ( at, given, one, tag, out ) )
		return false;

	patterning_split ( tag.overrides, changed );

	for ( const stock::text& each : changed ) {

		if ( patterning_held ( *at.doc->in, tag, world::scene_key ( *at.doc->in, one ), each ) )
			continue;

		lines.add ( each ).letter ( '\n' );
		count++;

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " change from the pattern" : " changes from the pattern" ).take ( );

	return true;

}

bool workshop::patterning_variant ( action_context& at, const action_values& given, action_result& out ) {

	stock::text base;
	stock::text path;
	pattern_shelf shelf;

	if ( !patterning_named ( at, given.get ( "base" ), base, out.message ) || !patterning_named ( at, given.get ( "path" ), path, out.message ) || !patterning_open ( at, shelf, out.message ) )
		return false;

	if ( os::file_exists ( stock::path_join ( browsing_root ( *at.game ), path ) ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is already there; give another name" ).take ( );

		return false;

	}

	if ( !world::patterns_variant ( shelf.library, base.get ( ), path.get ( ), out.message ) || !patterning_store ( at, shelf, out.message ) )
		return false;

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( path ).add ( " from " ).add ( base ).take ( );

	return true;

}

bool workshop::patterning_unpack ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	world::entity one;
	world::pattern_tag tag;
	stock::list < world::entity > members;

	if ( !patterning_member ( at, given, one, tag, out ) )
		return false;

	world::patterns_members ( in, tag.pattern, tag.instance, members );

	const int32_t types [ 2 ] = { in.types.pattern_member, in.types.nested_scene };

	for ( world::entity member : members )
		for ( int32_t type : types )
			if ( world::world_has ( in, member, type ) && !journal_remove ( *at.doc, world::scene_key ( in, member ), in.types.types [ type ].name.get ( ) ) )
				return false;

	out.message = stock::writer ( ).add ( "unpacked " ).number ( members.count ( ) ).add ( members.count ( ) == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::patterning_used ( const document& doc ) {

	const world::world& in = *doc.in;
	world::pattern_tag tag;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && journal_holds ( doc, world::scene_of ( in, one ) ) && world::patterns_tag ( in, one, tag ) )
			return true;

	}

	return false;

}

bool workshop::patterning_refresh ( action_context& at, const action_values&, action_result& out ) {

	document& doc = *at.doc;
	pattern_shelf shelf;
	pattern_snapshot before;
	stock::list < stock::text > troubles;

	if ( !patterning_open ( at, shelf, out.message ) )
		return false;

	patterning_look ( doc, before );
	world::nesting_follow ( *doc.in );
	troubles = shelf.missing;

	for ( int32_t which : shelf.order ) {

		const world::pattern_entry& entry = shelf.library.entries [ which ];
		stock::list < world::pattern_copy > copies;
		stock::text trouble;

		world::patterns_copies ( *doc.in, entry.key, copies );

		if ( copies.empty ( ) )
			continue;

		if ( shelf.looped.has ( entry.key ) )
			trouble = patterning_circle ( shelf, entry.key );

		for ( const world::pattern_copy& copy : copies )
			if ( trouble.empty ( ) )
				patterning_fits ( at, shelf, entry.name, copy.scene, trouble );

		if ( trouble.empty ( ) )
			world::patterns_sync ( *doc.in, *doc.set, shelf.library, entry.key );
		else
			troubles.push ( trouble );

	}

	patterning_record ( doc, before );

	stock::writer said;

	said.add ( doc.pending.ops.empty ( ) ? PATTERNING_FOLLOWED : "brought the copies up to their files" );

	for ( int32_t i = 0; i < troubles.count ( ); i++ )
		said.add ( i ? "; " : ", but not all: " ).add ( troubles [ i ] );

	out.message = said.take ( );

	return true;

}

void workshop::patterning_fresh ( document& doc, project& game, bool whole, stock::list < world::pattern_file >& out ) {

	action_context at;
	pattern_shelf shelf;
	stock::text root = browsing_root ( game );
	stock::text why;
	stock::list < os::folder_entry > entries;

	at.doc = &doc;
	at.game = &game;
	out.clear ( );
	world::patterns_start ( shelf.library, *doc.in, world::scenes_new_id ( *doc.in, *doc.set ) );
	os::folder_walk ( root, entries );

	const stock::text home = patterning_home ( at, doc.scene );
	bool any = whole;

	for ( const os::folder_entry& entry : entries ) {

		stock::list < uint8_t > bytes;
		stock::text path;
		stock::text letters;
		bool pattern = entry.name.ends ( PATTERNS_EXTENSION );

		if ( entry.folder || ( !pattern && !entry.name.ends ( NESTING_EXTENSION ) ) || !making_relative ( root, entry.name, path ) )
			continue;

		if ( path == home && !whole )
			continue;

		uint32_t open = patterning_opened ( at, path );

		if ( open != SCENE_NONE )
			letters = patterning_live ( at, open );
		else if ( os::file_load ( stock::path_join ( root, path ), bytes ) == os::file_error::NONE )
			letters = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		bool copied = letters.find ( PATTERNING_COPIED ) >= 0;

		any = any || copied;

		if ( ( pattern || copied ) && !patterning_read ( shelf, path, letters, why ) && shelf.library.entries.count ( ) > shelf.sources.count ( ) )
			shelf.library.entries.pop ( );

	}

	if ( !any || !patterning_scenes ( at, shelf, stock::text ( ), why ) )
		return;

	world::nesting_follow ( *shelf.library.store );
	patterning_settle ( shelf );

	for ( const pattern_source& source : shelf.sources ) {

		stock::text now = patterning_text ( shelf, source.path.get ( ) );

		if ( !( now == source.loaded ) )
			world::patterns_file ( out, source.path, now );

	}

}