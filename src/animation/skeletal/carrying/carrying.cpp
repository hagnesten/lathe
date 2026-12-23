#include "animation/skeletal/carrying/carrying.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/kinds/kinds.h"
#include "models/outfits/joining/joining.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"

void animation::carrying_files ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	content::asset_kind kind = content::kinds_of ( path );

	if ( kind == content::asset_kind::MODEL )
		carrying_model ( root, models::outfits_bare ( path ), out );

	if ( kind == content::asset_kind::MACHINE )
		carrying_machine ( root, path, out );

}

void animation::carrying_model ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	stock::text body = shelf_beside ( path, ".body" );
	const stock::text beside [ 2 ] = { shelf_beside ( path, ".motions" ), models::flesh_path ( path ) };
	stock::list < stock::text > borrowed;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( models::outfits_is ( path ) )
		carrying_outfit ( root, path, out );

	for ( const stock::text& one : beside )
		if ( os::file_exists ( stock::path_join ( root, one ) ) )
			carrying_add ( one, out );

	if ( !os::file_exists ( stock::path_join ( root, body ) ) )
		return;

	carrying_add ( body, out );

	if ( !content::mounting_fetch ( stock::path_join ( root, body ), "a body file", ANATOMY_FILE_MOST, bytes, why ) )
		return;

	anatomy_borrows ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), borrowed );

	for ( const stock::text& one : borrowed )
		carrying_add ( one, out );

}

void animation::carrying_outfit ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	stock::text folder = stock::path_parent ( path );
	models::outfit of;
	stock::text why;

	if ( !models::outfits_file ( stock::path_join ( root, path ), of, why ) )
		return;

	carrying_add ( stock::path_join ( folder, of.body ), out );

	for ( const models::outfit_slot& slot : of.slots )
		for ( const models::outfit_choice& choice : slot.choices )
			if ( !choice.model.empty ( ) )
				carrying_add ( stock::path_join ( folder, choice.model ), out );

}

void animation::carrying_machine ( const stock::text& root, const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::text why;
	machine made;

	if ( !content::mounting_fetch ( stock::path_join ( root, path ), "a state machine", MACHINES_FILE_MOST, bytes, why ) || !machines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why ) )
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