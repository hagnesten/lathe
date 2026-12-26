#include "models/fbx/reading/reading.h"
#include "models/weaving/weaving.h"
#include "models/fbx/ascii/ascii.h"
#include "models/fbx/attributes/attributes.h"
#include "models/fbx/binary/binary.h"
#include "models/fbx/geometry/geometry.h"
#include "models/fbx/hiding/hiding.h"
#include "models/fbx/materials/materials.h"
#include "models/fbx/motion/motion.h"
#include "models/fbx/nodes/nodes.h"
#include "models/fbx/older/older.h"
#include "models/fbx/surfaces/surfaces.h"
#include "content/packs/mounting/mounting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_bytes ( const stock::text& path, stock::list < uint8_t >& out ) {

	int64_t size = 0;

	out.clear ( );

	return content::mounting_size ( path, size ) == os::file_error::NONE && size >= 0 && size <= FBX_FILE_MOST && content::mounting_load ( path, out ) == os::file_error::NONE;

}

bool models::fbx_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !fbx_bytes ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return fbx_read ( bytes.data ( ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

bool models::fbx_parse ( const uint8_t* bytes, int64_t size, fbx_document& out, stock::text& why ) {

	fbx_document_start ( out );

	if ( !bytes || size <= 0 || size > FBX_FILE_MOST ) {

		why = stock::text ( size > FBX_FILE_MOST ? "the file is larger than Lathe reads" : "the file is empty" );

		return false;

	}

	if ( size < FBX_BINARY_HEAD && size >= 18 && stock::bytes_equal ( bytes, "Kaydara FBX Binary", 18 ) ) {

		why = stock::text ( "the binary FBX header is cut short" );

		return false;

	}

	bool fine = fbx_binary_is ( bytes, size ) ? fbx_binary_read ( bytes, size, out, why ) : fbx_ascii_read ( reinterpret_cast < const char* > ( bytes ), size, out, why );

	return fine && ( out.version >= FBX_VERSION_NUMBERED || fbx_renew ( out, why ) );

}

bool models::fbx_within ( const model& made ) {

	for ( const model_vertex& one : made.vertices )
		for ( int32_t k = 0; k < 3; k++ )
			if ( !stock::is_finite ( one.position [ k ] ) || !stock::is_finite ( one.normal [ k ] ) )
				return false;

	for ( const model_node& one : made.nodes )
		for ( const stock::vector4& column : one.rest_world.columns )
			if ( !stock::is_finite ( column.x ) || !stock::is_finite ( column.y ) || !stock::is_finite ( column.z ) )
				return false;

	return true;

}

bool models::fbx_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	fbx_file file;

	out = model ( );
	file.folder = folder;

	if ( !fbx_parse ( bytes, size, file.document, why ) || !fbx_objects_read ( file, why ) || !fbx_surfaces ( file, out, why ) || !fbx_nodes ( file, out, why ) || !fbx_hide ( file, out, why ) || !fbx_meshes ( file, out, why ) || !fbx_clips ( file, out, why ) ) {

		out = model ( );

		return false;

	}

	fbx_attributes ( file, out );

	if ( out.indices.empty ( ) ) {

		bool hides = false;

		for ( uint8_t one : file.hidden )
			hides = hides || one != 0;

		why = !out.remark.empty ( ) ? out.remark : stock::text ( hides ? "the file has no meshes with faces that it does not hide" : "the file has no meshes with faces" );
		out = model ( );

		return false;

	}

	if ( !fbx_within ( out ) ) {

		why = stock::text ( "it places a point or a node farther away than Lathe can count" );
		out = model ( );

		return false;

	}

	if ( !model_valid ( out, why ) ) {

		out = model ( );

		return false;

	}

	if ( !out.binds.empty ( ) ) {

		while ( out.binds.count ( ) < out.vertices.count ( ) )
			out.binds.push ( model_bind ( ) );

		model_skin_rest ( out );

	}

	weaving_prune ( out );
	model_bounds ( out );

	return true;

}

void models::fbx_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	fbx_file file;
	stock::text why;

	out.clear ( );

	if ( !fbx_bytes ( path, bytes ) || !fbx_parse ( bytes.data ( ), bytes.count ( ), file.document, why ) || !fbx_objects_read ( file, why ) )
		return;

	file.folder = stock::path_parent ( path );

	for ( int32_t t = 0; t < file.objects.count ( ); t++ ) {

		if ( file.objects [ t ].kind != fbx_class::TEXTURE )
			continue;

		int32_t video = fbx_down ( file, t, fbx_class::VIDEO );
		stock::list < uint8_t > held;
		stock::text relative;
		stock::text place;

		if ( video >= 0 && fbx_embedded ( file, video, held ) )
			continue;

		if ( fbx_texture_place ( file, t, true, relative, place ) && out.find ( relative ) < 0 )
			out.push ( relative );

	}

}