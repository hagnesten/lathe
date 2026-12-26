#include "workshop/exporting/exporting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/rigging/rigging.h"
#include "models/fbx/writing/writing.h"
#include "models/glb/glb.h"
#include "models/loading/loading.h"
#include "models/thinning/thinning.h"
#include "models/usd/writing/writing.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::exporting_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "model_export",
			.title = "Export a model",
			.description = "Writes a model of the game as a glTF 2.0, FBX or USD file any other tool can read, the way its import settings make it: its parts, materials and pictures, nodes, skins, morph targets, clips, cameras and lights.",
			.keywords = "gltf glb fbx usd usda usdc usdz convert save write model mesh share simplify simpler reduce decimate triangles lod",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = exporting_model,
			.arguments = {
				{ .name = "path", .tip = "A model in the game's folder, relative to it", .required = true },
				{ .name = "to", .tip = "The .glb, .gltf, .fbx, .usda, .usdc or .usdz file to write, relative to the game's folder; none for a new file beside the model", .fallback = "" },
				{ .name = "as", .tip = "The kind of new file to write beside the model: glb, gltf, fbx, usda, usdc or usdz", .fallback = "glb" },
				{ .name = "motion", .tip = "The only motion a USD file is to carry; none for all of them, the first as its timeline", .fallback = "" },
				{ .name = "share", .kind = argument_kind::NUMBER, .tip = "How many of its triangles to keep, from 0.01 to 1, for a simpler copy; the shape, borders, picture places and bones are kept as well as that many can", .fallback = "1", .least = 0.01, .most = 1.0 },
				{ .name = "replace", .kind = argument_kind::TRUTH, .tip = "Whether to write over a file that is there", .fallback = "false" }
			}
		}

	};

	actions_rows ( registry, rows );

}

stock::text workshop::exporting_free ( const stock::text& root, const stock::text& from, const stock::text& kind ) {

	stock::text start = stock::path_join ( stock::path_parent ( from ), stock::path_stem ( from ) );

	for ( int32_t i = 1; i < EXPORTING_NAMES_MOST; i++ ) {

		stock::writer name;

		name.add ( start );

		if ( i > 1 )
			name.letter ( ' ' ).number ( i );

		name.letter ( '.' ).add ( kind );

		if ( !os::file_exists ( stock::path_join ( root, name.get ( ) ) ) )
			return name.take ( );

	}

	return stock::text ( );

}

bool workshop::exporting_model ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = browsing_root ( *at.game );
	stock::text named ( given.get ( "to" ) );
	stock::text kind ( given.get ( "as" ) );
	stock::text from;
	stock::text to;
	models::model shape;
	stock::writer said;
	stock::text why;

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), from ) ) {

		out.message = stock::writer ( ).add ( "the model must be a file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !( kind == "glb" || kind == "gltf" || kind == "fbx" || kind == "usda" || kind == "usdc" || kind == "usdz" ) ) {

		out.message = stock::text ( "a model is written as glb, gltf, fbx, usda, usdc or usdz" );

		return false;

	}

	if ( named.empty ( ) )
		to = exporting_free ( root, from, kind );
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

	int32_t whole = shape.indices.count ( ) / 3;

	if ( models::thinning_apply ( shape, static_cast < float > ( rigging_number ( given, "share", 1.0 ) ) ) )
		for ( models::model_part& part : shape.parts )
			part.faces.clear ( );

	bool fbx = stock::equal_folded ( stock::path_extension ( to ).get ( ), "fbx" );
	bool usd = models::usd_file_of ( to ) != models::usd_file::NONE;
	bool written = usd ? models::usd_save ( shape, stock::path_join ( root, to ), stock::text ( given.get ( "motion" ) ), out.message ) : fbx ? models::fbx_save ( shape, stock::path_join ( root, to ), out.message ) : models::glb_save ( shape, stock::path_join ( root, to ), out.message );

	if ( !written )
		return false;

	out.value = to;
	said.add ( "wrote " ).add ( to ).add ( ", " ).number ( shape.vertices.count ( ) ).add ( " points in " ).number ( shape.parts.count ( ) ).add ( shape.parts.count ( ) == 1 ? " part" : " parts" );

	if ( shape.indices.count ( ) / 3 < whole )
		said.add ( ", with " ).number ( shape.indices.count ( ) / 3 ).add ( " of its " ).number ( whole ).add ( " triangles" );

	if ( usd && shape.clips.count ( ) > 1 && *given.get ( "motion" ) )
		said.add ( "; it holds the motion you named, and " ).number ( shape.clips.count ( ) - 1 ).add ( " of " ).number ( shape.clips.count ( ) ).add ( " are left out" );
	else if ( usd && shape.clips.count ( ) > 1 )
		said.add ( "; it holds all " ).number ( shape.clips.count ( ) ).add ( " motions for bones and shapes, but other nodes move only in the first" );

	out.message = said.take ( );

	return true;

}