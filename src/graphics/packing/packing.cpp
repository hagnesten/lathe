#include "graphics/packing/packing.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/paints/paints.h"
#include "graphics/shifting/shifting.h"
#include "models/loading/loading.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "stock/strings/paths/paths.h"

void graphics::packing_add ( pack_crew& crew, const stock::list < uint8_t >& bytes, bool shown, models::material_packing how, stock::list < stock::text >& keys, float cut ) {

	packed_picture kept;
	stock::text key = packs_key ( bytes, shown, how, pack_blocks::PAIRS, cut );

	if ( bytes.empty ( ) || how == models::material_packing::PLAIN || keys.find ( key ) >= 0 )
		return;

	if ( !packs_find ( crew, key, kept ) )
		packs_ask ( crew, key, bytes, shown, how, pack_blocks::PAIRS, cut );

	keys.push ( key );

}

void graphics::packing_picture ( pack_crew& crew, const stock::text& root, const stock::text& path, bool shown, models::material_packing how, stock::list < stock::text >& keys ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !path.empty ( ) && content::mounting_fetch ( stock::path_join ( root, path ), "a picture", DECODING_FILE_MOST, bytes, why ) )
		packing_add ( crew, bytes, shown, how, keys );

}

void graphics::packing_material ( pack_crew& crew, const stock::text& root, const stock::text& path, stock::list < stock::text >& keys ) {

	models::material look;
	stock::list < stock::text > files;
	stock::text why;
	paint_program paint;

	if ( !models::material_load ( root, path, look, files, why ) )
		return;

	for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
		packing_picture ( crew, root, look.pictures [ p ], materials_shows ( p ), look.packing, keys );

	for ( const models::material& layer : look.over )
		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			packing_picture ( crew, root, layer.pictures [ p ], materials_shows ( p ), layer.packing, keys );

	if ( !look.code.empty ( ) || !look.shading.empty ( ) )
		paints_compile ( root, paints_ask ( look ), paint_use::MESH, paint );

	if ( !look.moving.empty ( ) ) {

		paint_program moving;

		shifting_compile ( root, look.moving, moving );
		shifting_add ( moving, paint );

	}

	for ( const paint_picture& one : paint.pictures )
		packing_picture ( crew, root, paints_picture ( look, one ), one.shown, look.packing, keys );

}

void graphics::packing_model ( pack_crew& crew, const stock::text& root, const stock::text& path, stock::list < stock::text >& keys ) {

	models::model read;
	stock::text why;

	if ( !models::model_load ( stock::path_join ( root, path ), read, why ) )
		return;

	for ( int32_t i = 0; i < read.images.count ( ); i++ )
		packing_add ( crew, read.images [ i ].bytes, meshes_parts_show ( read.parts, i ), models::material_packing::FINE, keys, meshes_parts_cut ( read.parts, i ) );

}