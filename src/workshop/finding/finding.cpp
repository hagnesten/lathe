#include "workshop/finding/finding.h"
#include "workshop/naming/naming.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "os/files/folders/folders.h"
#include "content/kinds/kinds.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::finding_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "finder_open" );
	made.title = stock::text ( "Find" );
	made.description = stock::text ( "Opens the finder over the editor: typing finds actions to run, entities to select and the game's files." );
	made.menu = stock::text ( "Edit/Find" );
	made.shortcut = stock::text ( "Ctrl+K" );
	made.keywords = stock::text ( "search look go quick open palette" );
	made.run = finding_open;
	actions_register ( registry, made, why );

	action_definition pick;
	action_argument id;
	action_argument field;

	pick.journaled = false;
	pick.needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_DOCUMENT;
	pick.name = stock::text ( "field_pick" );
	pick.title = stock::text ( "Pick for field" );
	pick.description = stock::text ( "Opens the finder to pick what a field points at: an entity for a link, or a file of the right kind for a picture, model, sound, font or map." );
	pick.keywords = stock::text ( "reference link object picker choose target" );
	id.name = stock::text ( "id" );
	id.kind = argument_kind::ENTITY;
	id.tip = stock::text ( "the entity whose field it fills" );
	id.required = true;
	field.name = stock::text ( "field" );
	field.tip = stock::text ( "the field, as type.field" );
	field.required = true;
	pick.arguments.push ( id );
	pick.arguments.push ( field );
	pick.run = finding_pick;
	actions_register ( registry, pick, why );

}

bool workshop::finding_open ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.finding ) {

		out.message = stock::text ( "there is no finder here" );

		return false;

	}

	if ( at.reference )
		at.reference->active = false;

	*at.finding = true;
	out.message = stock::text ( "finding" );

	return true;

}

bool workshop::finding_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.finding || !at.reference || !at.doc || !at.doc->in ) {

		out.message = stock::text ( "there is no finder here" );

		return false;

	}

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	stock::text whole ( given.get ( "field" ) ? given.get ( "field" ) : "" );
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? world::types_find ( in.types, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	const world::type_record* record = world::types_at ( in.types, type );
	const world::field_record* found = nullptr;

	for ( int32_t i = 0; record && i < record->fields.count ( ); i++ )
		if ( record->fields [ i ].name == whole.part ( dot + 1, whole.size ( ) - dot - 1 ) )
			found = &record->fields [ i ];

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
	target.field = whole;
	target.title = stock::text ( stock::writer ( ).add ( naming_label ( record->name.get ( ) ) ).add ( " " ).add ( naming_label ( found->name.get ( ) ) ).get ( ) );
	target.kind = link ? TARGETING_ENTITY : TARGETING_FILE;
	target.asset = link ? TYPES_ASSET_NONE : found->asset;
	*at.finding = true;
	out.message = stock::text ( stock::writer ( ).add ( "picking " ).add ( link ? "an entity" : targeting_asset_name ( target.asset ) ).add ( " for " ).add ( whole ).get ( ) );

	return true;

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

			if ( !one.valid ( ) || world::scene_of ( *in, one ) != scene || world::scene_key ( *in, one ) == target.entity )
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

		int32_t kind = static_cast < int32_t > ( content::kinds_of ( file ) );

		if ( kind == TYPES_ASSET_NONE || ( target.asset != TYPES_ASSET_NONE && kind != target.asset ) || !stock::contains_folded ( file.get ( ), typed ) )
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

		if ( one.folder || one.name.empty ( ) || one.name [ 0 ] == '.' || one.name.find ( "/." ) >= 0 || one.name.find ( "\\." ) >= 0 )
			continue;

		out.push ( one.name );

		if ( out.count ( ) >= FINDING_FILES_MOST )
			return;

	}

}

void workshop::finding_settings ( const char* query, bool project, stock::list < find_hit >& out ) {

	const char* names [ FINDING_SETTINGS ] = { "Theme", "Interface size", "Frame rate", "Stats", "Check code while typing", "Game name", "Scene", "Code folder", "Controls", "Window size", "Compiler", "Tick rate", "Catch-up", "Speed", "Smooth drawing", "Systems" };
	const char* words [ FINDING_SETTINGS ] = { "dark light colors appearance", "zoom scale ui", "fps cap vsync", "overlay counters", "syntax errors live", "title", "first scene start", "module source", "actions input keys bindings", "resolution width height", "clang lathe cc", "ticks per second hz rate fixed step", "catch up slow frames", "time scale slow motion", "interpolate blend between ticks", "every off rate per system" };

	for ( int32_t i = 0; i < FINDING_SETTINGS && out.count ( ) < FINDING_MOST; i++ ) {

		bool editor = i < FINDING_EDITOR_SETTINGS;
		stock::writer haystack;

		haystack.add ( names [ i ] ).letter ( ' ' ).add ( words [ i ] ).add ( " setting settings" );

		if ( ( !editor && !project ) || !stock::contains_folded ( haystack.get ( ), query ) )
			continue;

		find_hit hit;

		hit.kind = FINDING_ACTION;
		hit.words = stock::text ( names [ i ] );
		hit.detail = stock::text ( editor ? "setting  Editor" : "setting  Project" );
		hit.line = stock::text ( editor ? "settings_show page=editor" : "settings_show page=project" );
		out.push ( hit );

	}

}

void workshop::finding_search ( const action_registry& registry, const action_context& at, const world::world* in, uint32_t scene, const stock::text& root, const stock::list < stock::text >& files, const char* query, stock::list < find_hit >& out ) {

	out.clear ( );

	if ( !query || !query [ 0 ] )
		return;

	for ( const action_definition& one : registry.actions ) {

		if ( out.count ( ) >= FINDING_MOST )
			return;

		stock::writer haystack;
		stock::text why;

		haystack.add ( one.name ).letter ( ' ' ).add ( one.title ).letter ( ' ' ).add ( one.keywords );

		if ( one.name == "finder_open" || !stock::contains_folded ( haystack.get ( ), query ) )
			continue;

		find_hit hit;
		bool open = false;

		for ( const action_argument& argument : one.arguments )
			open = open || ( argument.required && !( argument.kind == argument_kind::ENTITY && argument.name == "id" && !at.selection.empty ( ) ) );

		hit.kind = FINDING_ACTION;
		hit.words = one.title;
		hit.detail = one.shortcut.empty ( ) ? stock::text ( "action" ) : stock::text ( stock::writer ( ).add ( "action  " ).add ( one.shortcut ).get ( ) );
		hit.line = one.name;

		for ( const action_argument& argument : one.arguments )
			if ( argument.required && argument.kind == argument_kind::ENTITY && argument.name == "id" && !at.selection.empty ( ) )
				hit.line = stock::text ( stock::writer ( ).add ( hit.line ).add ( " id=@" ).natural ( at.selection [ 0 ] ).get ( ) );

		hit.asks = open;
		hit.ready = actions_needs_met ( one, at, why );

		if ( open )
			hit.line = stock::text ( stock::writer ( ).add ( hit.line ).letter ( ' ' ).get ( ) );

		out.push ( hit );

	}

	finding_settings ( query, at.game != nullptr, out );

	if ( in ) {

		for ( int32_t index = 0; index < in->entities.slots.count ( ) && out.count ( ) < FINDING_MOST; index++ ) {

			world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || world::scene_of ( *in, one ) != scene )
				continue;

			stock::text title = naming_title ( *in, one );

			if ( !stock::contains_folded ( title.get ( ), query ) )
				continue;

			find_hit hit;

			hit.kind = FINDING_ENTITY;
			hit.words = title;
			hit.id = world::scene_key ( *in, one );
			hit.detail = stock::text ( stock::writer ( ).add ( "entity  @" ).natural ( hit.id ).get ( ) );
			out.push ( hit );

		}

	}

	for ( const stock::text& file : files ) {

		if ( out.count ( ) >= FINDING_MOST )
			return;

		if ( !stock::contains_folded ( file.get ( ), query ) )
			continue;

		find_hit hit;

		hit.kind = FINDING_FILE;
		hit.words = stock::path_name ( file );
		hit.detail = stock::text ( stock::writer ( ).add ( "file  " ).add ( file ).get ( ) );
		hit.path = stock::path_join ( root, file );
		out.push ( hit );

	}

}