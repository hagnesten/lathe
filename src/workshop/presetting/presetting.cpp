#include "workshop/presetting/presetting.h"
#include "workshop/shelving/shelving.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::presetting_folder ( const action_context& at ) {

	if ( !at.game || at.game->folder.empty ( ) )
		return stock::text ( );

	return stock::path_join ( at.game->folder, PRESETS_FOLDER );

}

stock::text workshop::presetting_path ( const stock::text& folder, const stock::text& type ) {

	stock::writer safe;

	for ( int32_t i = 0; i < type.size ( ); i++ )
		safe.letter ( type [ i ] == ':' ? '.' : type [ i ] );

	safe.add ( PRESETS_EXTENSION );

	return stock::path_join ( folder, stock::text ( safe.get ( ), safe.size ( ) ) );

}

bool workshop::presetting_parse ( const char* letters, int32_t size, preset_file& out ) {

	int32_t start = 0;
	bool headed = false;

	out = preset_file ( );

	while ( letters && start < size ) {

		int32_t end = start;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		int32_t stop = end > start && letters [ end - 1 ] == '\r' ? end - 1 : end;
		stock::text line ( letters + start, stop - start );

		if ( !headed ) {

			headed = line == "lathe presets 1";

			if ( !headed )
				return false;

		} else if ( line.starts ( "type " ) ) {

			out.type = line.part ( 5, line.size ( ) - 5 );

		} else if ( line.starts ( "preset " ) ) {

			preset_record made;

			made.name = line.part ( 7, line.size ( ) - 7 );
			out.presets.push ( stock::move ( made ) );

		} else if ( line.starts ( "default " ) ) {

			out.fallback = line.part ( 8, line.size ( ) - 8 );

		} else if ( !line.empty ( ) && !out.presets.empty ( ) ) {

			preset_record& last = out.presets.back ( );

			last.lines = stock::text ( stock::writer ( ).add ( last.lines ).add ( line ).letter ( '\n' ).get ( ) );

		}

		start = end + 1;

	}

	return headed && !out.type.empty ( );

}

stock::text workshop::presetting_write ( const preset_file& file ) {

	stock::writer out;

	out.add ( "lathe presets 1\ntype " ).add ( file.type ).letter ( '\n' );

	for ( const preset_record& one : file.presets )
		out.add ( "preset " ).add ( one.name ).letter ( '\n' ).add ( one.lines );

	if ( !file.fallback.empty ( ) )
		out.add ( "default " ).add ( file.fallback ).letter ( '\n' );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::presetting_load ( const stock::text& folder, const stock::text& type, preset_file& out ) {

	stock::list < uint8_t > bytes;

	out = preset_file ( );
	out.type = type;

	if ( folder.empty ( ) || os::file_load ( presetting_path ( folder, type ), bytes ) != os::file_error::NONE )
		return false;

	preset_file read;

	if ( !presetting_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read ) || !( read.type == type ) )
		return false;

	out = stock::move ( read );

	return true;

}

bool workshop::presetting_store ( const stock::text& folder, const preset_file& file, stock::text& why ) {

	stock::text path = presetting_path ( folder, file.type );

	if ( file.presets.empty ( ) ) {

		os::file_remove ( path );

		return true;

	}

	stock::text text = presetting_write ( file );

	os::folder_create ( folder );

	if ( os::file_replace ( path, text.get ( ), text.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

	return false;

}

void workshop::presetting_list ( const stock::text& folder, stock::list < preset_file >& out ) {

	stock::list < os::folder_entry > entries;

	out.clear ( );

	if ( folder.empty ( ) || os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : entries ) {

		stock::list < uint8_t > bytes;
		preset_file read;

		if ( entry.folder || !( stock::path_extension ( entry.name ) == PRESETS_KIND ) || os::file_load ( stock::path_join ( folder, entry.name ), bytes ) != os::file_error::NONE )
			continue;

		if ( presetting_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read ) && !read.presets.empty ( ) )
			out.push ( stock::move ( read ) );

	}

	stock::sort_stable ( out, [ ] ( const preset_file& a, const preset_file& b ) {

		return a.type < b.type;

	} );

}

int32_t workshop::presetting_find ( const preset_file& file, const stock::text& name ) {

	for ( int32_t i = 0; i < file.presets.count ( ); i++ )
		if ( file.presets [ i ].name == name )
			return i;

	return -1;

}

stock::text workshop::presetting_strip ( const stock::text& captured ) {

	stock::writer out;
	int32_t start = 0;

	while ( start < captured.size ( ) ) {

		int32_t end = start;

		while ( end < captured.size ( ) && captured [ end ] != '\n' )
			end++;

		int32_t at = start;

		if ( at < end && captured [ at ] == '@' ) {

			while ( at < end && captured [ at ] != ' ' )
				at++;

			while ( at < end && captured [ at ] == ' ' )
				at++;

		}

		if ( end > at )
			out.add ( captured.part ( at, end - at ) ).letter ( '\n' );

		start = end + 1;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

stock::text workshop::presetting_place ( const stock::text& lines, uint64_t id ) {

	stock::writer out;
	int32_t start = 0;

	while ( start < lines.size ( ) ) {

		int32_t end = start;

		while ( end < lines.size ( ) && lines [ end ] != '\n' )
			end++;

		if ( end > start )
			out.letter ( '@' ).natural ( id ).letter ( ' ' ).add ( lines.part ( start, end - start ) ).letter ( '\n' );

		start = end + 1;

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::presetting_put ( document& doc, uint64_t id, const stock::text& type, const stock::text& lines ) {

	world::entity one = journal_entity ( doc, id );
	int32_t kind = journal_type ( doc, type.get ( ) );

	if ( !one.valid ( ) || kind == TYPES_NONE )
		return journal_fail ( doc, "there is no such entity or component" );

	journal_op op;

	op.id = id;
	op.type = type;
	op.before = journal_capture ( *doc.in, one, kind );
	op.after = presetting_place ( lines, id );

	if ( op.before == op.after )
		return true;

	if ( !journal_apply ( doc, op, true ) )
		return false;

	doc.pending.ops.push ( stock::move ( op ) );

	return true;

}

bool workshop::presetting_apply_default ( action_context& at, uint64_t id, const char* type ) {

	preset_file file;
	stock::text name ( type ? type : "" );

	if ( !at.doc || !presetting_load ( presetting_folder ( at ), name, file ) || file.fallback.empty ( ) )
		return false;

	int32_t found = presetting_find ( file, file.fallback );

	return found >= 0 && presetting_put ( *at.doc, id, name, file.presets [ found ].lines );

}

void workshop::presetting_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument type = actions_argument ( "type", argument_kind::TEXT, "The component the preset is for, such as position or light_3d", true, "" );
	action_argument name = actions_argument ( "name", argument_kind::TEXT, "The preset's name: letters, digits, spaces, dashes and underscores", true, "" );

	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity whose component is kept", true, "" ) );
	made.arguments.push ( type );
	made.arguments.push ( name );
	made.name = stock::text ( "preset_save" );
	made.title = stock::text ( "Save preset" );
	made.description = stock::text ( "Keeps a component's values as a named preset in the project's presets folder, to apply to other entities later; a preset of the same name is replaced." );
	made.keywords = stock::text ( "preset save keep component values template" );
	made.run = presetting_save;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( type );
	made.arguments.push ( name );
	made.arguments.push ( actions_argument ( "ids", argument_kind::TEXT, "The entities, as @id split by spaces or commas; the selection when left out", false, "" ) );
	made.journaled = true;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED;
	made.name = stock::text ( "preset_apply" );
	made.title = stock::text ( "Apply preset" );
	made.description = stock::text ( "Sets a component on entities to a preset's values, adding the component where it is missing, as one step." );
	made.keywords = stock::text ( "preset apply use component values" );
	made.run = presetting_apply;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( type );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The preset added components start from; empty goes back to the component's own defaults", false, "" ) );
	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "preset_default" );
	made.title = stock::text ( "Default preset" );
	made.description = stock::text ( "Makes a preset the one a component starts from when it is added to an entity in this project." );
	made.keywords = stock::text ( "preset default start new component" );
	made.run = presetting_default;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( type );
	made.arguments.push ( name );
	made.name = stock::text ( "preset_delete" );
	made.title = stock::text ( "Delete preset" );
	made.description = stock::text ( "Deletes a preset." );
	made.keywords = stock::text ( "preset delete remove" );
	made.run = presetting_delete;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "type", argument_kind::TEXT, "Only this component's presets; all when left out", false, "" ) );
	made.name = stock::text ( "preset_list" );
	made.title = stock::text ( "List presets" );
	made.description = stock::text ( "Lists the project's presets, one per line as component and name, the default marked with *." );
	made.keywords = stock::text ( "preset list" );
	made.run = presetting_presets;
	actions_register ( registry, made, why );

}

bool workshop::presetting_ready ( action_context& at, const action_values& given, stock::text& type, stock::text& name, bool named, action_result& out ) {

	type = stock::text ( given.get ( "type" ) ? given.get ( "type" ) : "" );
	name = stock::text ( given.get ( "name" ) ? given.get ( "name" ) : "" );

	if ( presetting_folder ( at ).empty ( ) ) {

		out.message = stock::text ( "presets are kept in a project; open one first" );

		return false;

	}

	int32_t kind = at.doc ? journal_type ( *at.doc, type.get ( ) ) : TYPES_NONE;

	if ( kind == TYPES_NONE || at.doc->in->types.types [ kind ].fields.empty ( ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no component named " ).add ( type ).add ( " with fields kept in scenes" ).get ( ) );

		return false;

	}

	return !named || shelving_name_fine ( name, out.message );

}

bool workshop::presetting_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text type;
	stock::text name;

	if ( !presetting_ready ( at, given, type, name, true, out ) )
		return false;

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	int32_t kind = journal_type ( *at.doc, type.get ( ) );

	if ( !one.valid ( ) || !world::world_has ( *at.doc->in, one, kind ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the entity has no " ).add ( type ).get ( ) );

		return false;

	}

	stock::text folder = presetting_folder ( at );
	preset_file file;

	presetting_load ( folder, type, file );

	int32_t found = presetting_find ( file, name );
	preset_record made;

	made.name = name;
	made.lines = presetting_strip ( journal_capture ( *at.doc->in, one, kind ) );

	if ( found >= 0 )
		file.presets [ found ] = stock::move ( made );
	else
		file.presets.push ( stock::move ( made ) );

	if ( !presetting_store ( folder, file, out.message ) )
		return false;

	if ( at.presets )
		at.presets->stale = true;

	out.message = stock::text ( stock::writer ( ).add ( "kept " ).add ( type ).add ( " as preset " ).add ( name ).get ( ) );

	return true;

}

bool workshop::presetting_apply ( action_context& at, const action_values& given, action_result& out ) {

	stock::text type;
	stock::text name;
	stock::list < uint64_t > ids;
	stock::text typed ( given.get ( "ids" ) ? given.get ( "ids" ) : "" );
	int32_t from = 0;

	if ( !presetting_ready ( at, given, type, name, true, out ) )
		return false;

	preset_file file;
	int32_t found = presetting_load ( presetting_folder ( at ), type, file ) ? presetting_find ( file, name ) : -1;

	if ( found < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no " ).add ( type ).add ( " preset named " ).add ( name ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			uint64_t id = actions_id ( typed.part ( from, i - from ).get ( ) );

			if ( id && ids.find ( id ) < 0 )
				ids.push ( id );

		}

		from = i + 1;

	}

	if ( ids.empty ( ) )
		ids = at.selection;

	if ( ids.empty ( ) ) {

		out.message = stock::text ( "select entities first, or name them with ids" );

		return false;

	}

	for ( uint64_t id : ids )
		if ( !presetting_put ( *at.doc, id, type, file.presets [ found ].lines ) )
			return false;

	out.message = stock::text ( stock::writer ( ).add ( "applied preset " ).add ( name ).add ( " to " ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}

bool workshop::presetting_default ( action_context& at, const action_values& given, action_result& out ) {

	stock::text type;
	stock::text name;

	if ( !presetting_ready ( at, given, type, name, false, out ) )
		return false;

	stock::text folder = presetting_folder ( at );
	preset_file file;

	presetting_load ( folder, type, file );

	if ( !name.empty ( ) && presetting_find ( file, name ) < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no " ).add ( type ).add ( " preset named " ).add ( name ).get ( ) );

		return false;

	}

	file.fallback = name;

	if ( !presetting_store ( folder, file, out.message ) )
		return false;

	if ( at.presets )
		at.presets->stale = true;

	out.message = name.empty ( ) ? stock::text ( stock::writer ( ).add ( "new " ).add ( type ).add ( " components start from their own defaults" ).get ( ) ) : stock::text ( stock::writer ( ).add ( "new " ).add ( type ).add ( " components start from preset " ).add ( name ).get ( ) );

	return true;

}

bool workshop::presetting_delete ( action_context& at, const action_values& given, action_result& out ) {

	stock::text type;
	stock::text name;

	if ( !presetting_ready ( at, given, type, name, true, out ) )
		return false;

	stock::text folder = presetting_folder ( at );
	preset_file file;
	int32_t found = presetting_load ( folder, type, file ) ? presetting_find ( file, name ) : -1;

	if ( found < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no " ).add ( type ).add ( " preset named " ).add ( name ).get ( ) );

		return false;

	}

	file.presets.remove ( found );

	if ( file.fallback == name )
		file.fallback = stock::text ( );

	if ( !presetting_store ( folder, file, out.message ) )
		return false;

	if ( at.presets )
		at.presets->stale = true;

	out.message = stock::text ( stock::writer ( ).add ( "deleted preset " ).add ( name ).get ( ) );

	return true;

}

bool workshop::presetting_presets ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < preset_file > files;
	stock::text only ( given.get ( "type" ) ? given.get ( "type" ) : "" );
	stock::writer value;
	int32_t count = 0;

	presetting_list ( presetting_folder ( at ), files );

	for ( const preset_file& file : files ) {

		if ( !only.empty ( ) && !( file.type == only ) )
			continue;

		for ( const preset_record& one : file.presets ) {

			value.add ( count > 0 ? "\n" : "" ).add ( file.type ).letter ( ' ' ).add ( one.name ).add ( file.fallback == one.name ? " *" : "" );
			count++;

		}

	}

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( count ).add ( count == 1 ? " preset" : " presets" ).get ( ) );

	return true;

}