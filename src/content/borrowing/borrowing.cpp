#include "content/borrowing/borrowing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/formats/json/json.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const content::borrowed_program content::borrowed_programs [ BORROWING_PROGRAMS ] = {

	{ "blend", "Blender", "blender", "borrowed blender 1", borrowed_way::SCRIPT },
	{ "kiln", "Kiln", "kiln", "borrowed kiln 1", borrowed_way::TALK }

};

const char* const content::borrowing_script =
	"import bpy, os\n"
	"if not bpy.data.filepath: raise SystemExit(3)\n"
	"scene = bpy.context.scene\n"
	"shapes = [ one for one in scene.objects if one.type == 'MESH' and one.modifiers and not one.data.shape_keys and not one.library and not one.override_library ]\n"
	"bends = [ way for one in scene.objects for way in one.modifiers if way.type == 'ARMATURE' and way.show_viewport ]\n"
	"for way in bends: way.show_viewport = False\n"
	"seen = bpy.context.evaluated_depsgraph_get()\n"
	"made = [ ( one, bpy.data.meshes.new_from_object(one.evaluated_get(seen), preserve_all_data_layers=True, depsgraph=seen) ) for one in shapes ]\n"
	"for one, mesh in made:\n"
	"    one.data = mesh\n"
	"    for way in [ way for way in one.modifiers if way.type != 'ARMATURE' ]: one.modifiers.remove(way)\n"
	"for way in bends: way.show_viewport = True\n"
	"bpy.ops.export_scene.gltf(filepath=os.environ['LATHE_BORROWED'], export_format='GLB', use_active_scene=True, use_renderable=True, export_lights=True, export_cameras=True, export_yup=True)\n";

constinit content::borrowing_state content::borrowing_now;

const content::borrowed_program* content::borrowing_of ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	for ( const borrowed_program& one : borrowed_programs )
		if ( stock::equal_folded ( ending.get ( ), one.ending ) )
			return &one;

	return nullptr;

}

void content::borrowing_pick ( const stock::text& program ) {

	os::write_hold hold ( borrowing_now.lock );
	int32_t size = program.size ( ) < BORROWING_PATH ? program.size ( ) : 0;

	stock::bytes_copy ( borrowing_now.picked, program.get ( ), size );
	borrowing_now.picked [ size ] = 0;

}

bool content::borrowing_is ( const borrowed_program& by, const stock::text& program ) {

	stock::text stem = stock::path_stem ( program );

	return stock::equal_folded ( stem.part ( 0, stock::min ( stem.size ( ), stock::length ( by.program ) ) ).get ( ), by.program );

}

bool content::borrowing_find ( const borrowed_program& by, stock::text& out ) {

	{

		os::read_hold hold ( borrowing_now.lock );

		out = stock::text ( borrowing_now.picked );

	}

	if ( !out.empty ( ) && borrowing_is ( by, out ) && os::file_exists ( out ) )
		return true;

	if ( os::spawn_find_program ( stock::text ( by.program ), out ) )
		return true;

	stock::list < os::folder_entry > entries;

	if ( by.way != borrowed_way::SCRIPT || os::folder_list ( stock::text ( BORROWING_INSTALLED ), entries ) != os::file_error::NONE )
		return false;

	os::folder_sort ( entries );

	for ( int32_t i = entries.count ( ) - 1; i >= 0; i-- ) {

		out = stock::path_join ( stock::path_join ( stock::text ( BORROWING_INSTALLED ), entries [ i ].name ), stock::text ( "blender.exe" ) );

		if ( entries [ i ].folder && os::file_exists ( out ) )
			return true;

	}

	return false;

}

void content::borrowing_talk ( const stock::text& path, const stock::text& to, stock::text& out ) {

	const char* const tools [ 2 ] = { "model_project", "model_export_file" };
	stock::writer lines;

	lines.add ( "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2024-11-05\",\"capabilities\":{},\"clientInfo\":{\"name\":\"lathe\",\"version\":\"1\"}}}\n" );

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::json_writer call;

		stock::json_begin_object ( call );
		stock::json_key ( call, "jsonrpc" );
		stock::json_write_text ( call, "2.0" );
		stock::json_key ( call, "id" );
		stock::json_write_integer ( call, i + 2 );
		stock::json_key ( call, "method" );
		stock::json_write_text ( call, "tools/call" );
		stock::json_key ( call, "params" );
		stock::json_begin_object ( call );
		stock::json_key ( call, "name" );
		stock::json_write_text ( call, tools [ i ] );
		stock::json_key ( call, "arguments" );
		stock::json_begin_object ( call );

		if ( i == 0 ) {

			stock::json_key ( call, "op" );
			stock::json_write_text ( call, "open" );

		}

		stock::json_key ( call, "path" );
		stock::json_write_text ( call, i == 0 ? path.get ( ) : to.get ( ) );
		stock::json_end ( call );
		stock::json_end ( call );
		stock::json_end ( call );
		lines.add ( call.out.take ( ) ).letter ( '\n' );

	}

	out = lines.take ( );

}

void content::borrowing_ask ( const borrowed_program& by, const stock::text& path, const stock::text& to, os::spawn_settings& out ) {

	if ( by.way == borrowed_way::TALK ) {

		out.arguments.push ( stock::text ( "--mcp" ) );
		borrowing_talk ( path, to, out.input );

		return;

	}

	const char* const before [ 3 ] = { "--background", "--factory-startup", "--disable-autoexec" };

	for ( const char* one : before )
		out.arguments.push ( stock::text ( one ) );

	out.arguments.push ( path );
	out.arguments.push ( stock::text ( "--python-exit-code" ) );
	out.arguments.push ( stock::text ( "3" ) );
	out.arguments.push ( stock::text ( "--python-expr" ) );
	out.arguments.push ( stock::text ( borrowing_script ) );
	out.environment_mode = os::spawn_environment::ADD;
	out.environment.push ( stock::writer ( ).add ( BORROWING_PLACE "=" ).add ( to ).take ( ) );

}

stock::text content::borrowing_line ( const stock::text& said ) {

	int32_t end = said.size ( );

	while ( end > 0 && static_cast < uint8_t > ( said [ end - 1 ] ) <= ' ' )
		end--;

	int32_t from = end;

	while ( from > 0 && said [ from - 1 ] != '\n' && end - from < BORROWING_SAID )
		from--;

	return said.part ( from, end - from );

}

stock::text content::borrowing_refused ( const stock::text& said ) {

	for ( int32_t from = 0; from < said.size ( ); ) {

		int32_t end = said.find ( "\n", from );
		stock::json_document document;

		if ( end < 0 )
			end = said.size ( );

		bool read = end > from && stock::json_read ( said.get ( ) + from, end - from, document );

		from = end + 1;

		if ( !read )
			continue;

		int32_t result = stock::json_member ( document, 0, "result" );
		int32_t first = stock::json_item ( document, stock::json_member ( document, result, "content" ), 0 );

		if ( stock::json_truth_of ( document, stock::json_member ( document, result, "isError" ), false ) )
			return borrowing_line ( stock::text ( stock::json_text_of ( document, stock::json_member ( document, first, "text" ) ) ) );

	}

	return stock::text ( );

}

bool content::borrowing_run ( const borrowed_program& by, const stock::text& path, const stock::text& to, stock::text& why ) {

	os::spawn_settings settings;
	os::process child;

	if ( !borrowing_find ( by, settings.program ) ) {

		why = stock::writer ( ).add ( by.name ).add ( " reads this file for Lathe and is not found: pick it as Edit models in on the Editor page of the settings, or export the model as .glb" ).take ( );

		return false;

	}

	borrowing_ask ( by, path, to, settings );

	if ( !child.start ( settings ) ) {

		why = stock::writer ( ).add ( settings.program ).add ( " does not start" ).take ( );

		return false;

	}

	if ( !child.wait ( BORROWING_WAIT ) ) {

		child.kill ( );
		why = stock::writer ( ).add ( by.name ).add ( " was still at it after ten minutes" ).take ( );

		return false;

	}

	stock::text said = by.way == borrowed_way::TALK ? borrowing_refused ( child.output_text ( ) ) : stock::text ( );

	if ( child.exit_code ( ) == 0 && said.empty ( ) && os::file_exists ( to ) )
		return true;

	if ( said.empty ( ) )
		said = borrowing_line ( child.error_text ( ) );

	why = stock::writer ( ).add ( by.name ).add ( " cannot turn it into a model" ).add ( said.empty ( ) ? "" : ": " ).add ( said ).take ( );

	return false;

}

bool content::borrowing_turn ( const borrowed_program& by, const stock::text& path, stock::list < uint8_t >& out, stock::text& why ) {

	stock::text held;
	stock::text whole = path;
	stock::text folder;
	int64_t size = 0;

	if ( !stock::path_is_absolute ( path ) && os::folder_current ( folder ) == os::file_error::NONE )
		whole = stock::path_join ( folder, path );

	if ( os::folder_temp_make ( "lathe-borrowed", held ) != os::file_error::NONE ) {

		why = stock::text ( "there is no folder for temporary files" );

		return false;

	}

	stock::text to = stock::path_join ( held, stock::text ( "made.glb" ) );
	bool made = ( borrowing_now.run ? borrowing_now.run : borrowing_run ) ( by, stock::path_normalize ( whole ), to, why );

	if ( made && ( os::file_size ( to, size ) != os::file_error::NONE || size > BORROWING_MOST || os::file_load ( to, out ) != os::file_error::NONE ) ) {

		made = false;
		why = stock::writer ( ).add ( "what " ).add ( by.name ).add ( " made of it cannot be read" ).take ( );

	}

	os::folder_remove_tree ( held );

	return made;

}