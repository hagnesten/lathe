#include "animation/skeletal/carrying/carrying.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"

void animation::carrying_files ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	content::asset_kind kind = content::kinds_of ( path );

	if ( kind == content::asset_kind::MODEL )
		carrying_model ( root, path, out );

	if ( kind == content::asset_kind::MACHINE )
		carrying_machine ( root, path, out );

}

void animation::carrying_model ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	stock::text body = shelf_beside ( path, ".body" );
	const stock::text beside [ 2 ] = { shelf_beside ( path, ".motions" ), models::flesh_path ( path ) };
	stock::list < stock::text > borrowed;
	stock::list < uint8_t > bytes;

	for ( const stock::text& one : beside )
		if ( os::file_exists ( stock::path_join ( root, one ) ) )
			carrying_add ( one, out );

	if ( os::file_load ( stock::path_join ( root, body ), bytes ) != os::file_error::NONE )
		return;

	carrying_add ( body, out );
	anatomy_borrows ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), borrowed );

	for ( const stock::text& one : borrowed )
		carrying_add ( one, out );

}

void animation::carrying_machine ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::text why;
	machine made;

	if ( os::file_load ( stock::path_join ( root, path ), bytes ) != os::file_error::NONE || !machines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why ) )
		return;

	carrying_add ( made.from, out );

	for ( const machine_layer& layer : made.layers )
		carrying_add ( layer.from, out );

}

void animation::carrying_add ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::text named = path.empty ( ) ? path : stock::path_normalize ( path );

	if ( !named.empty ( ) && out.find ( named ) < 0 )
		out.push ( named );

}