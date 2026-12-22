#include "models/usd/reading/reading.h"
#include "models/usd/looks/looks.h"
#include "models/usd/motion/motion.h"
#include "models/usd/shapes/shapes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::usd_is ( const stock::text& ending ) {

	const char* const endings [ 4 ] = { "usd", "usda", "usdc", "usdz" };

	for ( const char* one : endings )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return false;

}

bool models::usd_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return usd_read ( bytes, stock::path_parent ( path ), stock::path_name ( path ), out, why );

}

bool models::usd_read ( stock::list < uint8_t >& bytes, const stock::text& folder, const stock::text& name, model& out, stock::text& why ) {

	usd_scene in;

	out = model ( );
	gather_look ( in.shape, stock::text ( ) );
	in.looks.push ( scene_look ( ) );

	bool fine = stage_open ( in.from, bytes, folder, name, why );

	if ( fine )
		scene_settle ( in );

	for ( int32_t i = 0; fine && i < in.from.prims [ 0 ].children.count ( ); i++ )
		fine = scene_nodes ( in, in.from.prims [ 0 ].children [ i ], -1, 0, out, why );

	for ( int32_t i = 0; fine && i < in.placed.count ( ); i++ )
		fine = shapes_build ( in, scene_placed ( in.placed [ i ] ), out, why );

	if ( fine && motion_clips ( in, out, why ) )
		return gather_finish ( out, why );

	out = model ( );

	return false;

}

void models::usd_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	usd_scene in;
	stock::text why;
	gathering looks;

	out.clear ( );

	if ( !gather_file ( path, bytes ) )
		return;

	stage_open ( in.from, bytes, stock::path_parent ( path ), stock::path_name ( path ), why );
	out = in.from.files;

	for ( int32_t i = 0; i < in.from.prims.count ( ) && !in.from.boxed && looks.looks.count ( ) < GATHER_LOOKS_MOST; i++ ) {

		gathered_look made;
		stock::text uv;

		if ( in.from.prims [ i ].type != "Material" )
			continue;

		looks_read ( in, i, made, uv );
		looks.looks.push ( stock::move ( made ) );

	}

	gather_sides ( looks, stock::path_parent ( path ), out );

}