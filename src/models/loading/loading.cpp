#include "models/loading/loading.h"
#include "models/fbx/reading/reading.h"
#include "models/gltf/gltf.h"
#include "models/obj/obj.h"
#include "tools/profiler/marks/marks.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::loading_known ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "gltf" ) || stock::equal_folded ( ending.get ( ), "glb" ) || stock::equal_folded ( ending.get ( ), "obj" ) || stock::equal_folded ( ending.get ( ), "fbx" );

}

bool models::model_load ( const stock::text& path, model& out, stock::text& why ) {

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	stock::text ending = stock::path_extension ( path );

	if ( stock::equal_folded ( ending.get ( ), "obj" ) )
		return obj_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "fbx" ) )
		return fbx_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "gltf" ) || stock::equal_folded ( ending.get ( ), "glb" ) )
		return gltf_load ( path, out, why );

	out = model ( );
	why = stock::text ( stock::writer ( ).add ( "Lathe reads models from .gltf, .glb, .obj and .fbx files, not " ).add ( stock::path_name ( path ) ).get ( ) );

	return false;

}

void models::loading_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	out.clear ( );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "obj" ) )
		obj_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "fbx" ) )
		fbx_side_files ( path, out );

}