#include "graphics/modeling/modeling.h"
#include "graphics/meshes/meshes.h"
#include "models/coarsening/coarsening.h"
#include "models/cores/cores.h"
#include "graphics/baked/dotting/dotting.h"
#include "graphics/baked/showing/showing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/layering/layering.h"
#include "graphics/slices/slices.h"
#include "graphics/splats/laying/laying.h"
#include "graphics/traced/lamping/lamping.h"
#include "graphics/wind/wind.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "films/files/reading/reading.h"
#include "models/lands/shaping/shaping.h"
#include "models/loading/loading.h"
#include "models/outfits/joining/joining.h"
#include "models/picking/picking.h"
#include "models/trees/covering/covering.h"
#include "content/holding/holding.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "graphics/pictures/pictures.h"
#include "graphics/palettes/palettes.h"
#include "graphics/picturing/picturing.h"
#include "stock/strings/writer/writer.h"
#include "gpu/device/device.h"

int32_t graphics::modeling_file ( mesh_drawer& drawer, stock::name path, bool passing ) {

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ ) {

		if ( !( drawer.files [ i ].path == path ) )
			continue;

		drawer.files [ i ].used = drawer.turn;
		drawer.files [ i ].passing = drawer.files [ i ].passing && passing;

		return drawer.files [ i ].failed ? -1 : i;

	}

	int32_t at = drawer.files.count ( ) < MESH_FILES_MOST ? drawer.files.count ( ) : modeling_spare ( drawer );

	if ( path.empty ( ) )
		return -1;

	if ( at < 0 ) {

		notes_limit ( drawer.said, MESH_FILES_MOST, "model files" );

		return -1;

	}

	mesh_model_slot made;
	void* data = nullptr;
	content::held_state held = content::holding_take ( meshes_path ( drawer, stock::text ( path.get ( ) ) ), data, drawer.patient );

	if ( held == content::held_state::WAITING )
		return -1;

	if ( data ) {

		models::model* taken = static_cast < models::model* > ( data );

		made.data = stock::move ( *taken );
		stock::destroy ( taken );

	}

	made.path = path;
	made.used = drawer.turn;
	made.held = held == content::held_state::READY;
	made.passing = passing;
	modeling_fill ( drawer, made );

	if ( at < drawer.files.count ( ) ) {

		modeling_drop ( drawer, drawer.files [ at ] );
		drawer.files [ at ] = stock::move ( made );

	} else {

		drawer.files.push ( stock::move ( made ) );

	}

	return drawer.files [ at ].failed ? -1 : at;

}

void graphics::modeling_follow ( mesh_drawer& drawer ) {

	int64_t changes = content::holding_changes ( );
	bool changed = changes != drawer.held_seen;

	drawer.held_seen = changes;
	drawer.turn++;

	for ( int32_t i = drawer.files.count ( ) - 1; i >= 0; i-- ) {

		mesh_model_slot& one = drawer.files [ i ];

		if ( changed ) {

			stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );
			content::held_state held = content::holding_state ( full );

			if ( held == content::held_state::READY && !one.held && !one.failed )
				content::holding_settle ( full );

			one.spare = held == content::held_state::ABSENT && ( one.held || one.spare );
			one.held = held != content::held_state::ABSENT;

		}

		if ( !( one.spare || ( one.passing && !one.held ) ) || drawer.turn - one.used < HOLDING_IDLE )
			continue;

		modeling_drop ( drawer, one );
		drawer.files.remove ( i );

	}

	for ( int32_t i = drawer.picture_files.count ( ) - 1; i >= 0; i-- ) {

		mesh_picture_slot& one = drawer.picture_files [ i ];

		if ( changed ) {

			stock::text full = meshes_path ( drawer, stock::text ( one.path.get ( ) ) );
			content::held_state held = content::holding_state ( full );

			if ( held == content::held_state::READY && one.uploaded && !one.held )
				content::holding_settle ( full );

			if ( held == content::held_state::ABSENT && one.held )
				one.used = drawer.turn;

			one.spare = held == content::held_state::ABSENT && ( one.held || one.spare );
			one.held = held != content::held_state::ABSENT;

		}

		if ( one.spare && drawer.turn - one.used == HOLDING_IDLE - 1 )
			materials_claim ( drawer );

		if ( !one.spare || drawer.turn - one.used < HOLDING_IDLE )
			continue;

		picturing_drop ( drawer, one.texture );
		drawer.picture_files.remove ( i );

	}

}

void graphics::modeling_fill ( mesh_drawer& drawer, mesh_model_slot& made ) {

	bool water = waters_grid_is ( made.path );

	if ( water )
		waters_grid ( made.data );

	made.failed = made.data.vertices.empty ( ) && !models::model_load ( meshes_path ( drawer, stock::text ( made.path.get ( ) ) ), made.data, made.problem );

	if ( made.failed )
		notes_say ( drawer.said, stock::writer ( ).add ( made.path.get ( ) ).add ( ": " ).add ( made.problem ).take ( ) );

	if ( made.failed )
		return;

	if ( !water ) {

		models::cores_find ( made.data, made.cores );
		models::coarsening_levels ( made.data );

	}

	modeling_make ( drawer, made );

}

void graphics::modeling_make ( mesh_drawer& drawer, mesh_model_slot& made ) {

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( made.data.vertices.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	points.name = "model points";
	indices.size = static_cast < int64_t > ( made.data.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "model indices";
	made.points = gpu::buffer_make ( drawer.on, points );
	made.indices = gpu::buffer_make ( drawer.on, indices );
	made.parts = made.data.parts;
	made.nodes = made.data.nodes;
	made.clips = made.data.clips;
	made.skins = made.data.skins;
	models::boxes_fill ( made.data, made.boxes );
	modeling_flesh ( drawer, made );
	stock::bytes_copy ( made.low, made.data.low, 12 );
	stock::bytes_copy ( made.high, made.data.high, 12 );
	skinning_file_fill ( drawer.skinned, made.skinning, made.data );
	made.failed = !made.points.value || !made.indices.value || ( !made.data.binds.empty ( ) && !made.data.skins.empty ( ) && !made.skinning.skinned );

}

void graphics::modeling_flesh ( mesh_drawer& drawer, mesh_model_slot& made ) {

	int32_t total = models::model_weight_firsts ( made.nodes, made.weight_firsts );
	stock::list < uint8_t > bytes;
	models::flesh flesh;
	stock::text why;

	if ( made.data.binds.empty ( ) || content::mounting_load ( models::flesh_path ( meshes_path ( drawer, stock::text ( made.path.get ( ) ) ) ), bytes ) != os::file_error::NONE )
		return;

	if ( !models::flesh_load ( bytes.data ( ), bytes.count ( ), made.data, flesh, why ) )
		return;

	models::flesh_joints ( flesh, made.nodes, made.flesh_joints );
	models::flesh_morphs ( flesh, made.nodes.count ( ), made.data.morphs );
	made.weight_firsts.push ( total );
	made.flesh = stock::move ( flesh );

}

void graphics::modeling_drop ( mesh_drawer& drawer, mesh_model_slot& one ) {

	if ( one.points.value )
		gpu::buffer_destroy ( drawer.on, one.points );

	if ( one.indices.value )
		gpu::buffer_destroy ( drawer.on, one.indices );

	skinning_file_drop ( drawer.skinned, one.skinning );
	flakes_drop ( drawer, one );
	impostors_drop ( drawer, one.far );

	for ( gpu::texture& picture : one.pictures )
		picturing_drop ( drawer, picture );

}

int32_t graphics::modeling_spare ( const mesh_drawer& drawer ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ )
		if ( drawer.files [ i ].used < drawer.turn && ( models::outfits_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) || models::trees_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) || models::lands_is ( stock::text ( drawer.files [ i ].path.get ( ) ) ) ) && ( found < 0 || drawer.files [ i ].used < drawer.files [ found ].used ) )
			found = i;

	return found;

}

int32_t graphics::modeling_reload ( mesh_drawer& drawer, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = materials_reload ( drawer, wanted ) + lampshades_reload ( drawer, wanted ) + living_reload ( drawer, wanted ) + herding_reload ( drawer, wanted ) + shifting_reload ( drawer, wanted ) + showing_reload ( drawer, wanted ) + stowing_reload ( drawer, wanted );

	for ( int32_t i = drawer.files.count ( ) - 1; i >= 0; i-- ) {

		mesh_model_slot& one = drawer.files [ i ];
		stock::text full = stock::path_normalize ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) );

		if ( !( full == wanted ) && !( models::flesh_path ( full ) == wanted ) && !models::outfits_rests_on ( full, wanted ) && !models::picking_rests_on ( full, wanted ) && !models::trees_rests_on ( full, wanted ) && !models::lands_rests_on ( full, wanted ) )
			continue;

		modeling_drop ( drawer, one );

		if ( one.passing && drawer.turn - one.used > 1 ) {

			drawer.files.remove ( i );
			continue;

		}

		mesh_model_slot fresh;

		fresh.path = one.path;
		fresh.used = one.used;
		fresh.held = one.held;
		fresh.passing = one.passing;
		one = stock::move ( fresh );
		modeling_fill ( drawer, one );
		done++;

	}

	for ( mesh_picture_slot& one : drawer.picture_files ) {

		if ( !( stock::path_normalize ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) ) == wanted ) )
			continue;

		picturing_drop ( drawer, one.texture );
		one.packing = stock::text ( );
		one.kept_width = 0;
		one.live_version = 0;
		one.failed = false;
		one.uploaded = false;
		one.problem = stock::text ( );
		done++;

	}

	for ( material_slot& one : drawer.looks )
		if ( done > 0 && one.finished )
			materials_fill ( drawer, one );

	if ( done > 0 )
		drawer.loads++;

	return done;

}

int32_t graphics::modeling_find ( const mesh_drawer& drawer, stock::name path ) {

	for ( int32_t i = 0; i < drawer.files.count ( ); i++ )
		if ( drawer.files [ i ].path == path )
			return drawer.files [ i ].failed || !drawer.files [ i ].uploaded ? -1 : i;

	return -1;

}

bool graphics::modeling_upload ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( mesh_model_slot& one : drawer.files ) {

		if ( one.failed || one.uploaded )
			continue;

		stock::list < float > points;

		points.resize ( one.data.vertices.count ( ) * MESH_POINT_FLOATS );

		for ( int32_t v = 0; v < one.data.vertices.count ( ); v++ )
			meshes_point_write ( one.data.vertices [ v ], points.data ( ) + static_cast < int64_t > ( v ) * MESH_POINT_FLOATS );

		for ( int32_t p = 0; p < one.data.images.count ( ); p++ ) {

			stock::text packing;

			one.pictures.push ( picturing_make ( drawer, list, one.data.images [ p ], meshes_parts_show ( one.parts, p ), models::material_packing::FINE, packing, drawer.fewer [ 0 ], nullptr, meshes_parts_cut ( one.parts, p ) ) );
			one.packing.push ( stock::move ( packing ) );

		}

		one.uploaded = gpu::upload_to_buffer ( list, one.points, 0, points.data ( ), static_cast < int64_t > ( points.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, one.indices, 0, one.data.indices.data ( ), static_cast < int64_t > ( one.data.indices.count ( ) ) * 4 ) && skinning_file_upload ( drawer.skinned, one.skinning, list, one.data, points );
		one.failed = !one.uploaded;
		one.spread = one.data.vertices.empty ( ) ? RATIONS_WHOLE : rations_spread ( one.data.vertices [ 0 ].position, one.data.vertices [ 0 ].uv, sizeof ( one.data.vertices [ 0 ] ), one.data.indices.data ( ), one.data.indices.count ( ) );
		trims_keep ( drawer, one, points );
		flakes_put ( drawer, list, one );
		impostors_keep ( drawer, one );
		one.data = models::model ( );
		drawer.loads++;
		fine = fine && one.uploaded;

	}

	return fine;

}

bool graphics::modeling_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only, int32_t blend, int32_t& slot ) {

	slot = -1;

	if ( !item.file.empty ( ) && !item.sheet.get ( ) && !meshes_carded ( drawer, item, casters_only ) && ( !casters_only || stays_casts ( drawer, item ) ) && materials_blend ( drawer, item ) == blend )
		slot = modeling_find ( drawer, item.file );

	return slot >= 0;

}

gpu::texture graphics::modeling_picture ( const mesh_model_slot& file, int32_t index, gpu::texture fallback ) {

	return index >= 0 && index < file.pictures.count ( ) && file.pictures [ index ].value ? file.pictures [ index ] : fallback;

}

void graphics::modeling_pose ( const mesh_model_slot& file, const mesh_item& item, stock::list < stock::matrix4 >& deltas ) {

	float time = 0.0f;

	deltas.clear ( );

	if ( !item.pose.empty ( ) && item.pose.count ( ) == file.nodes.count ( ) ) {

		models::model_deltas ( file.nodes, item.pose, deltas );

		return;

	}

	const models::model_clip* clip = modeling_clip ( file, item, time );

	if ( clip )
		models::model_pose ( file.nodes, clip, time, deltas );

}

const models::model_clip* graphics::modeling_clip ( const mesh_model_slot& file, const mesh_item& item, float& time ) {

	const models::model_clip* clip = nullptr;

	time = 0.0f;

	if ( !item.animated || file.nodes.empty ( ) )
		return nullptr;

	for ( int32_t c = 0; !clip && c < file.clips.count ( ); c++ )
		if ( item.clip.empty ( ) || item.clip == file.clips [ c ].name )
			clip = &file.clips [ c ];

	if ( !clip )
		return nullptr;

	time = item.clip_time;

	if ( item.loop && clip->length > 0.0f )
		time = stock::wrap ( time, 0.0f, clip->length );
	else
		time = stock::clamp ( time, 0.0f, clip->length );

	return clip;

}

void graphics::modeling_weights ( const mesh_model_slot& file, const mesh_item& item, stock::list < float >& out ) {

	float time = 0.0f;
	int32_t total = 0;

	const models::model_clip* clip = modeling_clip ( file, item, time );

	for ( const models::model_node& one : file.nodes )
		total += one.weights.count ( );

	if ( !item.weights.empty ( ) && item.weights.count ( ) == total )
		out = item.weights;
	else
		models::model_weights ( file.nodes, clip, time, out );

	if ( file.flesh.regions.empty ( ) )
		return;

	stock::list < stock::transform > locals;
	bool posed = item.pose.count ( ) == file.nodes.count ( );

	if ( !posed )
		models::model_locals ( file.nodes, clip, time, locals );

	models::flesh_weights ( file.flesh, file.flesh_joints, file.nodes, posed ? item.pose : locals, out );

}