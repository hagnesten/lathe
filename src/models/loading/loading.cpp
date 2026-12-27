#include "models/loading/loading.h"
#include "models/alembic/reading/reading.h"
#include "models/collada/reading/reading.h"
#include "models/dxf/drawing/drawing.h"
#include "models/ifc/ifc.h"
#include "models/lands/shaping/shaping.h"
#include "models/iges/iges.h"
#include "models/step/step.h"
#include "models/fbx/reading/reading.h"
#include "models/fitting/fitting.h"
#include "models/flaking/flaking.h"
#include "models/gathering/gathering.h"
#include "models/gltf/gltf.h"
#include "models/obj/obj.h"
#include "models/picking/picking.h"
#include "models/ply/reading/reading.h"
#include "models/stl/stl.h"
#include "models/stored/stored.h"
#include "content/borrowing/borrowing.h"
#include "content/cooking/noting/noting.h"
#include "models/tds/tds.h"
#include "models/usd/reading/reading.h"
#include "content/cooking/serving/serving.h"
#include "content/packs/mounting/mounting.h"
#include "content/teaching/teaching.h"
#include "models/volumes/surfacing/surfacing.h"
#include "models/outfits/joining/joining.h"
#include "models/outfits/wearing/wearing.h"
#include "models/trees/covering/covering.h"
#include "tools/profiler/marks/marks.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::loading_known ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( outfits_bare ( path ) );

	return stock::equal_folded ( ending.get ( ), "gltf" ) || stock::equal_folded ( ending.get ( ), "glb" ) || stock::equal_folded ( ending.get ( ), "obj" ) || stock::equal_folded ( ending.get ( ), "fbx" ) || stock::equal_folded ( ending.get ( ), "dae" ) || stock::equal_folded ( ending.get ( ), "3ds" ) || stock::equal_folded ( ending.get ( ), "dxf" ) || stock::equal_folded ( ending.get ( ), "step" ) || stock::equal_folded ( ending.get ( ), "stp" ) || stock::equal_folded ( ending.get ( ), "ifc" ) || stock::equal_folded ( ending.get ( ), "iges" ) || stock::equal_folded ( ending.get ( ), "igs" ) || stock::equal_folded ( ending.get ( ), "stl" ) || stock::equal_folded ( ending.get ( ), "ply" ) || stock::equal_folded ( ending.get ( ), "abc" ) || stock::equal_folded ( ending.get ( ), "vdb" ) || usd_is ( ending ) || content::borrowing_of ( path ) || outfits_is ( path ) || trees_is ( path ) || lands_is ( path ) || ( content::kinds_built ( ending ) == content::asset_kind::NONE && content::teaching_kind ( ending ) == content::asset_kind::MODEL );

}

bool models::model_load ( const stock::text& path, model& out, stock::text& why ) {

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	stock::list < content::settled_setting > settled;
	int64_t started = os::clock_now ( );

	if ( content::mounting_holds ( path ) ) {

		stock::list < uint8_t > bytes;

		if ( content::mounting_load ( path, bytes ) == os::file_error::NONE && stored_is ( bytes.data ( ), bytes.count ( ) ) )
			return stored_read ( bytes.data ( ), bytes.count ( ), out, why );

	}

	if ( picking_is ( path ) )
		return picking_load ( path, out, why );

	if ( !loading_parse ( path, out, why ) )
		return false;

	bool fitted = content::serving_settled ( path, settled );
	stock::text root;

	if ( fitted ) {

		fitting wanted = fitting_of ( settled );

		fitting_apply ( out, wanted );

		out.far = wanted.far;

		if ( wanted.flakes )
			flaking_ready ( out, path );

	} else {

		for ( model_part& part : out.parts )
			part.faces.clear ( );

	}

	if ( fitted || ( !out.remark.empty ( ) && content::serving_root ( stock::path_normalize ( path ), root ) ) ) {

		content::noted_file note;

		note.path = path;
		note.kind = content::asset_kind::MODEL;
		note.took = os::clock_now ( ) - started;
		note.words = out.remark;
		os::file_size ( path, note.from );
		content::noting_add ( note );

	}

	return true;

}

bool models::loading_taught ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text folder = stock::path_parent ( path );
	model held;

	out = model ( );

	if ( content::mounting_load ( path, bytes, &why ) != os::file_error::NONE ) {

		if ( why.empty ( ) )
			why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	if ( !stored_read ( bytes.data ( ), bytes.count ( ), out, why ) )
		return false;

	for ( model_part& part : out.parts )
		part.image = part.image < 0 ? -1 : gather_image ( folder, out.images [ part.image ].name, held );

	out.images = stock::move ( held.images );

	return true;

}

bool models::loading_parse ( const stock::text& path, model& out, stock::text& why ) {

	stock::text ending = stock::path_extension ( path );

	if ( outfits_is ( path ) )
		return outfits_load ( path, out, why );

	if ( trees_is ( path ) )
		return trees_load ( path, out, why );

	if ( lands_is ( path ) )
		return lands_load ( path, out, why );

	if ( !content::mounting_fits ( path, GATHER_FILE_MOST, "a model", why ) ) {

		out = model ( );

		return false;

	}

	if ( content::kinds_built ( ending ) == content::asset_kind::NONE && content::teaching_kind ( ending ) == content::asset_kind::MODEL )
		return loading_taught ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "obj" ) )
		return obj_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "fbx" ) )
		return fbx_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "dae" ) )
		return collada_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "3ds" ) )
		return tds_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "dxf" ) )
		return dxf_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "step" ) || stock::equal_folded ( ending.get ( ), "stp" ) )
		return step_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "ifc" ) )
		return ifc_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "iges" ) || stock::equal_folded ( ending.get ( ), "igs" ) )
		return iges_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "stl" ) )
		return stl_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "ply" ) )
		return ply_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "abc" ) )
		return alembic_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "vdb" ) )
		return volume_load ( path, out, why );

	if ( usd_is ( ending ) )
		return usd_load ( path, out, why );

	if ( stock::equal_folded ( ending.get ( ), "gltf" ) || stock::equal_folded ( ending.get ( ), "glb" ) || content::borrowing_of ( path ) )
		return gltf_load ( path, out, why );

	out = model ( );
	why = stock::writer ( ).add ( "Lathe reads models from .gltf, .glb, .fbx, .obj, .dae, .3ds, .dxf, .step, .stp, .ifc, .iges, .igs, .stl, .ply, .abc, .vdb, .usd, .usda, .usdc, .usdz, .blend, .kiln, .outfit, .tree and .land files, not " ).add ( stock::path_name ( path ) ).take ( );

	return false;

}

void models::loading_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	out.clear ( );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "gltf" ) || stock::equal_folded ( stock::path_extension ( path ).get ( ), "glb" ) )
		gltf_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "obj" ) )
		obj_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "fbx" ) )
		fbx_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "dae" ) )
		collada_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "3ds" ) )
		tds_side_files ( path, out );

	if ( stock::equal_folded ( stock::path_extension ( path ).get ( ), "ply" ) )
		ply_side_files ( path, out );

	if ( usd_is ( stock::path_extension ( path ) ) )
		usd_side_files ( path, out );

	if ( outfits_is ( path ) )
		outfits_side_files ( path, out );

	if ( trees_is ( path ) )
		trees_side_files ( path, out );

	if ( lands_is ( path ) )
		lands_side_files ( path, out );

}