#include "graphics/trims/trims.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::trims_fits ( const models::model& data ) {

	if ( data.vertices.empty ( ) || !data.flakes.empty ( ) || !data.binds.empty ( ) || !data.skins.empty ( ) || !data.morphs.empty ( ) || !data.sways.empty ( ) )
		return false;

	for ( const models::model_part& part : data.parts )
		if ( part.level_count > 0 )
			return true;

	return false;

}

void graphics::trims_keep ( const mesh_drawer& drawer, mesh_model_slot& one, stock::list < float >& points ) {

	trim_file& trim = one.trim;

	trim.whole = static_cast < int64_t > ( one.data.vertices.count ( ) ) * SOLIDS_POINT_BYTES + static_cast < int64_t > ( one.data.indices.count ( ) ) * 4;
	trim.bytes = trim.whole;

	trim.late = drawer.rules.models <= 0 && trims_fits ( one.data );

	if ( drawer.rules.models <= 0 || !trims_fits ( one.data ) )
		return;

	trim.points = stock::move ( points );
	trim.indices = stock::move ( one.data.indices );
	trim.parts = one.parts;
	trim.kept = true;

}

void graphics::trims_again ( mesh_drawer& drawer ) {

	int64_t whole = 0;

	for ( const mesh_model_slot& one : drawer.files )
		whole += one.uploaded ? one.trim.whole : 0;

	if ( drawer.rules.models <= 0 || whole <= static_cast < int64_t > ( drawer.rules.models ) * RATIONS_MEGABYTE )
		return;

	for ( mesh_model_slot& one : drawer.files ) {

		if ( !one.trim.late || !one.uploaded || one.passing )
			continue;

		one.trim.late = false;
		modeling_reload ( drawer, meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) );

		return;

	}

}

void graphics::trims_begin ( mesh_drawer& drawer ) {

	for ( mesh_model_slot& one : drawer.files ) {

		one.trim.wants = one.trim.picked;
		one.trim.picked = MODEL_LEVELS_MOST;

	}

}

void graphics::trims_note ( mesh_drawer& drawer, int32_t slot, int32_t level ) {

	trim_file& trim = drawer.files [ slot ].trim;

	trim.picked = stock::min ( trim.picked, level );

}

bool graphics::trims_plain ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( item.animated || item.laid || item.liquid || item.baked >= 0 || item.sheet.get ( ) || !item.pose.empty ( ) || !item.weights.empty ( ) || !item.clip.empty ( ) || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE )
		return false;

	return !look || ( look->shift < 0 && look->sway + look->flutter <= 0.0f );

}

float graphics::trims_allowed ( const detail_view& view, const float* eye, const float* model, const float* low, const float* high ) {

	float most = 0.0f;
	float reach = 0.0f;
	float apart = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		float middle = model [ 12 + c ] - eye [ c ];
		float wide = 0.0f;

		for ( int32_t a = 0; a < 3; a++ ) {

			middle += model [ a * 4 + c ] * ( low [ a ] + high [ a ] ) * 0.5f;
			wide += model [ c * 4 + a ] * model [ c * 4 + a ];

		}

		apart += middle * middle;
		most = stock::max ( most, wide );
		reach += wide * ( high [ c ] - low [ c ] ) * ( high [ c ] - low [ c ] ) * 0.25f;

	}

	float deep = view.deeper > 0.0f ? stock::max ( stock::sqrt ( apart ) - stock::sqrt ( reach ), 0.0f ) * view.deeper : view.deep [ 3 ];

	return most > 0.0f ? deep * view.allowed / stock::sqrt ( most ) : 0.0f;

}

void graphics::trims_view ( mesh_drawer& drawer, const detail_view& view, const float* eye, const mesh_item* items, int32_t count ) {

	if ( drawer.rules.models <= 0 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t slot = items [ i ].file.empty ( ) ? -1 : modeling_find ( drawer, items [ i ].file );

		if ( slot < 0 || !drawer.files [ slot ].trim.kept )
			continue;

		trim_file& trim = drawer.files [ slot ].trim;
		float allowed = trims_plain ( drawer, items [ i ] ) ? trims_allowed ( view, eye, items [ i ].model, drawer.files [ slot ].low, drawer.files [ slot ].high ) : 0.0f;

		for ( const models::model_part& part : trim.parts ) {

			detail_pick picks [ 2 ];
			int32_t picked = details_pick ( part, allowed, view.fade, picks );

			if ( part.level_count > 0 )
				trim.wants = stock::min ( trim.wants, picks [ picked - 1 ].level );

		}

	}

}

void graphics::trims_make ( const trim_file& from, int32_t cut, trim_cut& out ) {

	stock::list < int32_t > places;

	places.fill ( from.points.count ( ) / MESH_POINT_FLOATS, -1 );
	out.points.clear ( );
	out.indices.clear ( );
	out.parts = from.parts;

	for ( models::model_part& part : out.parts ) {

		int32_t first = stock::min ( cut, part.level_count );

		for ( int32_t level = first; level <= part.level_count; level++ ) {

			int32_t& start = level > 0 ? part.levels [ level - 1 ].first_index : part.first_index;
			int32_t count = level > 0 ? part.levels [ level - 1 ].index_count : part.index_count;
			int32_t at = out.indices.count ( );

			for ( int32_t i = start; i < start + count; i++ ) {

				int32_t point = static_cast < int32_t > ( from.indices [ i ] );

				if ( places [ point ] < 0 ) {

					places [ point ] = out.points.count ( ) / MESH_POINT_FLOATS;
					out.points.add ( from.points.data ( ) + static_cast < int64_t > ( point ) * MESH_POINT_FLOATS, MESH_POINT_FLOATS );

				}

				out.indices.push ( static_cast < uint32_t > ( places [ point ] ) );

			}

			start = at;

		}

		for ( int32_t level = 0; level < first; level++ ) {

			int32_t& start = level > 0 ? part.levels [ level - 1 ].first_index : part.first_index;
			int32_t& count = level > 0 ? part.levels [ level - 1 ].index_count : part.index_count;

			start = part.levels [ first - 1 ].first_index;
			count = part.levels [ first - 1 ].index_count;

		}

	}

}

bool graphics::trims_send ( mesh_drawer& drawer, gpu::commands list, mesh_model_slot& one, int32_t cut ) {

	trim_file& trim = one.trim;
	trim_cut made;
	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	if ( cut > 0 )
		trims_make ( trim, cut, made );

	const stock::list < float >& points_from = cut > 0 ? made.points : trim.points;
	const stock::list < uint32_t >& indices_from = cut > 0 ? made.indices : trim.indices;

	points.size = static_cast < int64_t > ( points_from.count ( ) ) * 4;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	points.name = "model points";
	indices.size = static_cast < int64_t > ( indices_from.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "model indices";

	gpu::buffer points_made = gpu::buffer_make ( drawer.on, points );
	gpu::buffer indices_made = gpu::buffer_make ( drawer.on, indices );

	if ( !points_made.value || !indices_made.value || !gpu::upload_to_buffer ( list, points_made, 0, points_from.data ( ), points.size ) || !gpu::upload_to_buffer ( list, indices_made, 0, indices_from.data ( ), indices.size ) ) {

		gpu::buffer_destroy ( drawer.on, points_made );
		gpu::buffer_destroy ( drawer.on, indices_made );

		return false;

	}

	gpu::buffer_destroy ( drawer.on, one.points );
	gpu::buffer_destroy ( drawer.on, one.indices );
	one.points = points_made;
	one.indices = indices_made;
	one.parts = cut > 0 ? made.parts : trim.parts;
	trim.bytes = points.size + indices.size;
	trim.cut = cut;
	trim.calm = 0;

	return true;

}

bool graphics::trims_run ( mesh_drawer& drawer, gpu::commands list ) {

	int64_t whole = 0;
	int64_t bytes = 0;
	int32_t sent = 0;
	bool fine = true;

	for ( const mesh_model_slot& one : drawer.files )
		whole += one.uploaded ? one.trim.whole : 0;

	bool over = drawer.rules.models > 0 && whole > static_cast < int64_t > ( drawer.rules.models ) * RATIONS_MEGABYTE;

	for ( mesh_model_slot& one : drawer.files ) {

		trim_file& trim = one.trim;

		if ( !one.uploaded )
			continue;

		if ( trim.kept ) {

			int32_t cut = over ? stock::max ( trim.wants - TRIMS_SPARE, 0 ) : 0;

			trim.calm = cut > trim.cut ? trim.calm + 1 : 0;

			if ( cut < trim.cut )
				fine = trims_send ( drawer, list, one, cut ) && fine;
			else if ( ( trim.calm >= TRIMS_CALM || ( drawer.patient && cut > trim.cut ) ) && sent++ < TRIMS_A_FRAME )
				fine = trims_send ( drawer, list, one, cut ) && fine;

		}

		bytes += trim.bytes;

	}

	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::MODELS ) ] = drawer.rules.models > 0 ? whole : 0;
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::MODELS_LEFT ) ] = drawer.rules.models > 0 ? whole - bytes : 0;

	return fine;

}