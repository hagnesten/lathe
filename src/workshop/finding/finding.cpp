#include "workshop/finding/finding.h"
#include "workshop/calling/calling.h"
#include "workshop/naming/naming.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "os/files/folders/folders.h"
#include "content/kinds/kinds.h"
#include "models/wires/files/files.h"
#include "content/sidecars/sidecars.h"
#include "net/sessions/rules/rules.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::finding_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "finder_open",
			.title = "Find",
			.shape = gui::glyph::SEARCH,
			.description = "Opens the finder over the editor: typing finds actions to run, entities to select and the game's files.",
			.menu = "Edit/Find",
			.shortcut = "Ctrl+K",
			.keywords = "search look go quick open palette",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = finding_open
		},
		{
			.name = "field_pick",
			.title = "Pick for field",
			.description = "Opens the finder to pick what a field points at: an entity for a link, or a file of the right kind for a picture, model, sound, font or map.",
			.keywords = "reference link object picker choose target",
			.needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = finding_pick,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "the entity whose field it fills", .required = true },
				{ .name = "field", .tip = "the field, as type.field", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::finding_open ( action_context& at, const action_values& given, action_result& out ) {

	at.reference->active = false;
	*at.finding = true;
	out.message = stock::text ( "finding" );

	return true;

}

bool workshop::finding_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.doc->in ) {

		out.message = stock::text ( "no scene is open to find entities in" );

		return false;

	}

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	stock::text whole ( given.get ( "field" ) );
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? world::types_find ( in.types, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	const world::type_record* record = world::types_at ( in.types, type );
	world::field_record slot;
	stock::text name = whole.part ( dot + 1, whole.size ( ) - dot - 1 );
	int32_t item = 0;
	const world::field_record* found = world::types_field ( in.types, type, name, slot );
	const world::field_record* listed = found ? nullptr : world::types_listed ( in.types, type, name, item, slot );
	const world::field_record* named = listed ? listed : found;

	if ( listed )
		found = &slot;

	if ( !world::scenes_find ( in, id ).valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( !found ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no field " ).add ( whole ).get ( ) );

		return false;

	}

	bool link = found->kind == world::field_kind::ENTITY && found->count == 1;
	bool file = found->count == 1 && ( found->kind == world::field_kind::ASSET || ( found->kind == world::field_kind::TEXT && found->asset != TYPES_ASSET_NONE ) );

	if ( !link && !file ) {

		out.message = stock::text ( stock::writer ( ).add ( whole ).add ( " holds neither a link nor a file to pick" ).get ( ) );

		return false;

	}

	find_target& target = *at.reference;

	target.active = true;
	target.entity = id;
	target.object = stock::text ( );
	target.within = finding_within ( in.types, *found );
	target.field = whole;
	target.title = stock::text ( stock::writer ( ).add ( naming_label ( record->name.get ( ) ) ).add ( " " ).add ( naming_label ( named->name.get ( ) ) ).get ( ) );
	target.kind = link ? TARGETING_ENTITY : TARGETING_FILE;
	target.asset = link ? TYPES_ASSET_NONE : found->asset;
	*at.finding = true;
	out.message = stock::text ( stock::writer ( ).add ( "picking " ).add ( link ? "an entity" : targeting_asset_name ( target.asset ) ).add ( " for " ).add ( whole ).get ( ) );

	return true;

}

stock::text workshop::finding_within ( const world::type_registry& types, const world::field_record& field ) {

	const world::type_record* held = field.object.empty ( ) ? nullptr : world::types_at ( types, world::types_find ( types, field.object.get ( ) ) );

	return held ? held->roster : stock::text ( );

}

void workshop::finding_search_for ( const world::world* in, uint32_t scene, const stock::list < stock::text >& files, const find_target& target, const char* query, stock::list < find_hit >& out ) {

	const char* typed = query ? query : "";
	find_hit none;

	out.clear ( );
	none.kind = target.kind == TARGETING_ENTITY ? FINDING_ENTITY : FINDING_FILE;
	none.words = stock::text ( "None" );
	none.detail = stock::text ( target.kind == TARGETING_ENTITY ? "clears the link" : "clears the file" );

	if ( stock::contains_folded ( "None", typed ) )
		out.push ( none );

	if ( target.kind == TARGETING_ENTITY ) {

		for ( int32_t index = 0; in && index < in->entities.slots.count ( ) && out.count ( ) < FINDING_PICK_MOST; index++ ) {

			world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || !world::scene_within ( *in, one, scene ) || world::scene_key ( *in, one ) == target.entity )
				continue;

			stock::text title = naming_title ( *in, one );

			if ( !stock::contains_folded ( title.get ( ), typed ) )
				continue;

			find_hit hit;

			hit.kind = FINDING_ENTITY;
			hit.words = title;
			hit.id = world::scene_key ( *in, one );
			hit.detail = stock::text ( stock::writer ( ).add ( "entity  @" ).natural ( hit.id ).get ( ) );
			out.push ( hit );

		}

		return;

	}

	for ( const stock::text& file : files ) {

		if ( out.count ( ) >= FINDING_PICK_MOST )
			return;

		if ( !target.within.empty ( ) ) {

			if ( !file.starts ( target.within.get ( ) ) || !file.ends ( ".json" ) || !stock::contains_folded ( file.get ( ), typed ) )
				continue;

			find_hit object;

			object.kind = FINDING_FILE;
			object.words = stock::path_stem ( file );
			object.detail = file;
			object.line = file;
			out.push ( object );

			continue;

		}

		int32_t kind = static_cast < int32_t > ( content::kinds_of ( file ) );

		if ( target.asset == TYPES_ASSET_CODE && ( file.ends ( ".shade" ) || models::wires_is ( file ) ) )
			kind = TYPES_ASSET_CODE;

		if ( target.asset == TYPES_ASSET_SHINE && file.ends ( ".shade" ) )
			kind = TYPES_ASSET_SHINE;

		if ( target.asset == TYPES_ASSET_BAKED && file.ends ( ".baked" ) )
			kind = TYPES_ASSET_BAKED;

		if ( target.asset == TYPES_ASSET_SCENE && file.ends ( ".scene" ) )
			kind = TYPES_ASSET_SCENE;

		if ( target.asset == TYPES_ASSET_MIND && file.ends ( ".mind" ) )
			kind = TYPES_ASSET_MIND;

		if ( target.asset == TYPES_ASSET_DEEDS && file.ends ( ".deeds" ) )
			kind = TYPES_ASSET_DEEDS;

		if ( target.asset == TYPES_ASSET_PAGE && file.ends ( ".page" ) )
			kind = TYPES_ASSET_PAGE;

		if ( target.asset == TYPES_ASSET_SPLATS && stock::equal_folded ( stock::path_extension ( file ).get ( ), "ply" ) )
			kind = TYPES_ASSET_SPLATS;

		bool takes = target.asset == TYPES_ASSET_NONE || kind == target.asset || ( target.asset == TYPES_ASSET_SHADE && ( kind == TYPES_ASSET_PICTURE || kind == TYPES_ASSET_PROFILE ) ) || ( target.asset == TYPES_ASSET_GROUND && ( kind == TYPES_ASSET_PICTURE || kind == TYPES_ASSET_HEIGHTS ) );

		if ( kind == TYPES_ASSET_NONE || !takes || !stock::contains_folded ( file.get ( ), typed ) )
			continue;

		find_hit hit;

		hit.kind = FINDING_FILE;
		hit.words = stock::path_name ( file );
		hit.detail = stock::text ( stock::writer ( ).add ( targeting_asset_name ( kind ) ).add ( "  " ).add ( file ).get ( ) );
		hit.line = file;
		out.push ( hit );

	}

}

void workshop::finding_files ( const stock::text& root, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( root.empty ( ) || os::folder_walk ( root, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found ) {

		if ( one.folder || one.name.empty ( ) || one.name [ 0 ] == '.' || content::sidecars_unfinished ( stock::path_name ( one.name ) ) || one.name.find ( "/." ) >= 0 || one.name.find ( "\\." ) >= 0 )
			continue;

		out.push ( one.name );

		if ( out.count ( ) >= FINDING_FILES_MOST )
			return;

	}

}

int32_t workshop::finding_rank ( const char* words, const char* query ) {

	if ( stock::equal_folded ( words, query ) )
		return FINDING_SAME;

	int32_t at = 0;

	while ( query [ at ] && stock::lower ( words [ at ] ) == stock::lower ( query [ at ] ) )
		at++;

	if ( !query [ at ] )
		return FINDING_STARTS;

	return stock::contains_folded ( words, query ) ? FINDING_HOLDS : FINDING_KEYWORD;

}

bool workshop::finding_fits ( const stock::list < find_hit >& out, int32_t rank ) {

	return out.count ( ) < FINDING_MOST || out.back ( ).rank > rank;

}

void workshop::finding_put ( stock::list < find_hit >& out, find_hit& hit ) {

	if ( out.count ( ) >= FINDING_MOST )
		out.pop ( );

	int32_t at = out.count ( );

	out.push ( find_hit ( ) );

	for ( ; at > 0 && out [ at - 1 ].rank > hit.rank; at-- )
		out [ at ] = stock::move ( out [ at - 1 ] );

	out [ at ] = stock::move ( hit );

}

void workshop::finding_settings ( const char* query, bool project, stock::list < find_hit >& out ) {

	const finding_setting rows [ ] = {
		{ "Theme", "dark light colors appearance", true },
		{ "Interface size", "zoom scale ui", true },
		{ "Tile size", "content view thumbnails previews small medium large", true },
		{ "Code text size", "font zoom editor", true, true },
		{ "Code colors", "theme syntax highlight keyword comment", true, true },
		{ "Frame rate", "fps cap vsync", true },
		{ "HDR", "high dynamic range display brightness", true },
		{ "Show stats", "overlay counters", true },
		{ "Check code while typing", "syntax errors live", true },
		{ "Code editor", "visual studio vscode ide external program", true },
		{ "Game name", "title" },
		{ "Scene", "first scene start" },
		{ "Code folder", "module source" },
		{ "Controls", "actions input keys bindings" },
		{ "Mixer", "sound audio buses effects" },
		{ "Window size", "resolution width height" },
		{ "Starts in", "full screen fullscreen windowed borderless" },
		{ "Console key", "commands cheats type shipped game" },
		{ "Compiler", "clang lathe cc" },
		{ "Pictures", "textures packing compression quality" },
		{ "Tick rate", "ticks per second hz rate fixed step" },
		{ "Catch-up", "catch up slow frames" },
		{ "Speed", "time scale slow motion" },
		{ "Smooth drawing", "interpolate blend between ticks" },
		{ "Tick by the sound", "music audio device clock sync" },
		{ "Sub-tick input", "subtick moment inside a tick" },
		{ "Changes a tick", "sub-tick subtick input most" },
		{ "Random seed", "repeat same numbers luck" },
		{ "Posed joints", "animation budget characters crowd most" },
		{ "Systems", "every off rate per system" }
	};

	for ( const finding_setting& one : rows )
		finding_setting_add ( query, project, one, out );

	for ( const net::rule_setting& one : net::rules_settings )
		finding_setting_add ( query, project, { one.title, "network online" }, out );

	for ( const net::rule_words& one : net::rules_worded )
		finding_setting_add ( query, project, { one.title, "network online" }, out );

}

void workshop::finding_setting_add ( const char* query, bool project, const finding_setting& one, stock::list < find_hit >& out ) {

	stock::writer haystack;

	haystack.add ( one.name ).letter ( ' ' ).add ( one.words ).add ( " setting settings" );

	if ( ( !one.editor && !project ) || !stock::contains_folded ( haystack.get ( ), query ) )
		return;

	int32_t rank = finding_rank ( one.name, query );

	if ( !finding_fits ( out, rank ) )
		return;

	find_hit hit;

	hit.kind = FINDING_ACTION;
	hit.words = stock::text ( one.name );
	hit.detail = stock::text ( one.code ? "setting  Code" : one.editor ? "setting  Editor" : "setting  Project" );
	hit.line = stock::text ( one.code ? "settings_show page=code" : one.editor ? "settings_show page=editor" : "settings_show page=project" );
	hit.rank = rank;
	finding_put ( out, hit );

}

void workshop::finding_search ( const action_registry& registry, const action_context& at, const world::world* in, uint32_t scene, const stock::text& root, const stock::list < stock::text >& files, const char* query, stock::list < find_hit >& out ) {

	out.clear ( );

	if ( !query || !query [ 0 ] )
		return;

	for ( const action_definition& one : registry.actions ) {

		stock::writer haystack;
		stock::text why;

		haystack.add ( one.name ).letter ( ' ' ).add ( one.title ).letter ( ' ' ).add ( one.keywords );

		if ( one.name == "finder_open" || !stock::contains_folded ( haystack.get ( ), query ) )
			continue;

		int32_t rank = finding_rank ( one.title.get ( ), query );

		if ( !finding_fits ( out, rank ) )
			continue;

		find_hit hit;
		action_line line ( one.name.get ( ) );
		bool open = false;

		for ( const action_argument& argument : one.arguments ) {

			if ( !argument.required )
				continue;

			if ( argument.kind == argument_kind::ENTITY && argument.name == "id" && !at.selection.empty ( ) )
				line.entity ( "id", at.selection [ 0 ] );
			else
				open = true;

		}

		hit.kind = FINDING_ACTION;
		hit.words = one.title;
		hit.detail = one.shortcut.empty ( ) ? stock::text ( "action" ) : stock::text ( stock::writer ( ).add ( "action  " ).add ( one.shortcut ).get ( ) );
		hit.line = open ? stock::text ( stock::writer ( ).add ( line.take ( ) ).letter ( ' ' ).get ( ) ) : line.take ( );
		hit.asks = open;
		hit.ready = actions_needs_met ( one, at, why );
		hit.rank = rank;
		finding_put ( out, hit );

	}

	finding_settings ( query, at.game != nullptr, out );

	if ( in ) {

		for ( int32_t index = 0; index < in->entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || !world::scene_within ( *in, one, scene ) )
				continue;

			stock::text title = naming_title ( *in, one );

			int32_t rank = finding_rank ( title.get ( ), query );

			if ( rank == FINDING_KEYWORD || !finding_fits ( out, rank ) )
				continue;

			find_hit hit;

			hit.kind = FINDING_ENTITY;
			hit.words = title;
			hit.id = world::scene_key ( *in, one );
			hit.detail = stock::text ( stock::writer ( ).add ( "entity  @" ).natural ( hit.id ).get ( ) );
			hit.rank = rank;
			finding_put ( out, hit );

		}

	}

	for ( const stock::text& file : files ) {

		if ( !stock::contains_folded ( file.get ( ), query ) )
			continue;

		stock::text name = stock::path_name ( file );
		int32_t rank = finding_rank ( name.get ( ), query );

		if ( !finding_fits ( out, rank ) )
			continue;

		find_hit hit;

		hit.kind = FINDING_FILE;
		hit.words = name;
		hit.detail = stock::text ( stock::writer ( ).add ( "file  " ).add ( file ).get ( ) );
		hit.path = stock::path_join ( root, file );
		hit.rank = rank;
		finding_put ( out, hit );

	}

}