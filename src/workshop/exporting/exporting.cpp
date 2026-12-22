#include "workshop/exporting/exporting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "models/glb/glb.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::exporting_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "model_export",
			.title = "Export as glTF",
			.description = "Writes a model of the game as a glTF 2.0 file any other tool can read, the way its import settings make it: its parts, materials and pictures, nodes, skins, morph targets, clips, cameras and lights.",
			.keywords = "gltf glb convert save write model mesh share",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = exporting_model,
			.arguments = {
				{ .name = "path", .tip = "A model in the game's folder, relative to it", .required = true },
				{ .name = "to", .tip = "The .glb or .gltf file to write, relative to the game's folder; none for a new .glb beside the model", .fallback = "" },
				{ .name = "replace", .kind = argument_kind::TRUTH, .tip = "Whether to write over a file that is there", .fallback = "false" }
			}
		}

	};

	actions_rows ( registry, rows );

}

stock::text workshop::exporting_free ( const stock::text& root, const stock::text& from ) {

	stock::text start = stock::path_join ( stock::path_parent ( from ), stock::path_stem ( from ) );

	for ( int32_t i = 1; i < EXPORTING_NAMES_MOST; i++ ) {

		stock::writer name;

		name.add ( start );

		if ( i > 1 )
			name.letter ( ' ' ).number ( i );

		name.add ( ".glb" );

		if ( !os::file_exists ( stock::path_join ( root, name.get ( ) ) ) )
			return name.take ( );

	}

	return stock::text ( );

}

bool workshop::exporting_model ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = browsing_root ( *at.game );
	stock::text named ( given.get ( "to" ) );
	stock::text from;
	stock::text to;
	models::model shape;
	stock::text why;

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), from ) ) {

		out.message = stock::writer ( ).add ( "the model must be a file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( named.empty ( ) )
		to = exporting_free ( root, from );
	else if ( !making_relative ( root, named, to ) ) {

		out.message = stock::writer ( ).add ( "the file to write must be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( to.empty ( ) || to == from || ( os::file_exists ( stock::path_join ( root, to ) ) && !( stock::text ( given.get ( "replace" ) ) == "true" ) ) ) {

		out.message = stock::writer ( ).add ( to.empty ( ) ? from : to ).add ( " is there already; name another file with to=" ).add ( to == from ? "" : ", or pass replace=true" ).take ( );

		return false;

	}

	if ( !models::model_load ( stock::path_join ( root, from ), shape, why ) ) {

		out.message = stock::writer ( ).add ( "the model cannot be read: " ).add ( why ).take ( );

		return false;

	}

	if ( !models::glb_save ( shape, stock::path_join ( root, to ), out.message ) )
		return false;

	out.value = to;
	out.message = stock::writer ( ).add ( "wrote " ).add ( to ).add ( ", " ).number ( shape.vertices.count ( ) ).add ( " points in " ).number ( shape.parts.count ( ) ).add ( shape.parts.count ( ) == 1 ? " part" : " parts" ).take ( );

	return true;

}