#include "workshop/swatches/swatches.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/mixing/mixing.h"
#include "workshop/surfacing/surfacing.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::swatches_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "material_gather",
			.title = "Make material from pictures",
			.description = "Makes a material from pictures of one surface that lie together and share a name: wall_color.png, wall_normal.png, wall_rough.png and so on. Given a folder, it makes one for each such group in it.",
			.keywords = "material texture set pbr basecolor albedo normal roughness metallic orm arm scan measured surface",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = swatches_gather,
			.arguments = {
				{ .name = "path", .tip = "One of the pictures, or a folder, in the game's folder", .required = true },
				{ .name = "to", .tip = "Where the material goes, ending .material; beside the pictures with their shared name when left out. Not with a folder" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::swatches_find ( const project& game, const stock::text& path, stock::list < models::swatch_set >& out, stock::text& why ) {

	stock::text whole = browsing_place ( game, path );
	bool folder = os::file_is_folder ( whole );
	stock::text within = folder ? path : stock::path_parent ( path );
	stock::list < os::folder_entry > found;
	stock::list < stock::text > pictures;
	stock::text stem = models::swatches_name ( path ).stem;

	if ( !os::file_exists ( whole ) || os::folder_list ( folder ? whole : stock::path_parent ( whole ), found ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no " ).add ( path ).take ( );

		return false;

	}

	for ( const os::folder_entry& one : found )
		if ( !one.folder && content::kinds_of ( one.name ) == content::asset_kind::PICTURE && ( folder || stock::equal_folded ( models::swatches_name ( one.name ).stem.get ( ), stem.get ( ) ) ) )
			pictures.push ( within.empty ( ) ? one.name : stock::path_join ( within, one.name ) );

	models::swatches_gather ( pictures, out );

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
		if ( !models::swatches_whole ( out [ i ] ) )
			out.remove ( i );

	if ( !out.empty ( ) )
		return true;

	why = stock::writer ( ).add ( folder ? "no pictures in " : "no pictures beside " ).add ( path ).add ( " are named as one surface, such as wall_color.png and wall_normal.png" ).take ( );

	return false;

}

bool workshop::swatches_write ( const project& game, const models::swatch_set& from, const stock::text& to, stock::text& made, stock::text& why ) {

	models::mtlx_look look;
	stock::text first;

	for ( const stock::text& one : from.files )
		if ( first.empty ( ) )
			first = one;

	stock::text folder = stock::path_parent ( first );
	stock::text name = stock::writer ( ).add ( from.stem ).add ( MATERIAL_ENDING ).take ( );

	made = !to.empty ( ) ? to : folder.empty ( ) ? name : stock::path_join ( folder, name );

	if ( !surfacing_named ( made, why ) )
		return false;

	stock::text graph = stock::writer ( ).add ( made.part ( 0, made.size ( ) - stock::length ( MATERIAL_ENDING ) ) ).add ( WIRES_ENDING ).take ( );

	models::swatches_make ( from, look );

	if ( !look.why.empty ( ) ) {

		why = look.why;

		return false;

	}

	bool wired = !look.graph.nodes.empty ( );

	if ( os::file_exists ( browsing_place ( game, made ) ) || ( wired && os::file_exists ( browsing_place ( game, graph ) ) ) ) {

		why = stock::writer ( ).add ( "there is already a " ).add ( os::file_exists ( browsing_place ( game, made ) ) ? made : graph ).take ( );

		return false;

	}

	if ( wired )
		look.made.code = graph;

	os::folder_ready ( stock::path_parent ( browsing_place ( game, made ) ) );

	return ( !wired || mixing_write ( browsing_place ( game, graph ), models::wires_text ( look.graph ), why ) ) && mixing_write ( browsing_place ( game, made ), models::material_text ( look.made ), why );

}

bool workshop::swatches_gather ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < models::swatch_set > sets;
	stock::text path = surfacing_within ( *at.game, given.get ( "path" ) );
	stock::text to = surfacing_within ( *at.game, given.get ( "to" ) );
	stock::text made;
	stock::text first;
	stock::text why;
	int32_t count = 0;

	if ( stock::path_is_absolute ( path ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is outside the game's folder" ).take ( );

		return false;

	}

	if ( !swatches_find ( *at.game, path, sets, out.message ) )
		return false;

	if ( !to.empty ( ) && sets.count ( ) > 1 ) {

		out.message = stock::text ( "a folder gives a material for each surface in it, so to names none of them" );

		return false;

	}

	for ( const models::swatch_set& one : sets ) {

		if ( !swatches_write ( *at.game, one, to, made, why ) ) {

			if ( out.message.empty ( ) )
				out.message = why;

			continue;

		}

		if ( count == 0 )
			first = made;

		count++;

	}

	if ( count == 0 )
		return false;

	out.value = first;

	if ( at.surfacing )
		at.surfacing->path = first;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MATERIAL ) );

	stock::writer said;

	if ( count == 1 && sets.count ( ) == 1 )
		said.add ( "made " ).add ( first ).add ( " from its " ).add ( models::swatches_said ( sets [ 0 ] ) );
	else
		said.add ( "made " ).number ( count ).add ( count == 1 ? " material" : " materials" );

	if ( !out.message.empty ( ) )
		said.add ( "; " ).add ( out.message );

	out.message = said.take ( );

	return true;

}