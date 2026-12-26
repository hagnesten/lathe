#include "graphics/baked/showing/showing.h"
#include "content/packs/mounting/mounting.h"
#include "gpu/frames/frames.h"
#include "graphics/baked/fitting/fitting.h"
#include "graphics/baked/keeping/keeping.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/shaped/shaped.h"
#include "models/coarsening/coarsening.h"
#include "models/loading/loading.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool graphics::showing_begin ( mesh_drawer& drawer ) {

	gpu::buffer_desc none;

	none.size = 16;
	none.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	none.name = "no baked corners";
	drawer.baked.no_points = gpu::buffer_make ( drawer.on, none );
	drawer.baked.points = drawer.baked.no_points;

	return drawer.baked.no_points.value != 0;

}

void graphics::showing_end ( mesh_drawer& drawer ) {

	for ( shown_bake& one : drawer.baked.files )
		showing_drop ( drawer, one );

	if ( drawer.baked.no_points.value )
		gpu::buffer_destroy ( drawer.on, drawer.baked.no_points );

	drawer.baked = showing_state ( );

}

void graphics::showing_drop ( mesh_drawer& drawer, shown_bake& one ) {

	if ( one.points.value ) {

		meshes_lamp_sets_drop ( drawer );
		gpu::buffer_destroy ( drawer.on, one.points );

	}

	if ( one.picture.value )
		gpu::texture_destroy ( drawer.on, one.picture );

	one.points = gpu::buffer ( );
	one.picture = gpu::texture ( );

}

int32_t graphics::showing_find ( mesh_drawer& drawer, stock::name file ) {

	stock::list < shown_bake >& files = drawer.baked.files;

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		if ( !( files [ i ].file == file ) )
			continue;

		files [ i ].asked = gpu::frame_number ( drawer.on );

		return i;

	}

	if ( file.empty ( ) )
		return SHOWING_NONE;

	if ( files.count ( ) >= SHOWING_FILES_MOST ) {

		notes_limit ( drawer.said, SHOWING_FILES_MOST, "files of baked light" );

		return SHOWING_NONE;

	}

	shown_bake& made = files.push ( shown_bake ( ) );

	made.asked = gpu::frame_number ( drawer.on );
	showing_read ( drawer, file, made );

	return files.count ( ) - 1;

}

void graphics::showing_read ( mesh_drawer& drawer, stock::name file, shown_bake& out ) {

	stock::list < uint8_t > bytes;
	stock::text why ( "it could not be read" );

	out.file = file;
	out.version = ++drawer.baked.versions;
	out.failed = content::mounting_load ( meshes_path ( drawer, stock::text ( file.get ( ) ) ), bytes ) != os::file_error::NONE || !keeping_read ( bytes.data ( ), bytes.count ( ), out.light, why );

	int32_t side = gpu::device_limits ( drawer.on ).texture_2d_most;

	if ( !out.failed && ( out.light.width > side || out.light.height / out.light.pages > side ) ) {

		out.failed = true;
		why = "it is larger than the pictures this graphics card takes";

	}

	if ( !out.failed && ( out.light.corners.count ( ) > SHOWING_CORNERS_MOST || ( !out.light.grids.empty ( ) && out.light.corners.count ( ) * 2ll + out.light.dots.count ( ) > SHOWING_CORNERS_MOST ) ) ) {

		out.failed = true;
		why = "it has too many corners";

	}

	if ( out.failed ) {

		notes_say ( drawer.said, stock::writer ( ).add ( file.get ( ) ).add ( ": " ).add ( why ).take ( ) );
		out.light = kept_light ( );

		return;

	}

	for ( int32_t i = 0; i < out.light.shapes.count ( ); i++ ) {

		out.shapes.push ( stock::name ( stock::writer ( ).add ( file.get ( ) ).add ( "#" ).number ( i ).get ( ) ) );
		out.refused.push ( false );

	}

}

void graphics::showing_take ( mesh_drawer& drawer, stock::name file, mesh_item& item ) {

	int32_t slot = item.baked;

	item.baked = SHOWING_NONE;

	if ( slot < 0 || item.animated || !item.pose.empty ( ) || item.sheet.get ( ) )
		return;

	int32_t at = showing_find ( drawer, file );

	if ( at < 0 || drawer.baked.files [ at ].failed )
		return;

	shown_bake& one = drawer.baked.files [ at ];

	if ( slot >= one.light.items.count ( ) || one.light.items [ slot ].key != item.baked_key )
		return;

	const baked_item& kept = one.light.items [ slot ];
	const baked_shape& shape = one.light.shapes [ kept.shape ];

	if ( !( shape.file == item.file ) || ( item.file.empty ( ) && shape.shape != item.shape ) || !showing_model ( drawer, one, kept.shape ) )
		return;

	item.laid = true;
	item.laid_from = item.file;
	item.own_finish = item.file.empty ( );
	item.file = one.shapes [ kept.shape ];
	item.baked = kept.first;

}

bool graphics::showing_model ( mesh_drawer& drawer, shown_bake& one, int32_t shape ) {

	if ( one.refused [ shape ] )
		return false;

	int32_t at = shaped_slot ( drawer, one.shapes [ shape ] );

	if ( at < 0 )
		return false;

	mesh_model_slot& slot = drawer.files [ at ];
	bool known = slot.shaped && slot.version == one.version;

	slot.asked = gpu::frame_number ( drawer.on );

	if ( known )
		return !slot.failed;

	modeling_drop ( drawer, slot );

	const baked_shape& from = one.light.shapes [ shape ];
	mesh_model_slot fresh;

	fresh.path = one.shapes [ shape ];
	fresh.shaped = true;
	fresh.version = one.version;
	fresh.asked = slot.asked;

	if ( from.file.empty ( ) ) {

		if ( drawer.baked.solids.points.empty ( ) )
			solids_build ( drawer.baked.solids );

		fresh.failed = !fitting_solid ( from, drawer.baked.solids, fresh.data );

	} else {

		fresh.failed = !models::model_load ( meshes_path ( drawer, stock::text ( from.file.get ( ) ) ), fresh.data, fresh.problem ) || !fitting_file ( from, fresh.data );

	}

	slot = stock::move ( fresh );

	if ( slot.failed ) {

		one.refused [ shape ] = true;
		notes_say ( drawer.said, stock::writer ( ).add ( from.file.empty ( ) ? solids_name ( from.shape ) : from.file.get ( ) ).add ( " has changed since its light was baked; bake it again" ).take ( ) );

		return false;

	}

	models::coarsening_levels ( slot.data );
	modeling_make ( drawer, slot );

	return !slot.failed;

}

bool graphics::showing_upload ( mesh_drawer& drawer, gpu::commands list ) {

	for ( shown_bake& one : drawer.baked.files ) {

		if ( one.failed || one.uploaded )
			continue;

		gpu::buffer_desc points;
		gpu::texture_desc picture;

		stock::list < uint32_t > placed;

		one.corners = one.light.corners.count ( );
		placed.reserve ( one.light.corners.count ( ) * 2 + one.light.dots.count ( ) );

		for ( int32_t i = 0; i < one.light.corners.count ( ); i++ ) {

			placed.push ( one.light.corners [ i ] );
			placed.push ( one.light.leaves [ i ] );

		}

		placed.add ( one.light.dots.data ( ), one.light.dots.count ( ) );

		points.size = stock::max < int64_t > ( static_cast < int64_t > ( placed.count ( ) ) * 4, 16 );
		points.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
		points.name = "baked corners";
		picture.kind = gpu::texture_kind::FLAT_ARRAY;
		picture.width = one.light.width;
		picture.height = one.light.height / one.light.pages;
		picture.layers = one.light.pages;
		picture.pixels = gpu::format::RGB9E5_FLOAT;
		picture.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
		picture.name = "baked light";
		one.points = gpu::buffer_make ( drawer.on, points );
		one.picture = gpu::texture_make ( drawer.on, picture );
		one.uploaded = one.points.value && one.picture.value && gpu::upload_to_buffer ( list, one.points, 0, placed.data ( ), static_cast < int64_t > ( placed.count ( ) ) * 4 );

		for ( int32_t i = 0; i < one.light.pages; i++ )
			one.uploaded = one.uploaded && gpu::upload_to_texture ( list, one.picture, 0, i, one.light.texels.data ( ) + static_cast < int64_t > ( picture.width ) * picture.height * 4 * i, static_cast < int64_t > ( picture.width ) * 4 );

		one.failed = !one.uploaded;

		if ( one.failed ) {

			showing_drop ( drawer, one );
			notes_say ( drawer.said, stock::writer ( ).add ( one.file.get ( ) ).add ( ": the baked light could not be sent to the graphics card" ).take ( ) );

			return false;

		}

		one.light.texels = stock::list < uint8_t > ( );
		one.light.corners = stock::list < uint32_t > ( );
		one.light.leaves = stock::list < uint8_t > ( );
		one.light.dots = stock::list < uint32_t > ( );

	}

	return true;

}

void graphics::showing_let_go ( mesh_drawer& drawer ) {

	uint64_t now = gpu::frame_number ( drawer.on );

	for ( int32_t i = drawer.baked.files.count ( ) - 1; i >= 0; i-- ) {

		if ( drawer.baked.files [ i ].asked + SHOWING_IDLE > now )
			continue;

		showing_drop ( drawer, drawer.baked.files [ i ] );
		drawer.baked.files.remove ( i );

	}

}

void graphics::showing_pick ( mesh_drawer& drawer, stock::name file, float strength ) {

	showing_state& state = drawer.baked;

	state.points = state.no_points;
	state.picture = gpu::texture ( );
	state.lamps.clear ( );
	state.grids.clear ( );
	state.corners = 0;
	state.strength = 0.0f;

	for ( const shown_bake& one : state.files ) {

		if ( !( one.file == file ) || !one.uploaded )
			continue;

		state.points = one.points;
		state.picture = one.picture;
		state.lamps = one.light.lamps;
		state.grids = one.light.grids;
		state.corners = one.corners;
		state.strength = strength;

	}

}

bool graphics::showing_holds ( const showing_state& state, uint64_t lamp ) {

	for ( uint64_t one : state.lamps )
		if ( lamp && one == lamp )
			return true;

	return false;

}

bool graphics::showing_rests_on ( const mesh_drawer& drawer, const shown_bake& one, const stock::text& full ) {

	if ( stock::path_normalize ( meshes_path ( drawer, stock::text ( one.file.get ( ) ) ) ) == full )
		return true;

	for ( const baked_shape& shape : one.light.shapes )
		if ( !shape.file.empty ( ) && stock::path_normalize ( meshes_path ( drawer, stock::text ( shape.file.get ( ) ) ) ) == full )
			return true;

	return false;

}

int32_t graphics::showing_reload ( mesh_drawer& drawer, const stock::text& full ) {

	int32_t done = 0;

	for ( int32_t i = drawer.baked.files.count ( ) - 1; i >= 0; i-- ) {

		if ( !showing_rests_on ( drawer, drawer.baked.files [ i ], full ) )
			continue;

		showing_drop ( drawer, drawer.baked.files [ i ] );
		drawer.baked.files.remove ( i );
		done++;

	}

	if ( done > 0 ) {

		drawer.baked.points = drawer.baked.no_points;
		drawer.baked.picture = gpu::texture ( );
		drawer.baked.grids.clear ( );
		drawer.baked.strength = 0.0f;

	}

	return done;

}