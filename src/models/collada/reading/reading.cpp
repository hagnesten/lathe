#include "models/collada/reading/reading.h"
#include "models/collada/looks/looks.h"
#include "models/collada/motion/motion.h"
#include "models/collada/scene/scene.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::collada_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return collada_read ( bytes.data ( ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

bool models::collada_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	collada_scene in;
	bool fine = true;

	out = model ( );
	in.file.folder = folder;
	gather_look ( in.shape, stock::text ( ) );
	in.materials.push ( XML_NO_NODE );
	fine = collada_parse ( bytes, size, in.file, why ) && collada_nodes ( in, out, why );

	for ( int32_t i = 0; i < in.instances.count ( ) && fine; i++ )
		fine = collada_instance_build ( in, in.instances [ i ], out, why );

	if ( fine && collada_clips ( in, out, why ) )
		return gather_finish ( out, why );

	out = model ( );

	return false;

}

void models::collada_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	collada_file file;
	gathering looks;
	stock::text why;

	out.clear ( );

	if ( !gather_file ( path, bytes ) || !collada_parse ( bytes.data ( ), bytes.count ( ), file, why ) )
		return;

	for ( int32_t at = 0; at < file.document.nodes.count ( ); at++ ) {

		gathered_look made;

		if ( !collada_is ( file, at, "material" ) || looks.looks.count ( ) >= GATHER_LOOKS_MOST )
			continue;

		collada_look ( file, at, made );
		looks.looks.push ( stock::move ( made ) );

	}

	gather_sides ( looks, stock::path_parent ( path ), out );

}