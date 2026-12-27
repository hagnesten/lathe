#include "graphics/meshes/meshes.h"
#include "models/coarsening/coarsening.h"
#include "models/cores/cores.h"
#include "graphics/baked/dotting/dotting.h"
#include "graphics/baked/showing/showing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/skies/skies.h"
#include "graphics/reflections/reflections.h"
#include "graphics/panels/panels.h"
#include "graphics/softness/softness.h"
#include "graphics/layering/layering.h"
#include "graphics/lobes/lobes.h"
#include "graphics/slices/slices.h"
#include "graphics/splats/laying/laying.h"
#include "graphics/traced/crowding/crowding.h"
#include "graphics/traced/lamping/lamping.h"
#include "graphics/wind/wind.h"
#include "graphics/facings/facings.h"
#include "graphics/modeling/modeling.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "films/files/reading/reading.h"
#include "models/trees/covering/covering.h"
#include "content/holding/holding.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "graphics/pictures/pictures.h"
#include "graphics/palettes/palettes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shading/shading.h"
#include "stock/strings/writer/writer.h"
#include "gpu/device/device.h"

void graphics::meshes_ring_write ( const mesh_light& light, int32_t ring, float* matrix, float* knobs ) {

	float texel = shadows_ring_span ( light, ring ) * 2.0f / static_cast < float > ( light.ring_size );

	stock::bytes_copy ( matrix, light.shadow_matrices [ ring ], 64 );
	knobs [ 0 ] = texel;
	knobs [ 1 ] = texel / shadows_ring_depth ( light, ring );
	knobs [ 2 ] = shadows_ring_span ( light, ring ) / shadows_ring_reach ( light, ring );
	knobs [ 3 ] = 1.0f / static_cast < float > ( light.ring_size );

}

void graphics::meshes_rings_head ( const mesh_light& light, float* out ) {

	float* sheet = out + ( MESH_LIGHT_RINGS_SHEET - MESH_LIGHT_RINGS_FAR ) * 4;

	for ( int32_t i = 0; i < MESH_LIGHT_RINGS_FLOATS; i++ )
		out [ i ] = 0.0f;

	if ( !light.sun_shadows || !light.shadow_ready )
		return;

	for ( int32_t c = MESH_RINGS_NEAR; c < light.rings; c++ )
		meshes_ring_write ( light, c, out + ( c - MESH_RINGS_NEAR ) * 20, out + ( c - MESH_RINGS_NEAR ) * 20 + 16 );

	sheet [ 0 ] = 1.0f / static_cast < float > ( shadows_across ( light.rings ) );
	sheet [ 1 ] = 1.0f / static_cast < float > ( shadows_down ( light.rings ) );
	sheet [ 2 ] = static_cast < float > ( shadows_across ( light.rings ) );

}

void graphics::meshes_light_head ( const mesh_light& light, float* out ) {

	for ( int32_t i = 0; i < MESH_LIGHT_HEAD_BYTES / 4; i++ )
		out [ i ] = 0.0f;

	out [ MESH_LIGHT_SETUP * 4 + 3 ] = light.lamp_shadows_ready ? 1.0f : 0.0f;
	out [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( light.output );
	out [ MESH_LIGHT_OUTPUT * 4 + 1 ] = light.output_scale;
	out [ MESH_LIGHT_TIME * 4 + 3 ] = light.time;
	out [ MESH_LIGHT_LAYERS * 4 + 3 ] = meshes_layers ( light.sun_layers );

	for ( int32_t i = 0; i < 3; i++ )
		out [ ( MESH_LIGHT_SH + i ) * 4 + 3 ] = static_cast < float > ( light.origin [ i ] );

	for ( int32_t i = 0; i < 4; i++ )
		out [ ( MESH_LIGHT_OUTPUT + 1 ) * 4 + i ] = light.output_axis [ i ];

	if ( light.sky ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			out [ MESH_LIGHT_SKY * 4 + i ] = light.sky_top [ i ];
			out [ ( MESH_LIGHT_SKY + 1 ) * 4 + i ] = light.sky_horizon [ i ];
			out [ ( MESH_LIGHT_SKY + 2 ) * 4 + i ] = light.sky_ground [ i ];

		}

		out [ MESH_LIGHT_SKY * 4 + 3 ] = light.sky_light;
		out [ ( MESH_LIGHT_SKY + 1 ) * 4 + 3 ] = 1.0f;

	}

	if ( !light.sun_shadows || !light.shadow_ready )
		return;

	for ( int32_t c = 0; c < stock::min ( light.rings, MESH_RINGS_NEAR ); c++ )
		meshes_ring_write ( light, c, out + c * 16, out + ( MESH_LIGHT_RING_KNOBS + c ) * 4 );

	out [ MESH_LIGHT_SETUP * 4 + 1 ] = static_cast < float > ( light.rings );
	out [ MESH_LIGHT_SETUP * 4 + 2 ] = 1.0f / stock::max ( light.ring_blend, 0.0001f );

}

bool graphics::meshes_solid_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return ( !casters_only || stays_casts ( drawer, item ) ) && item.file.empty ( ) && !item.sheet.get ( ) && !meshes_apart ( item ) && !meshes_carded ( drawer, item, casters_only ) && item.blend == MESH_BLEND_OPAQUE;

}

int32_t graphics::meshes_instances_write ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only, int32_t* firsts, int32_t* counts, int64_t& offset ) {

	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;

	if ( !into )
		return -1;

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		firsts [ shape ] = written;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( items [ i ].shape ) != shape || !meshes_solid_here ( drawer, items [ i ], casters_only ) )
				continue;

			mesh_instance made = meshes_instance ( items [ i ] );

			made.surface [ 2 ] = 0.0f;
			made.surface [ 3 ] = 0.0f;
			stock::bytes_copy ( into + static_cast < int64_t > ( written++ ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );

		}

		counts [ shape ] = written - firsts [ shape ];

	}

	return written;

}

bool graphics::meshes_draw_solids ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t firsts [ SOLIDS_COUNT ] = { };
	int32_t counts [ SOLIDS_COUNT ] = { };
	int64_t offset = 0;

	if ( count <= 0 )
		return true;

	if ( !casters_only && drawer.eclipse.moving )
		return bodies_draw ( drawer, list, items, true );

	bool fine = meshes_instances_write ( drawer, items, count, casters_only, firsts, counts, offset ) >= 0 && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset );

	for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& range = drawer.solids.ranges [ 0 ] [ shape ];

		if ( counts [ shape ] == 0 )
			continue;

		fine = gpu::draw_indexed ( list, range.index_count, counts [ shape ], range.first_index, 0, firsts [ shape ] );
		drawer.draws++;

	}

	return fine;

}

stock::text graphics::meshes_path ( const mesh_drawer& drawer, const stock::text& given ) {

	stock::text path = pictures_owner_file ( given );

	return stock::path_is_absolute ( path ) || drawer.content_root.empty ( ) ? path : stock::path_join ( drawer.content_root, path );

}

float graphics::meshes_cut ( const mesh_item& of, float cutout ) {

	return of.blend == MESH_BLEND_OPAQUE && cutout <= 0.0f ? MESH_CUT_SOLID : cutout;

}

graphics::mesh_instance graphics::meshes_instance ( const mesh_item& from ) {

	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };
	mesh_instance made;

	stock::bytes_copy ( made.model, from.model, 64 );
	stock::bytes_copy ( made.color, from.color, 16 );
	stock::bytes_copy ( made.glow, from.glow, 12 );
	stock::bytes_copy ( made.own, from.own, 16 );
	made.surface [ 0 ] = from.metal;
	made.surface [ 1 ] = from.rough;
	made.surface [ 2 ] = 1.0f;
	made.surface [ 3 ] = meshes_cut ( from, from.cutout );
	made.lit [ 0 ] = meshes_lit ( from );
	made.lit [ 2 ] = static_cast < float > ( from.baked + 1 );
	made.lit [ 3 ] = from.baked_strength;
	liquids_fill ( from, low, high, made );

	return made;

}

bool graphics::meshes_apart ( const mesh_item& item ) {

	return item.liquid || !item.material.empty ( ) || !item.picture.empty ( );

}

bool graphics::meshes_carded ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return drawer.carding && item.look >= 0 && !casters_only;

}

bool graphics::meshes_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item ) {

	int32_t paint = materials_paint ( drawer, item.material );

	return item.liquid ? liquids_use ( drawer, list, paint, drawer.opaque, liquid_faces::ALL ) : paints_use ( drawer, list, paint, drawer.opaque );

}

bool graphics::meshes_picture_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	return item.file.empty ( ) && !item.sheet.get ( ) && meshes_apart ( item ) && !meshes_carded ( drawer, item, casters_only ) && materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE && ( casters_only ? stays_casts ( drawer, item ) && !reliefs_deep ( drawer, item ) : !reliefs_item ( item ) );

}

bool graphics::meshes_draw_pictures ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only ) {

	int32_t wanted = 0;

	for ( int32_t i = 0; i < count; i++ )
		if ( items [ i ].file.empty ( ) && !items [ i ].sheet.get ( ) && meshes_apart ( items [ i ] ) && !meshes_carded ( drawer, items [ i ], casters_only ) )
			wanted++;

	if ( wanted == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * MESH_INSTANCE_BYTES, offset );
	int32_t written = 0;
	bool fine = into != nullptr && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t i = 0; fine && i < count; i++ ) {

		const mesh_item& one = items [ i ];

		if ( !meshes_picture_here ( drawer, one, casters_only ) )
			continue;

		gpu::bind_set look = meshes_item_set ( drawer, one, casters_only );

		if ( !look.value )
			continue;

		const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( one.shape ) ];
		mesh_instance made = meshes_instance ( one );

		wind_place ( drawer, one, -0.5f, one.shape == solid::PLANE ? -0.5f : 0.5f, made );
		stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );
		fine = ( casters_only ? holes_use ( drawer, list, one.material, hole_kind::MESH ) : meshes_paint ( drawer, list, one ) ) && gpu::bind_set_use ( list, 2, look ) && bodies_draw_one ( drawer, list, casters_only ? -1 : i, 0, range.index_count, range.first_index, 1, drawer.instances.buffer, offset, MESH_INSTANCE_BYTES, written );
		written++;

	}

	return fine;

}

gpu::bind_set graphics::meshes_item_set ( mesh_drawer& drawer, const mesh_item& item, bool casters_only ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( look )
		return materials_set ( drawer, item.material, casters_only );

	gpu::texture picture = item.picture.empty ( ) ? ( item.round ? drawer.dot : drawer.white ) : picturing_found ( drawer, item.picture );

	if ( !picture.value )
		return gpu::bind_set ( );

	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { picture, drawer.flat, drawer.white, item.bright ? picture : drawer.white, drawer.white };

	gpu::sampler filter = picturing_filter ( drawer, item.picture, false, casters_only );

	return casters_only ? shadows_material ( drawer, picture, drawer.plain_values, filter ) : meshes_material_set ( drawer, pictures, drawer.plain_values, filter );

}

void graphics::meshes_part_pictures ( const mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, gpu::texture* out ) {

	out [ 0 ] = modeling_picture ( file, part.image, drawer.white );
	out [ 1 ] = modeling_picture ( file, part.bumps, drawer.flat );
	out [ 2 ] = modeling_picture ( file, part.finish, drawer.white );
	out [ 3 ] = modeling_picture ( file, part.glow_image, drawer.white );
	out [ 4 ] = modeling_picture ( file, part.shade_image, drawer.white );

}

bool graphics::meshes_part_look ( mesh_drawer& drawer, const mesh_model_slot& file, const models::model_part& part, const mesh_item& item, bool casters_only, mesh_part_look& out ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( look ) {

		const float surface [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.0f };

		stock::bytes_copy ( out.color, item.color, 16 );
		stock::bytes_copy ( out.surface, surface, 16 );
		stock::bytes_zero ( out.glow, 16 );
		out.set = materials_set ( drawer, item.material, casters_only );

		return out.set.value != 0;

	}

	const float surface [ 4 ] = { item.own_finish ? item.metal : part.metal, item.own_finish ? item.rough : part.rough, item.own_finish ? 0.0f : part.bumps >= 0 ? part.bump_scale : 1.0f, meshes_cut ( item, part.cutout ) };
	const float glow [ 4 ] = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ], part.shade_image >= 0 ? part.shade_strength : 0.0f };

	out.painted = part.image >= 0;
	out.lamps = part.glow_image >= 0;

	for ( int32_t c = 0; c < 4; c++ )
		out.color [ c ] = item.color [ c ] * part.color [ c ];

	stock::bytes_copy ( out.surface, surface, 16 );
	stock::bytes_copy ( out.glow, glow, 16 );

	if ( casters_only ) {

		out.set = shadows_material ( drawer, part.cutout > 0.0f ? modeling_picture ( file, part.image, drawer.white ) : drawer.white, drawer.plain_values, drawer.slant_filters [ 0 ] );

		return out.set.value != 0;

	}

	gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

	meshes_part_pictures ( drawer, file, part, pictures );
	out.thin = part.thin && !item.liquid && materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE ? meshes_thin ( drawer ) : -1;
	out.set = meshes_material_set ( drawer, pictures, out.thin < 0 ? drawer.plain_values : part.cards ? drawer.card_values : drawer.thin_values, drawer.picture_filter, out.thin );

	return out.set.value != 0;

}

models::material graphics::meshes_thin_look ( ) {

	models::material look;

	for ( float& share : look.through )
		share = MODEL_THIN_THROUGH;

	return look;

}

int32_t graphics::meshes_thin ( mesh_drawer& drawer ) {

	if ( drawer.thin >= 0 )
		return drawer.thin;

	int32_t at = paints_file ( drawer, meshes_thin_look ( ) );

	drawer.thin = at >= 0 && drawer.paints [ at ].pixel.value ? at : -1;

	return drawer.thin;

}

bool graphics::meshes_part_paint ( mesh_drawer& drawer, gpu::commands list, const mesh_item& item, int32_t thin ) {

	return thin >= 0 ? paints_use ( drawer, list, thin, drawer.opaque ) : meshes_paint ( drawer, list, item );

}

bool graphics::meshes_draw_files ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only, int32_t blend ) {

	int32_t slot = -1;

	if ( !casters_only && blend == MESH_BLEND_OPAQUE && drawer.eclipse.moving )
		return bodies_draw ( drawer, list, items, false );

	drawer.repeats.draws.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		if ( modeling_here ( drawer, items [ i ], casters_only, blend, slot ) && !repeats_gather ( drawer, items, i, slot, casters_only ) )
			return false;

	return repeats_draw ( drawer, list, items, casters_only ) && ( !casters_only || drawer.eclipse.flakes.way != flake_way::REST || flakes_draw ( drawer, list, items, drawer.eclipse.flakes.shadow, true ) );

}

bool graphics::meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_line_source, "line_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_line_source, "line_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.line_vertex = shaders_make ( on, vertex_code );
	drawer.line_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.line_layouts ) || !drawer.line_vertex.value || !drawer.line_pixel.value ) {

		drawer.problem = stock::text ( "the line shaders or layouts could not be made" );

		return false;

	}

	desc.vertex = drawer.line_vertex;
	desc.pixel = drawer.line_pixel;
	desc.layout_count = 1;
	desc.layouts [ 0 ] = drawer.line_layouts [ 0 ];
	desc.draw_data_size = 64;
	desc.streams [ 0 ].stride = MESH_LINE_BYTES;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT4, 12 };
	desc.attribute_count = 2;
	desc.shape = gpu::topology::LINES;
	desc.colors [ 0 ] = color;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = false;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "lines";
	drawer.lines.desc = desc;

	return true;

}

bool graphics::meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count ) {

	if ( count <= 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * 2 * MESH_LINE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* at = into + static_cast < int64_t > ( i ) * 2 * MESH_LINE_BYTES;

		stock::bytes_copy ( at, lines [ i ].from, 12 );
		stock::bytes_copy ( at + 12, lines [ i ].color, 16 );
		stock::bytes_copy ( at + MESH_LINE_BYTES, lines [ i ].to, 12 );
		stock::bytes_copy ( at + MESH_LINE_BYTES + 12, lines [ i ].color, 16 );

	}

	drawer.draws++;

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.lines, drawer.samples ) ) && gpu::draw_data ( list, view_projection, 64 ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::draw ( list, count * 2 );

}

void graphics::meshes_point_write ( const models::model_vertex& vertex, float* out ) {

	for ( int32_t a = 0; a < 3; a++ ) {

		out [ a ] = vertex.position [ a ];
		out [ 3 + a ] = vertex.normal [ a ];

	}

	out [ 6 ] = vertex.uv [ 0 ];
	out [ 7 ] = vertex.uv [ 1 ];

	uint16_t tint [ 4 ];

	for ( int32_t a = 0; a < 4; a++ ) {

		out [ 8 + a ] = vertex.tangent [ a ];
		tint [ a ] = stock::half_from_float ( models::model_tint_share ( vertex.tint [ a ] ) );

	}

	stock::bytes_copy ( out + 12, tint, sizeof ( tint ) );

}

uint64_t graphics::meshes_pose_key ( const mesh_item& item ) {

	uint64_t key = 14695981039346656037ull;
	uint8_t flags [ 2 ] = { static_cast < uint8_t > ( item.animated ? 1 : 0 ), static_cast < uint8_t > ( item.loop ? 1 : 0 ) };

	key = skinning_hash ( key, flags, 2 );
	key = skinning_hash ( key, item.clip.get ( ), item.clip.size ( ) );
	key = skinning_hash ( key, &item.clip_time, 4 );
	key = skinning_hash ( key, item.pose.data ( ), static_cast < int64_t > ( item.pose.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::transform ) ) );
	key = skinning_hash ( key, item.weights.data ( ), static_cast < int64_t > ( item.weights.count ( ) ) * 4 );

	return key;

}

bool graphics::meshes_part_drawn ( const mesh_item& item, const models::model_part& part ) {

	for ( const stock::name& material : item.materials )
		if ( material == stock::name ( part.material ) )
			return !item.others;

	return item.materials.empty ( ) || item.others;

}

bool graphics::meshes_item_points ( mesh_drawer& drawer, int32_t slot, const mesh_item& item, bool bound, gpu::buffer& buffer, int64_t& offset ) {

	const mesh_model_slot& file = drawer.files [ slot ];

	buffer = bound ? file.skinning.bound : file.points;
	offset = 0;

	stock::list < float > weights;

	if ( !file.skinning.morphs.empty ( ) )
		modeling_weights ( file, item, weights );

	if ( !file.skinning.morphs.empty ( ) && skinning_weighted ( file.skinning, weights, file.weight_firsts ) ) {

		uint64_t key = skinning_hash ( meshes_pose_key ( item ), weights.data ( ), static_cast < int64_t > ( weights.count ( ) ) * 4 );

		if ( !skinning_points ( drawer.skinned, slot, key, file.skinning, weights, file.weight_firsts, bound, buffer, offset ) )
			return false;

	}

	shifting_find ( drawer, item, bound, buffer, offset );

	return true;

}

bool graphics::meshes_body_unseen ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item, const stock::list < stock::matrix4 >& deltas ) {

	const material_slot* look = materials_find ( drawer, item.material );
	stock::list < stock::matrix4 > joints;
	stock::list < float > weights;
	float middle [ 3 ] = { };
	float radius = 0.0f;

	if ( file.skinning.reaches.empty ( ) || ( look && ( look->shift >= 0 || look->sway + look->flutter > 0.0f ) ) )
		return false;

	if ( !file.skinning.morphs.empty ( ) ) {

		modeling_weights ( file, item, weights );

		if ( skinning_weighted ( file.skinning, weights, file.weight_firsts ) )
			return false;

	}

	skinning_joints ( file.skins, file.nodes, deltas, joints );

	return skinning_ball ( file.skinning.reaches, joints, item.model, middle, radius ) && !batches_seen ( drawer.repeats.cut, middle, radius );

}

float graphics::meshes_skinned_allowed ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );
	bool blows = look && look->sway + look->flutter > 0.0f && file.high [ 1 ] > file.low [ 1 ];

	return blows || shifting_key ( drawer, item ) != 0 ? 0.0f : details_allowed ( drawer.details, item.model, file.low, file.high );

}

bool graphics::meshes_draw_skinned ( mesh_drawer& drawer, gpu::commands list, const float* constants, int32_t constants_size, gpu::bind_set lamps, const mesh_item* items, int32_t count, bool casters_only, int32_t blend ) {

	int32_t wanted = 0;
	int32_t slot = -1;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !modeling_here ( drawer, items [ i ], casters_only, blend, slot ) || !drawer.files [ slot ].skinning.skinned )
			continue;

		for ( const models::model_part& part : drawer.files [ slot ].parts )
			if ( part.skin >= 0 )
				wanted += 2;

	}

	int32_t sides = blend != MESH_BLEND_OPAQUE && count > 0 ? materials_sides ( drawer, items [ 0 ] ) : 0;
	sampled_pipeline& shown = blend == MESH_BLEND_ALPHA ? ( drawer.mixing_open ? drawer.skinned.mixed [ sides ] : drawer.skinned.glass [ sides ] ) : ( blend == MESH_BLEND_ADD ? drawer.skinned.shine [ sides ] : drawer.skinned.mesh );
	gpu::pipeline pipeline = casters_only ? drawer.skinned.shadow : sampling_take ( drawer.on, shown, drawer.samples, drawer.way );

	if ( wanted == 0 || !pipeline.value )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( wanted ) * SKINNING_INSTANCE_BYTES, offset );
	gpu::buffer instances = drawer.instances.buffer;
	int32_t written = 0;
	bool fine = into != nullptr && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, constants, constants_size ) && ( casters_only || gpu::bind_set_use ( list, 1, lamps ) );
	uint32_t joint_set = 0;

	drawer.painting = -1;

	for ( int32_t i = 0; fine && i < count; i++ ) {

		if ( !modeling_here ( drawer, items [ i ], casters_only, blend, slot ) || !drawer.files [ slot ].skinning.skinned )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];
		stock::list < stock::matrix4 > deltas;
		gpu::buffer points;
		int64_t points_at = 0;

		int32_t shown_as = 0;

		modeling_pose ( file, items [ i ], deltas );

		if ( !casters_only && !drawer.eclipse.moving && meshes_body_unseen ( drawer, file, items [ i ], deltas ) ) {

			drawer.repeats.hidden++;

			continue;

		}

		int32_t first = skinning_rows ( drawer.skinned, slot, meshes_pose_key ( items [ i ] ), file.skinning, file.skins, file.nodes, deltas );
		gpu::bind_set joints = skinning_set ( drawer.skinned );

		if ( first < 0 || !joints.value || !meshes_item_points ( drawer, slot, items [ i ], true, points, points_at ) )
			continue;

		int32_t paint = casters_only ? holes_paint ( drawer, items [ i ].material ) : materials_paint ( drawer, items [ i ].material );

		if ( paint != drawer.painting ) {

			fine = casters_only ? holes_use ( drawer, list, items [ i ].material, hole_kind::SKINNED ) : paints_use ( drawer, list, paint, shown );
			joint_set = 0;

		}

		if ( fine && joints.value != joint_set ) {

			fine = gpu::bind_set_use ( list, 3, joints );
			joint_set = joints.value;

		}

		fine = fine && gpu::vertices_set ( list, 0, points, points_at ) && gpu::vertices_set ( list, 1, file.skinning.bones, 0 ) && gpu::vertices_set ( list, 2, instances, offset ) && gpu::indices_set ( list, file.indices, 0, true );

		for ( int32_t p = 0; fine && p < file.parts.count ( ); p++ ) {

			const models::model_part& part = file.parts [ p ];
			mesh_part_look look;

			if ( part.skin < 0 || !meshes_part_drawn ( items [ i ], part ) )
				continue;

			fine = meshes_part_look ( drawer, file, part, items [ i ], casters_only, look );
			mesh_instance placed = meshes_instance ( items [ i ] );

			wind_place ( drawer, items [ i ], file.low [ 1 ], file.high [ 1 ], placed );

			detail_pick picks [ 2 ];
			int32_t picked = details_pick ( part, meshes_skinned_allowed ( drawer, file, items [ i ] ), drawer.details.fade, picks );
			int32_t shaded = look.thin >= 0 ? look.thin : paint;

			if ( !casters_only && shaded != drawer.painting )
				fine = fine && paints_use ( drawer, list, shaded, shown ) && gpu::bind_set_use ( list, 3, joints );

			fine = fine && gpu::bind_set_use ( list, 2, look.set );

			for ( int32_t d = 0; fine && d < picked; d++ ) {

				const float lit [ 2 ] = { meshes_lit ( items [ i ] ), static_cast < float > ( picks [ d ].level * 4 ) + picks [ d ].share };

				skinning_instance ( placed.model, look.color, look.surface, look.glow, items [ i ].own, lit, first, into + static_cast < int64_t > ( written ) * SKINNING_INSTANCE_BYTES );
				fine = bodies_draw_one ( drawer, list, casters_only || blend != MESH_BLEND_OPAQUE ? -1 : i, shown_as++, picks [ d ].index_count, picks [ d ].first_index, 2, instances, offset, SKINNING_INSTANCE_BYTES, written );
				written++;

			}

		}

	}

	return fine;

}

gpu::bind_set graphics::meshes_plain_set ( mesh_drawer& drawer, bool casters_only ) {

	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };

	return casters_only ? shadows_material ( drawer, drawer.white, drawer.plain_values, drawer.slant_filters [ 0 ] ) : meshes_material_set ( drawer, pictures, drawer.plain_values, drawer.picture_filter );

}

gpu::bind_set graphics::meshes_material_set ( mesh_drawer& drawer, const gpu::texture* pictures, gpu::buffer values, gpu::sampler filter, int32_t paint ) {

	const shade::reflection* seen = paint >= 0 ? &drawer.paints [ paint ].program.made.reflect : nullptr;

	for ( const mesh_material_set& one : drawer.materials ) {

		bool same = one.values == values.value && one.filter == filter.value;

		for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ )
			same = same && one.pictures [ p ] == pictures [ p ].value;

		if ( same )
			return one.set;

	}

	gpu::bind_item items [ MESH_MATERIAL_PICTURES + 2 ];
	mesh_material_set made;

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		items [ p ].slot = seen ? shaders_binding ( *seen, stock::writer ( ).add ( "mesh_" ).add ( layering_picture_names [ p ] ).take ( ).get ( ) ) : drawer.material_bindings [ p ];
		items [ p ].picture = gpu::texture_view ( drawer.on, pictures [ p ] );
		made.pictures [ p ] = pictures [ p ].value;

	}

	items [ MESH_MATERIAL_PICTURES ].slot = seen ? shaders_binding ( *seen, "mesh_picture_filter" ) : drawer.picture_filter_binding;
	items [ MESH_MATERIAL_PICTURES ].filter = filter;
	items [ MESH_MATERIAL_PICTURES + 1 ].slot = seen ? shaders_binding ( *seen, "mesh_material" ) : drawer.values_binding;
	items [ MESH_MATERIAL_PICTURES + 1 ].data = values;
	items [ MESH_MATERIAL_PICTURES + 1 ].size = MATERIALS_BUFFER_BYTES;
	made.values = values.value;
	made.filter = filter.value;
	made.set = gpu::bind_set_make ( drawer.on, seen ? drawer.paints [ paint ].layout : drawer.layouts [ 2 ], items, MESH_MATERIAL_PICTURES + 2 );

	if ( made.set.value )
		drawer.materials.push ( made );

	return made.set;

}

bool graphics::meshes_parts_show ( const stock::list < models::model_part >& parts, int32_t image ) {

	for ( const models::model_part& part : parts )
		if ( part.image == image || part.glow_image == image )
			return true;

	return false;

}

float graphics::meshes_parts_cut ( const stock::list < models::model_part >& parts, int32_t image ) {

	for ( const models::model_part& part : parts )
		if ( part.image == image && part.cutout > 0.0f )
			return part.cutout;

	return 0.0f;

}

void graphics::meshes_lamp_sets_drop ( mesh_drawer& drawer ) {

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	drawer.lamp_sets.clear ( );

}

void graphics::meshes_pass_items ( mesh_drawer& drawer, int64_t offset, gpu::texture behind, gpu::bind_item* items ) {

	items [ 0 ].slot = drawer.lamp_binding;
	items [ 0 ].data = drawer.lamp_memory.buffer;
	items [ 0 ].offset = offset;
	items [ 0 ].size = drawer.lamp_size;
	items [ 1 ].slot = drawer.shadow_binding;
	items [ 1 ].picture = gpu::texture_view ( drawer.on, drawer.shadow_color );
	items [ 2 ].slot = drawer.shadow_filter_binding;
	items [ 2 ].filter = drawer.shadow_filter;
	items [ 3 ].slot = drawer.lamp_shadow_binding;
	items [ 3 ].picture = gpu::texture_view ( drawer.on, drawer.shelf.color.value ? drawer.shelf.color : drawer.white );
	items [ 4 ].slot = drawer.sky_binding;
	items [ 4 ].picture = gpu::texture_view ( drawer.on, skies_texture ( drawer ) );
	items [ 5 ].slot = drawer.sky_filter_binding;
	items [ 5 ].filter = drawer.sky_filter;
	items [ 6 ].slot = drawer.sky_rough_binding;
	items [ 6 ].picture = gpu::texture_view ( drawer.on, drawer.overcasts ? drawer.overcast.rough : drawer.airy ? drawer.air.rough : drawer.sky_rough.value ? drawer.sky_rough : drawer.white );
	items [ 7 ].slot = drawer.response_binding;
	items [ 7 ].picture = gpu::texture_view ( drawer.on, drawer.response );
	items [ 8 ].slot = drawer.behind_binding;
	items [ 8 ].picture = gpu::texture_view ( drawer.on, behind.value ? behind : drawer.white );
	items [ 9 ].slot = drawer.lampshade_binding;
	items [ 9 ].picture = gpu::texture_view ( drawer.on, drawer.lampshade_pictures );
	items [ 10 ].slot = drawer.lampshade_filter_binding;
	items [ 10 ].filter = drawer.picture_filter;
	items [ 11 ].slot = drawer.deep_binding;
	items [ 11 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->deep : drawer.white );
	items [ 12 ].slot = drawer.open_binding;
	items [ 12 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->open : drawer.white );
	items [ 13 ].slot = drawer.before_binding;
	items [ 13 ].picture = gpu::texture_view ( drawer.on, drawer.mirror.before ? drawer.mirror.before->light.picture : drawer.white );
	items [ 14 ].slot = drawer.facing_binding;
	items [ 14 ].picture = gpu::texture_view ( drawer.on, drawer.nearby ? drawer.nearby->facing : drawer.white );
	items [ 15 ].slot = drawer.surrounds_binding;
	items [ 15 ].picture = gpu::texture_view ( drawer.on, drawer.surrounds.pictures.value ? drawer.surrounds.pictures : drawer.no_surrounds );
	items [ 16 ].slot = drawer.spread_binding;
	items [ 16 ].picture = gpu::texture_view ( drawer.on, drawer.spread.value ? drawer.spread : drawer.white );
	items [ 17 ].slot = drawer.cloud_binding;
	items [ 17 ].picture = gpu::texture_view ( drawer.on, drawer.cloud_shade.value ? drawer.cloud_shade : drawer.white );
	items [ 18 ].slot = drawer.traced_binding;
	items [ 18 ].picture = gpu::texture_view ( drawer.on, drawer.traced.value ? drawer.traced : drawer.white );
	items [ 19 ].slot = drawer.spilled_binding;
	items [ 19 ].picture = gpu::texture_view ( drawer.on, drawer.spilled.value ? drawer.spilled : drawer.white );
	items [ 20 ].slot = drawer.sunned_binding;
	items [ 20 ].picture = gpu::texture_view ( drawer.on, drawer.sunned.value ? drawer.sunned : drawer.white );
	items [ 21 ].slot = drawer.lamped_binding;
	items [ 21 ].picture = gpu::texture_view ( drawer.on, drawer.lamped.value ? drawer.lamped : drawer.white );
	items [ 22 ].slot = drawer.baked.points_binding;
	items [ 22 ].data = drawer.baked.points;
	items [ 23 ].slot = drawer.baked.picture_binding;
	items [ 23 ].picture = gpu::texture_view ( drawer.on, drawer.baked.picture.value ? drawer.baked.picture : drawer.no_surrounds );
	items [ 24 ].slot = drawer.silvers_binding;
	items [ 24 ].picture = gpu::texture_view ( drawer.on, drawer.silvers && !drawer.silvers->looks.empty ( ) ? drawer.silvers->picture : drawer.no_surrounds );
	items [ 25 ].slot = drawer.sky_even_binding;
	items [ 25 ].picture = gpu::texture_view ( drawer.on, drawer.overcasts ? drawer.overcast.even : drawer.white );
	items [ 26 ].slot = drawer.crowded_binding;
	items [ 26 ].picture = gpu::texture_view ( drawer.on, drawer.crowded.value ? drawer.crowded : drawer.white );

}

gpu::bind_set graphics::meshes_lamp_set ( mesh_drawer& drawer, int64_t offset, gpu::texture behind ) {

	uint32_t buffer = drawer.lamp_memory.buffer.value;
	gpu::texture sky = skies_texture ( drawer );
	gpu::texture beneath = skies_beneath ( drawer );
	gpu::texture deep = drawer.nearby ? drawer.nearby->deep : drawer.white;
	gpu::texture before = drawer.mirror.before ? drawer.mirror.before->light.picture : drawer.white;
	uint32_t silvers = drawer.silvers && !drawer.silvers->looks.empty ( ) ? drawer.silvers->picture.value : 0;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		if ( one.buffer == buffer && one.offset == offset && one.size == drawer.lamp_size && one.sky == sky.value && one.behind == behind.value && one.deep == deep.value && one.before == before.value && one.spread == drawer.spread.value && one.cloud == drawer.cloud_shade.value && one.traced == drawer.traced.value && one.spilled == drawer.spilled.value && one.sunned == drawer.sunned.value && one.lamped == drawer.lamped.value && one.crowded == drawer.crowded.value && one.baked == drawer.baked.points.value && one.silvers == silvers )
			return one.set;

	bool stale = false;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		stale = stale || ( one.buffer != buffer && one.buffer != drawer.lamp_memory.resting.value ) || ( one.sky != beneath.value && one.sky != drawer.overcast.panorama.value );

	if ( stale || drawer.lamp_sets.count ( ) >= MESH_LAMP_SETS_MOST )
		meshes_lamp_sets_drop ( drawer );

	gpu::bind_item items [ MESH_PASS_ITEMS ];
	mesh_lamp_set made;

	meshes_pass_items ( drawer, offset, behind, items );
	made.buffer = buffer;
	made.offset = offset;
	made.size = drawer.lamp_size;
	made.sky = sky.value;
	made.behind = behind.value;
	made.deep = deep.value;
	made.before = before.value;
	made.spread = drawer.spread.value;
	made.cloud = drawer.cloud_shade.value;
	made.traced = drawer.traced.value;
	made.spilled = drawer.spilled.value;
	made.sunned = drawer.sunned.value;
	made.lamped = drawer.lamped.value;
	made.crowded = drawer.crowded.value;
	made.baked = drawer.baked.points.value;
	made.silvers = silvers;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, MESH_PASS_ITEMS );

	if ( made.set.value )
		drawer.lamp_sets.push ( made );

	return made.set;

}

float graphics::meshes_layers ( uint32_t mask ) {

	return static_cast < float > ( mask & MESH_LAYERS_ALL );

}

float graphics::meshes_lit ( const mesh_item& item ) {

	return meshes_layers ( item.layers ) + ( item.material.empty ( ) && item.blend == MESH_BLEND_ADD ? MESH_ITEM_ADDS : 0.0f ) + static_cast < float > ( item.mark ) * MESH_ITEM_MARK;

}

float graphics::meshes_lamp_tiles ( const mesh_lamp& lamp ) {

	return lamp.shadow_first >= 0 ? static_cast < float > ( lamp.shadow_tiles ) : 0.0f;

}

void graphics::meshes_lamp_write ( const mesh_lamp& lamp, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ i ] = lamp.position [ i ];
		out [ 4 + i ] = lamp.color [ i ];
		out [ 8 + i ] = lamp.toward [ i ];
		out [ 16 + i ] = lamp.across [ i ];

	}

	out [ 3 ] = lamp.range > 0.0f ? lamp.range : 0.0001f;
	out [ 7 ] = static_cast < float > ( lamp.kind );
	out [ 11 ] = lamp.outer;
	out [ 12 ] = lamp.kind == MESH_LAMP_PANEL ? lamp.half_high : stock::max ( lamp.inner, lamp.outer + 0.0001f );
	out [ 14 ] = meshes_lamp_tiles ( lamp );
	out [ 15 ] = meshes_layers ( lamp.layers ) + ( lamp.real ? MESH_LAMP_REAL : 0.0f );
	out [ 19 ] = lamp.kind == MESH_LAMP_PANEL ? lamp.half_wide : 0.0f;
	out [ 20 ] = lamp.contact;
	out [ 22 ] = static_cast < float > ( lamp.form );
	out [ 23 ] = lamp.kind != MESH_LAMP_PANEL ? lamp.wide : lamp.form == MESH_LAMP_BALL ? lamp.half_wide : stock::max ( lamp.half_wide, lamp.half_high );

}

void graphics::meshes_source ( stock::writer& into, const char* met ) {

	into.add ( wind_values_source ).add ( palettes_single_source );
	meshes_source_shared ( into, met );

}

void graphics::meshes_source_shared ( stock::writer& into, const char* met ) {

	into.add ( wind_source ).add ( details_source ).add ( panels_shader_source ).add ( paints_surface_source ).add ( paints_plain_source ).add ( layering_plain_source ).add ( lobes_plain_source ).add ( softness_source ).add ( mirrors_source ).add ( fogs_share_source ).add ( fogs_source ).add ( reveals_source ).add ( facings_source ).add ( mixing_source ).add ( mesh_shader_source ).add ( met ).add ( liquids_plain_source );

}

bool graphics::meshes_program_begin ( mesh_drawer& drawer ) {

	shade::result vertex_code;
	shade::result pixel_code;
	stock::writer source;

	meshes_source ( source );

	if ( !shaders_compile ( source.get ( ), "mesh_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "mesh_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };

	drawer.vertex = shaders_make ( drawer.on, vertex_code );
	drawer.pixel = shaders_make ( drawer.on, pixel_code );

	if ( !shaders_layouts ( drawer.on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value ) {

		drawer.problem = stock::text ( "the mesh shaders or layouts could not be made" );

		return false;

	}

	drawer.lamp_binding = shaders_binding ( pixel_code.reflect, "mesh_lamps" );
	drawer.shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow" );
	drawer.shadow_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_shadow_filter" );
	drawer.lamp_shadow_binding = shaders_binding ( pixel_code.reflect, "mesh_lamp_shadow" );
	drawer.sky_binding = shaders_binding ( pixel_code.reflect, "mesh_sky" );
	drawer.sky_rough_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_rough" );
	drawer.response_binding = shaders_binding ( pixel_code.reflect, "mesh_response" );
	drawer.behind_binding = shaders_binding ( pixel_code.reflect, "mesh_behind" );
	drawer.sky_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_filter" );
	drawer.surrounds_binding = shaders_binding ( pixel_code.reflect, "mesh_surrounds" );
	drawer.lampshade_binding = shaders_binding ( pixel_code.reflect, "mesh_lampshades" );
	drawer.lampshade_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_lampshade_filter" );
	drawer.deep_binding = shaders_binding ( pixel_code.reflect, "mesh_deep" );
	drawer.open_binding = shaders_binding ( pixel_code.reflect, "mesh_open" );
	drawer.before_binding = shaders_binding ( pixel_code.reflect, "mesh_before" );
	drawer.facing_binding = shaders_binding ( pixel_code.reflect, "mesh_facing" );
	drawer.spread_binding = shaders_binding ( pixel_code.reflect, "mesh_spread" );
	drawer.cloud_binding = shaders_binding ( pixel_code.reflect, "mesh_cloud_shade" );
	drawer.traced_binding = shaders_binding ( pixel_code.reflect, "mesh_traced" );
	drawer.spilled_binding = shaders_binding ( pixel_code.reflect, "mesh_spilled" );
	drawer.sunned_binding = shaders_binding ( pixel_code.reflect, "mesh_sunned" );
	drawer.lamped_binding = shaders_binding ( pixel_code.reflect, "mesh_lamped" );
	drawer.crowded_binding = shaders_binding ( pixel_code.reflect, "mesh_crowded" );
	drawer.baked.points_binding = shaders_binding ( vertex_code.reflect, "mesh_baked_corners" );
	drawer.baked.picture_binding = shaders_binding ( pixel_code.reflect, "mesh_baked" );
	drawer.silvers_binding = shaders_binding ( pixel_code.reflect, "mesh_silvers" );
	drawer.sky_even_binding = shaders_binding ( pixel_code.reflect, "mesh_sky_even" );
	drawer.material_bindings [ 0 ] = shaders_binding ( pixel_code.reflect, "mesh_picture" );
	drawer.material_bindings [ 1 ] = shaders_binding ( pixel_code.reflect, "mesh_bumps" );
	drawer.material_bindings [ 2 ] = shaders_binding ( pixel_code.reflect, "mesh_finish" );
	drawer.material_bindings [ 3 ] = shaders_binding ( pixel_code.reflect, "mesh_glow" );
	drawer.material_bindings [ 4 ] = shaders_binding ( pixel_code.reflect, "mesh_shade" );
	drawer.picture_filter_binding = shaders_binding ( pixel_code.reflect, "mesh_picture_filter" );
	drawer.values_binding = shaders_binding ( pixel_code.reflect, "mesh_material" );

	return true;

}

void graphics::meshes_looks_begin ( mesh_drawer& drawer, gpu::format color, gpu::format depth ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.layouts [ 2 ] = drawer.layouts [ 2 ];
	desc.draw_data_size = MESH_DRAW_DATA;
	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };

	for ( int32_t i = 0; i < 11; i++ )
		desc.attributes [ 4 + i ] = gpu::vertex_attribute { 4 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attributes [ 15 ] = gpu::vertex_attribute { 15, 0, gpu::vertex_format::HALF4, SOLIDS_POINT_TINT };
	desc.attribute_count = 16;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "meshes";
	drawer.opaque.desc = desc;
	desc.depth_write = false;

	for ( int32_t i = 0; i < 2; i++ ) {

		desc.culling = i == 0 ? gpu::cull::BACK : gpu::cull::NONE;
		desc.blends [ 0 ] = gpu::blend_alpha ( );
		desc.name = "glass";
		drawer.glass [ i ].desc = desc;
		desc.blends [ 0 ] = gpu::blend_shine ( );
		desc.name = "shine";
		drawer.shine [ i ].desc = desc;
		drawer.mixed [ i ].desc = desc;
		mixing_desc ( drawer.mixed [ i ].desc );

	}

}

bool graphics::meshes_pictures_begin ( mesh_drawer& drawer ) {

	gpu::texture_desc blank;
	gpu::sampler_desc smooth;

	blank.width = 1;
	blank.height = 1;
	blank.pixels = gpu::format::RGBA8_UNORM;
	blank.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	blank.name = "mesh white";
	smooth.name = "mesh pictures";
	drawer.white = gpu::texture_make ( drawer.on, blank );
	blank.kind = gpu::texture_kind::FLAT_ARRAY;
	blank.name = "no lampshades";
	drawer.lampshade_pictures = gpu::texture_make ( drawer.on, blank );
	blank.name = "no surrounds";
	drawer.no_surrounds = gpu::texture_make ( drawer.on, blank );
	blank.kind = gpu::texture_kind::FLAT;
	blank.name = "mesh flat";
	drawer.flat = gpu::texture_make ( drawer.on, blank );
	blank.width = MESH_DOT_SIDE;
	blank.height = MESH_DOT_SIDE;
	blank.name = "mesh dot";
	drawer.dot = gpu::texture_make ( drawer.on, blank );
	blank.width = REFLECTIONS_ACROSS;
	blank.height = REFLECTIONS_ROWS + PANELS_ROWS + LOBES_ROWS;
	blank.pixels = gpu::format::RGBA16_FLOAT;
	blank.name = "reflection strengths";
	drawer.response = gpu::texture_make ( drawer.on, blank );
	bool filters = true;
	int32_t levels = gpu::device_features ( drawer.on ).anisotropy ? MESH_SLANTS : 1;
	bool sharp = gpu::device_adapter ( drawer.on ).kind != gpu::adapter_kind::PROCESSOR;

	for ( int32_t s = 0; s < levels; s++ ) {

		smooth.anisotropy = static_cast < float > ( 1 << s );
		smooth.u = gpu::address::REPEAT;
		smooth.v = gpu::address::REPEAT;
		drawer.slant_filters [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.u = gpu::address::CLAMP;
		smooth.v = gpu::address::CLAMP;
		drawer.slant_clamps [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.larger = gpu::filter::NEAREST;
		smooth.anisotropy = sharp ? smooth.anisotropy : 1.0f;
		drawer.whole_clamps [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.u = gpu::address::REPEAT;
		smooth.v = gpu::address::REPEAT;
		drawer.whole_filters [ s ] = gpu::sampler_make ( drawer.on, smooth );
		smooth.larger = gpu::filter::LINEAR;
		filters = filters && drawer.slant_filters [ s ].value && drawer.slant_clamps [ s ].value && drawer.whole_filters [ s ].value && drawer.whole_clamps [ s ].value;

	}

	drawer.picture_filter = drawer.slant_filters [ 0 ];
	drawer.picture_clamp = drawer.slant_clamps [ 0 ];

	if ( !filters || !drawer.white.value || !drawer.lampshade_pictures.value || !drawer.no_surrounds.value || !drawer.flat.value || !drawer.dot.value || !drawer.response.value ) {

		drawer.problem = stock::text ( "the mesh white picture or filter could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_solids_begin ( mesh_drawer& drawer ) {

	solids_build ( drawer.solids );

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	points.name = "solid points";
	indices.size = static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "solid indices";
	drawer.points = gpu::buffer_make ( drawer.on, points );
	drawer.indices = gpu::buffer_make ( drawer.on, indices );
	indices.uses = GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	indices.name = "corners of each solid";
	drawer.solid_corners = gpu::buffer_make ( drawer.on, indices );

	if ( !drawer.points.value || !drawer.indices.value || !drawer.solid_corners.value ) {

		drawer.problem = stock::text ( "the solid buffers could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth, int32_t samples ) {

	stock::list < mesh_picture_slot > waiting = stock::move ( drawer.picture_files );
	cull_rules rules = drawer.rules;

	for ( int32_t i = waiting.count ( ) - 1; i >= 0; i-- )
		if ( waiting [ i ].texture.value )
			waiting.remove ( i );

	drawer = mesh_drawer ( );
	drawer.picture_files = stock::move ( waiting );
	drawer.rules = rules;
	drawer.on = on;
	drawer.reliefs.color = color;
	drawer.reliefs.depth = depth;
	drawer.instances.name = "mesh instances";
	drawer.lamp_memory.name = "mesh lamps";
	drawer.lamp_memory.uses = GPU_BUFFER_STORAGE;
	drawer.lamp_memory.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

	if ( !meshes_program_begin ( drawer ) )
		return false;

	meshes_looks_begin ( drawer, color, depth );

	if ( !skinning_begin ( drawer.skinned, on, drawer.pixel, drawer.layouts, color, depth ) ) {

		drawer.problem = drawer.skinned.problem;

		return false;

	}

	if ( !standing_begin ( drawer.standing, on, drawer.pixel, drawer.layouts, color, depth ) ) {

		drawer.problem = drawer.standing.problem;

		return false;

	}

	return showing_begin ( drawer ) && palettes_begin ( drawer, color, depth ) && meshes_pictures_begin ( drawer ) && meshes_solids_begin ( drawer ) && finishes_begin ( drawer, gpu::format::RGBA8_SRGB ) && shadows_begin ( drawer, on ) && meshes_lines_begin ( drawer, on, color, depth ) && skies_begin ( drawer, on, color, depth ) && fogs_begin ( drawer, on, color, depth ) && meshes_samples ( drawer, samples );

}

bool graphics::meshes_samples ( mesh_drawer& drawer, int32_t samples ) {

	sampled_pipeline* all [ 15 ] = { &drawer.opaque, &drawer.glass [ 0 ], &drawer.glass [ 1 ], &drawer.shine [ 0 ], &drawer.shine [ 1 ], &drawer.lines, &drawer.sky_pipeline, &drawer.fog_pipeline, &drawer.skinned.mesh, &drawer.skinned.glass [ 0 ], &drawer.skinned.glass [ 1 ], &drawer.skinned.shine [ 0 ], &drawer.skinned.shine [ 1 ], &drawer.standing.mesh, drawer.palettes.ready ? &drawer.palettes.mesh : nullptr };

	if ( drawer.samples == samples )
		return true;

	for ( sampled_pipeline* one : all ) {

		if ( !one || sampling_take ( drawer.on, *one, samples ).value )
			continue;

		drawer.problem = stock::writer ( ).add ( "the pipeline for " ).add ( one->desc.name ).add ( " could not be made with " ).number ( samples ).add ( " samples" ).take ( );

		return false;

	}

	drawer.samples = samples;

	return true;

}

void graphics::meshes_end ( mesh_drawer& drawer ) {

	switching_end ( drawer );
	showing_end ( drawer );
	palettes_end ( drawer );
	eclipses_end ( drawer );
	standing_end ( drawer.standing );
	priming_end ( drawer );
	liquids_end ( drawer );
	decals_end ( drawer );
	paints_end ( drawer );
	living_end ( drawer );
	herding_end ( drawer );
	shifting_end ( drawer );
	sampling_drop ( drawer.on, drawer.opaque );

	for ( int32_t i = 0; i < 2; i++ ) {

		sampling_drop ( drawer.on, drawer.glass [ i ] );
		sampling_drop ( drawer.on, drawer.shine [ i ] );
		sampling_drop ( drawer.on, drawer.mixed [ i ] );

	}

	sampling_drop ( drawer.on, drawer.lines );
	gpu::pipeline_destroy ( drawer.on, drawer.shadow_pipeline );
	sampling_drop ( drawer.on, drawer.sky_pipeline );
	fogs_end ( drawer );
	gpu::shader_destroy ( drawer.on, drawer.sky_vertex );
	gpu::shader_destroy ( drawer.on, drawer.sky_pixel );
	gpu::bind_set_destroy ( drawer.on, drawer.panorama_set );
	gpu::texture_destroy ( drawer.on, drawer.sky_picture );
	gpu::texture_destroy ( drawer.on, drawer.sky_rough );

	if ( gpu::device_valid ( drawer.overcast.on ) )
		overcast_end ( drawer.overcast );

	air_end ( drawer.air );
	surrounds_end ( drawer.surrounds );
	gpu::texture_destroy ( drawer.on, drawer.no_surrounds );
	nights_end ( drawer.nights );
	ribbons_end ( drawer );
	stowing_end ( drawer );
	gpu::texture_destroy ( drawer.on, drawer.response );
	gpu::sampler_destroy ( drawer.on, drawer.sky_filter );

	for ( const mesh_shadow_set& one : drawer.shadow_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	for ( const mesh_picture_slot& one : drawer.picture_files )
		gpu::texture_destroy ( drawer.on, one.texture );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	gpu::shader_destroy ( drawer.on, drawer.line_vertex );
	gpu::shader_destroy ( drawer.on, drawer.line_pixel );
	gpu::shader_destroy ( drawer.on, drawer.shadow_vertex );
	gpu::shader_destroy ( drawer.on, drawer.shadow_pixel );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.line_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.shadow_layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.sky_layouts [ i ] );

	}

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::texture_destroy ( drawer.on, drawer.shadow_color );
	gpu::texture_destroy ( drawer.on, drawer.shadow_depth );
	shelves_drop ( drawer );
	stays_end ( drawer );
	gpu::sampler_destroy ( drawer.on, drawer.shadow_filter );

	for ( mesh_model_slot& one : drawer.files ) {

		gpu::buffer_destroy ( drawer.on, one.points );
		gpu::buffer_destroy ( drawer.on, one.indices );
		skinning_file_drop ( drawer.skinned, one.skinning );

		for ( gpu::texture picture : one.pictures )
			gpu::texture_destroy ( drawer.on, picture );

	}

	impostors_end ( drawer );
	skinning_end ( drawer.skinned );
	reliefs_end ( drawer );
	slides_end ( drawer );
	lampshades_end ( drawer );
	materials_end ( drawer );

	for ( const mesh_material_set& one : drawer.materials )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::texture_destroy ( drawer.on, drawer.white );
	gpu::texture_destroy ( drawer.on, drawer.flat );
	gpu::texture_destroy ( drawer.on, drawer.dot );

	for ( int32_t s = 0; s < MESH_SLANTS; s++ ) {

		gpu::sampler_destroy ( drawer.on, drawer.slant_filters [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.slant_clamps [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.whole_filters [ s ] );
		gpu::sampler_destroy ( drawer.on, drawer.whole_clamps [ s ] );

	}

	gpu::buffer_destroy ( drawer.on, drawer.points );
	gpu::buffer_destroy ( drawer.on, drawer.indices );
	gpu::buffer_destroy ( drawer.on, drawer.solid_corners );
	instances_drop ( drawer.on, drawer.instances );
	sheets_end ( drawer );
	instances_drop ( drawer.on, drawer.lamp_memory );
	drawer = mesh_drawer ( );

}

bool graphics::meshes_fill ( mesh_drawer& drawer, gpu::commands list ) {

	if ( !drawer.white_filled ) {

		const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
		const uint8_t flat [ 4 ] = { 128, 128, 255, 255 };
		uint8_t dot [ MESH_DOT_SIDE * MESH_DOT_SIDE * 4 ] = { };

		for ( int32_t y = 0; y < MESH_DOT_SIDE; y++ ) {

			for ( int32_t x = 0; x < MESH_DOT_SIDE; x++ ) {

				float dx = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( MESH_DOT_SIDE ) * 2.0f - 1.0f;
				float dy = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( MESH_DOT_SIDE ) * 2.0f - 1.0f;
				float fade = stock::clamp ( 1.0f - stock::sqrt ( dx * dx + dy * dy ), 0.0f, 1.0f );
				uint8_t* at = dot + ( y * MESH_DOT_SIDE + x ) * 4;

				at [ 0 ] = 255;
				at [ 1 ] = 255;
				at [ 2 ] = 255;
				at [ 3 ] = static_cast < uint8_t > ( fade * fade * 255.0f + 0.5f );

			}

		}

		stock::list < uint16_t > response;

		reflections_table ( response );
		panels_table ( response );
		lobes_table ( response );
		drawer.white_filled = gpu::upload_to_texture ( list, drawer.white, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.lampshade_pictures, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.no_surrounds, 0, 0, white, 4 ) && gpu::upload_to_texture ( list, drawer.flat, 0, 0, flat, 4 ) && gpu::upload_to_texture ( list, drawer.dot, 0, 0, dot, MESH_DOT_SIDE * 4 ) && gpu::upload_to_texture ( list, drawer.response, 0, 0, response.data ( ), REFLECTIONS_ACROSS * 8 );

		if ( !drawer.white_filled )
			return false;

	}

	if ( drawer.filled )
		return true;

	const material_buffer plain;
	material_buffer thin;

	for ( int32_t i = 0; i < 3; i++ )
		thin.look.through [ i ] = MODEL_THIN_THROUGH;

	material_buffer cards = thin;

	cards.look.through [ 3 ] = -MESH_CARD_WHOLE;

	bool fine = gpu::upload_to_buffer ( list, drawer.points, 0, drawer.solids.points.data ( ), static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES ) && gpu::upload_to_buffer ( list, drawer.indices, 0, drawer.solids.indices.data ( ), static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, drawer.solid_corners, 0, drawer.solids.corners.data ( ), static_cast < int64_t > ( drawer.solids.corners.count ( ) ) * 4 ) && materials_send ( drawer, list, &plain, MATERIALS_BUFFER_BYTES, drawer.plain_values ) && materials_send ( drawer, list, &thin, MATERIALS_BUFFER_BYTES, drawer.thin_values ) && materials_send ( drawer, list, &cards, MATERIALS_BUFFER_BYTES, drawer.card_values );

	drawer.filled = fine;

	return fine;

}

bool graphics::meshes_sky_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light ) {

	float sky [ MESH_SKY_DRAW_DATA / 4 ] = { };
	gpu::bind_set pictured = skies_set ( drawer );

	skies_data ( light, view_projection, eye, sky );

	if ( light.air.on ) {

		const float toward [ 3 ] = { sky [ 12 ], sky [ 13 ], sky [ 14 ] };

		air_knobs ( light.air, toward, sky );

	} else if ( skies_ready ( drawer, light ) ) {

		float turn = light.sky_turn * stock::pi_float / 180.0f;

		sky [ 3 ] = stock::cos ( turn );
		sky [ 7 ] = stock::sin ( turn );
		sky [ 11 ] = light.sky_intensity;
		sky [ 19 ] = 0.0f;

	}

	bool fine = pictured.value && gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.sky_pipeline, drawer.samples ) ) && gpu::bind_set_use ( list, 1, pictured ) && gpu::draw_data ( list, sky, MESH_SKY_DRAW_DATA ) && gpu::draw ( list, 3 );

	if ( !light.night.on )
		return fine;

	return fine && ( drawer.nights.on.value || nights_begin ( drawer.nights, drawer.on, drawer.sky_pipeline.desc.colors [ 0 ], drawer.sky_pipeline.desc.depth, drawer.problem ) ) && nights_draw ( drawer.nights, list, light.night, sky, pixels_high, drawer.samples );

}

void graphics::meshes_constants ( const float* view_projection, const float* eye, const mesh_light& light, float* out ) {

	stock::bytes_copy ( out, view_projection, 64 );

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ 16 + i ] = light.sun [ i ];
		out [ 20 + i ] = light.sun_color [ i ];
		out [ 24 + i ] = light.ambient [ i ];
		out [ 28 + i ] = eye [ i ];

	}

	for ( int32_t i = 19; i < 32; i += 4 )
		out [ i ] = 0.0f;

}

bool graphics::meshes_lamps_write ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, int64_t& offset, float& shade ) {

	float head [ MESH_LIGHT_HEAD_BYTES / 4 ] = { };

	lamps_sort ( view_projection, eye, drawer.surfacing || drawer.marking || drawer.glossing ? drawer.no_lamps : light.lamps, drawer.grid );

	int32_t lamps = drawer.grid.ends.count ( );
	int64_t cells_at = MESH_LAMPS_AT * 16 + static_cast < int64_t > ( lamps ) * MESH_LAMP_BYTES;

	int64_t tiles_at = cells_at + lamps_bytes ( drawer.grid );
	int64_t tile_bytes = static_cast < int64_t > ( light.lamp_tiles.count ( ) ) * static_cast < int64_t > ( sizeof ( lamp_tile ) );
	int64_t rooms_at = tiles_at + tile_bytes;
	int64_t silvers_at = rooms_at + surrounds_bytes ( light );
	int64_t dots_at = silvers_at + silvers_bytes ( drawer.silvers );
	int64_t bytes = dots_at + dotting_bytes ( drawer.baked.grids );

	drawer.lamp_size = MESH_LIGHT_BYTES_LEAST;

	drawer.extra_at = ( bytes + 15 ) / 16 * 16;
	bytes = drawer.extra_at + drawer.extra_bytes;

	while ( drawer.lamp_size < bytes )
		drawer.lamp_size *= 2;

	uint8_t* into = instances_take ( drawer.on, drawer.lamp_memory, drawer.lamp_size, offset );

	if ( !into )
		return false;

	meshes_light_head ( light, head );

	if ( drawer.overcasts ) {

		head [ MESH_LIGHT_PANORAMA * 4 ] = 1.0f;
		head [ MESH_LIGHT_PANORAMA * 4 + 2 ] = static_cast < float > ( OVERCAST_WIDE ) / stock::pi_float;
		head [ MESH_LIGHT_PANORAMA * 4 + 3 ] = 1.0f;
		head [ ( MESH_LIGHT_SKY + 1 ) * 4 + 3 ] = 2.0f;

	} else if ( skies_ready ( drawer, light ) ) {

		const float* lit = light.air.on ? drawer.air.lit : drawer.sky_sh;
		float turn = light.sky_turn * stock::pi_float / 180.0f;

		for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
			for ( int32_t c = 0; c < 3; c++ )
				head [ ( MESH_LIGHT_SH + k ) * 4 + c ] = lit [ k * 3 + c ] * light.sky_intensity;

		head [ MESH_LIGHT_PANORAMA * 4 ] = stock::cos ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 1 ] = stock::sin ( turn );
		head [ MESH_LIGHT_PANORAMA * 4 + 2 ] = static_cast < float > ( light.air.on ? AIR_PANORAMA_WIDE : drawer.sky_wide ) / stock::pi_float;
		head [ MESH_LIGHT_PANORAMA * 4 + 3 ] = light.sky_intensity;

	}

	for ( int32_t i = 0; i < 4; i++ )
		head [ MESH_LIGHT_GRID * 4 + i ] = drawer.grid.ahead [ i ];

	head [ ( MESH_LIGHT_GRID + 1 ) * 4 ] = drawer.grid.steps;
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 1 ] = static_cast < float > ( cells_at / 16 );
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 2 ] = drawer.grid.touched.empty ( ) ? 0.0f : drawer.grid.flat ? 2.0f : 1.0f;
	head [ ( MESH_LIGHT_GRID + 1 ) * 4 + 3 ] = drawer.grid.start;
	head [ MESH_LIGHT_BEHIND * 4 + 3 ] = drawer.behind ? static_cast < float > ( drawer.behind->pass.height ) : 0.0f;
	head [ MESH_LIGHT_SETUP * 4 ] = drawer.finer;
	shade = lampshades_sun ( drawer, light, head );

	if ( drawer.surfacing )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_SURFACE ) + ( drawer.pairing ? MESH_OUTPUT_PAIRED : 0.0f );
	else if ( drawer.spreading )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_SOFT );
	else if ( drawer.marking )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_MARKS );
	else if ( drawer.glossing )
		head [ MESH_LIGHT_OUTPUT * 4 ] = static_cast < float > ( MESH_OUTPUT_GLOSS );

	if ( drawer.meeting != meeting_kind::NONE )
		head [ MESH_LIGHT_SETUP * 4 + 1 ] = 0.0f;

	if ( drawer.nearby )
		creases_head ( *drawer.nearby, view_projection, eye, light.sun_contact, head + MESH_LIGHT_NEARBY * 4 );

	if ( drawer.meeting != meeting_kind::NONE )
		head [ MESH_LIGHT_NEARBY * 4 + 7 ] = 0.0f;

	if ( drawer.mirror.before )
		mirrors_head ( drawer.mirror, light.origin, head + MESH_LIGHT_MIRROR * 4 );

	fogs_head ( light, head + MESH_LIGHT_FOG * 4 );
	stock::bytes_copy ( into, head, MESH_LIGHT_HEAD_BYTES );
	float rings [ MESH_LIGHT_RINGS_FLOATS ];

	meshes_rings_head ( light, rings );
	stock::bytes_copy ( into + MESH_LIGHT_RINGS_FAR * 16, rings, sizeof ( rings ) );

	const float more [ 4 ] = { light.sun_wide, static_cast < float > ( light.rooms.count ( ) ), static_cast < float > ( rooms_at / 16 ), drawer.spread.value ? 1.0f : 0.0f };
	const cloud_shadow& cloud = drawer.shading;
	const float clouds [ 8 ] = { cloud.low, cloud.thick, 1.0f / cloud.wide, cloud.strength, cloud.middle [ 0 ], cloud.middle [ 1 ], cloud.lean [ 0 ], cloud.lean [ 1 ] };
	const float quality [ 4 ] = { light.quality, drawer.traced.value ? drawer.mirror.settings.rays_rough : 0.0f, drawer.meeting == meeting_kind::NONE ? drawer.mirror.settings.strength : static_cast < float > ( static_cast < int32_t > ( drawer.meeting ) - static_cast < int32_t > ( meeting_kind::MIRROR ) ), static_cast < float > ( drawer.extra_at / 16 ) };
	const float spill [ 4 ] = { drawer.spilled.value ? drawer.spill : 0.0f, drawer.sunned.value ? ( drawer.sun_lacking ? 2.0f : 1.0f ) : 0.0f, static_cast < float > ( drawer.met_turn ), drawer.meeting == meeting_kind::NONE ? 0.0f : drawer.met_spill };

	const float sampled [ 4 ] = { static_cast < float > ( sampling_points ( drawer.samples ) ), drawer.silvers ? static_cast < float > ( drawer.silvers->looks.count ( ) ) : 0.0f, static_cast < float > ( silvers_at / 16 ), drawer.baked.grids.empty ( ) || drawer.baked.strength <= 0.0f ? 0.0f : static_cast < float > ( dots_at / 16 ) + static_cast < float > ( drawer.baked.grids.count ( ) ) / 32.0f };

	stock::bytes_copy ( into + MESH_LIGHT_MORE * 16, more, sizeof ( more ) );
	stock::bytes_copy ( into + MESH_LIGHT_CLOUDS * 16, clouds, sizeof ( clouds ) );
	stock::bytes_copy ( into + MESH_LIGHT_QUALITY * 16, quality, sizeof ( quality ) );
	stock::bytes_copy ( into + MESH_LIGHT_SPILL * 16, spill, sizeof ( spill ) );
	stock::bytes_copy ( into + MESH_LIGHT_SAMPLES * 16, sampled, sizeof ( sampled ) );

	for ( int32_t i = 0; i < lamps; i++ ) {

		float written [ MESH_LAMP_BYTES / 4 ] = { };

		meshes_lamp_write ( light.lamps [ i ], written );
		lampshades_lamp ( drawer, light.lamps [ i ], written );
		written [ 15 ] += showing_holds ( drawer.baked, light.lamps [ i ].baked ) ? MESH_LAMP_BAKED : 0.0f;

		if ( light.lamps [ i ].shadow_tiles > 0 )
			written [ 13 ] = static_cast < float > ( tiles_at / 16 + light.lamps [ i ].shadow_first * MESH_LAMP_TILE_ROWS );
		stock::bytes_copy ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( i ) * MESH_LAMP_BYTES, written, MESH_LAMP_BYTES );

	}

	for ( int32_t slot = 0; drawer.lamped.value && drawer.lamped_by && slot < LAMPING_MOST; slot++ ) {

		if ( !drawer.lamped_by->held [ slot ] || drawer.lamped_by->at [ slot ] >= lamps )
			continue;

		float* tiles = reinterpret_cast < float* > ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( drawer.lamped_by->at [ slot ] ) * MESH_LAMP_BYTES ) + 14;

		*tiles = meshes_lamp_tiles ( light.lamps [ drawer.lamped_by->at [ slot ] ] ) + static_cast < float > ( slot + 1 + ( drawer.sun_lacking ? LAMPING_LACKS : 0 ) ) / LAMPING_SLOTS;

	}

	for ( int32_t i = 0; drawer.crowded.value && drawer.crowded_by && i < drawer.crowded_by->at.count ( ); i++ ) {

		int32_t at = drawer.crowded_by->at [ i ];

		if ( at < lamps )
			reinterpret_cast < float* > ( into + MESH_LAMPS_AT * 16 + static_cast < int64_t > ( at ) * MESH_LAMP_BYTES ) [ 14 ] = meshes_lamp_tiles ( light.lamps [ at ] ) + static_cast < float > ( CROWDING_MARK + ( drawer.sun_lacking ? LAMPING_LACKS : 0 ) ) / LAMPING_SLOTS;

	}

	lamps_write ( drawer.grid, reinterpret_cast < float* > ( into + cells_at ) );
	stock::bytes_copy ( into + tiles_at, light.lamp_tiles.data ( ), tile_bytes );
	surrounds_write ( drawer, light, reinterpret_cast < float* > ( into + rooms_at ) );
	silvers_write ( drawer.silvers, reinterpret_cast < float* > ( into + silvers_at ) );
	dotting_write ( drawer.baked.grids, drawer.baked.corners, light.origin, drawer.baked.strength, reinterpret_cast < float* > ( into + dots_at ) );

	drawer.extra = reinterpret_cast < float* > ( into + drawer.extra_at );

	return true;

}

bool graphics::meshes_standing_draw ( mesh_drawer& drawer, gpu::commands list, const float* eye, float pixels_high, const mesh_light& light, const solid_batch& standing, gpu::bind_set lamps, const float* constants ) {

	standing_view kept;

	kept.batch = &standing;
	kept.solids = &drawer.solids;
	kept.points = drawer.points;
	kept.indices = drawer.indices;
	kept.lamps = lamps;
	kept.materials = &drawer.kept_looks;
	kept.pipelines = &drawer.kept_pipelines;
	kept.merged = &drawer.palettes.merged;
	kept.shared = palettes_set ( drawer, standing );

	if ( kept.shared.value )
		kept.shared_pipeline = sampling_take ( drawer.on, drawer.palettes.mesh, drawer.samples, drawer.way );

	kept.origin = light.origin;
	kept.eye = eye;
	kept.sees = light.sees;
	kept.reach = wind_reach_most ( drawer, standing );
	kept.hides = drawer.repeats.cut.hides;
	kept.pixels_high = pixels_high * stock::sqrt ( static_cast < float > ( sampling_points ( drawer.samples ) ) );

	if ( !eclipses_still ( drawer, kept ) )
		return standing_draw ( drawer.standing, list, kept, constants );

	standing_store& store = *standing_store_find ( drawer.standing, standing );

	if ( drawer.eclipse.glassy ) {

		kept.only = &drawer.eclipse.glass;
		standing_pick ( drawer.standing, store, kept, constants );

	}

	const ledger_view& ledger = drawer.eclipsed->ledger;
	bool noted = ledger.told && !drawer.surfacing && !drawer.spreading && !drawer.marking && !drawer.glossing && drawer.meeting == meeting_kind::NONE && drawer.samples == ledger.samples;

	if ( noted && !ledgers_draw ( drawer, list, ledger, kept, store, constants ) )
		return false;

	return sifting_draw ( drawer.on, list, drawer.eclipsed->still, kept, store, constants, sampling_points ( drawer.samples ) == drawer.eclipsed->samples ? sift_part::ALL : sift_part::NEARBY, noted );

}

bool graphics::meshes_backdrop_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light ) {

	drawer.airy = light.air.on;

	bool solids = drawer.surfacing || drawer.spreading || drawer.marking || drawer.glossing;

	if ( light.sky && !solids && !meshes_sky_draw ( drawer, list, view_projection, eye, pixels_high, light ) )
		return false;

	if ( light.fog.density > 0.0f && light.output == MESH_OUTPUT_LIT && !solids && !fogs_draw_sky ( drawer, list, light, view_projection, eye ) )
		return false;

	if ( drawer.clouded && !solids && !clouds_draw_sky ( *drawer.clouds, list, *drawer.clouded, drawer.samples ) )
		return false;

	return true;

}

bool graphics::meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	return meshes_backdrop_draw ( drawer, list, view_projection, eye, pixels_high, light ) && meshes_bodies_draw ( drawer, list, view_projection, eye, pixels_high, light, standing, items, count );

}

const graphics::mesh_model_slot* graphics::meshes_wall ( const mesh_drawer& drawer, const mesh_item& item ) {

	if ( item.file.empty ( ) || item.sheet.get ( ) || item.animated || item.liquid || !item.pose.empty ( ) || !item.weights.empty ( ) || !item.materials.empty ( ) || item.cutout > 0.0f || item.blend != MESH_BLEND_OPAQUE )
		return nullptr;

	int32_t slot = modeling_find ( drawer, item.file );

	if ( slot < 0 || drawer.files [ slot ].cores.empty ( ) || meshes_carded ( drawer, item, false ) || !materials_wall ( drawer, item.material ) )
		return nullptr;

	const mesh_model_slot& file = drawer.files [ slot ];
	float allowed = details_allowed ( drawer.details, item.model, file.low, file.high );

	for ( const models::model_part& part : file.parts )
		for ( int32_t i = 0; i < part.level_count; i++ )
			for ( const models::model_core& core : file.cores )
				if ( part.levels [ i ].error <= allowed && part.levels [ i ].error >= core.margin )
					return nullptr;

	return &file;

}

void graphics::meshes_shroud ( mesh_drawer& drawer, const float* view_projection, const float* eye, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	if ( !standing || !drawer.detail.hide || drawer.way != sampling_way::PLAIN )
		return;

	drawer.repeats.cut.sees = light.sees;

	uint64_t key = stock::hash_bytes ( view_projection, 64, stock::hash_bytes ( light.origin, 24, stock::hash_bytes ( eye, 12, standing->change + materials_walls ( drawer, *standing, drawer.walls ) ) ) );

	key = stock::hash_bytes ( &light.sees, 4, stock::hash_bytes ( &standing->serial, 8, key ) );

	drawer.wall_items.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const mesh_model_slot* file = ( items [ i ].layers & light.sees ) != 0 ? meshes_wall ( drawer, items [ i ] ) : nullptr;

		if ( !file )
			continue;

		drawer.wall_items.push ( i );
		key = stock::hash_bytes ( items [ i ].model, 64, stock::hash_bytes ( file->cores.data ( ), static_cast < int64_t > ( file->cores.count ( ) ) * static_cast < int64_t > ( sizeof ( models::model_core ) ), key ) );

	}

	if ( key != drawer.hides.key ) {

		if ( shrouding_begin ( drawer.hides, view_projection, eye ) ) {

			batches_shroud ( *standing, light.origin, drawer.repeats.cut, drawer.walls, drawer.hides );

			for ( int32_t i : drawer.wall_items )
				for ( const models::model_core& core : drawer.files [ modeling_find ( drawer, items [ i ].file ) ].cores )
					shrouding_offer_core ( drawer.hides, items [ i ].model, core.low, core.high );

			shrouding_fill ( drawer.hides );

		}

		drawer.hides.key = key;

	}

	drawer.repeats.cut.hides = drawer.hides.on ? &drawer.hides : nullptr;

}

bool graphics::meshes_bodies_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, float pixels_high, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	bool solids = drawer.surfacing || drawer.spreading || drawer.marking;

	drawer.way = solids || drawer.glossing ? sampling_way::PLAIN : reveals_way ( light.output );
	drawer.airy = light.air.on;

	bool laid = !solids && drawer.splats && drawer.laid.items && !drawer.laid.items->empty ( );

	if ( count <= 0 && !standing && !laid )
		return solids || !drawer.broken || drawer.broken->work ( list, drawer.broken->data );

	details_view ( view_projection, pixels_high, drawer.detail.error, drawer.detail.fade, drawer.details );
	details_picture ( eye, drawer.details );
	batches_cut ( view_projection, eye, pixels_high, drawer.repeats.cut );
	drawer.repeats.cut.sees = light.sees;
	eclipses_fits ( drawer, view_projection, eye, pixels_high, light, standing, items, count );

	if ( !drawer.eclipse.fits )
		meshes_shroud ( drawer, view_projection, eye, light, standing, items, count );

	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t lamp_offset = 0;

	meshes_constants ( view_projection, eye, light, constants );

	if ( !meshes_lamps_write ( drawer, view_projection, eye, light, lamp_offset, constants [ 31 ] ) )
		return false;

	gpu::bind_set lamp_set = meshes_lamp_set ( drawer, lamp_offset, gpu::texture ( ) );
	gpu::bind_set plain = meshes_plain_set ( drawer, false );
	bool fine = lamp_set.value && plain.value && ( !standing || ( materials_sets ( drawer, *standing, false ) && meshes_standing_draw ( drawer, list, eye, pixels_high, light, *standing, lamp_set, constants ) ) );

	fine = fine && gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.opaque, drawer.samples, drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamp_set ) && gpu::bind_set_use ( list, 2, plain ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true );

	drawer.painting = -1;
	fine = fine && meshes_draw_solids ( drawer, list, items, count, false );

	return fine && meshes_draw_files ( drawer, list, items, count, false, MESH_BLEND_OPAQUE ) && sheets_draw ( drawer, list, items, count, false ) && meshes_draw_pictures ( drawer, list, items, count, false ) && reliefs_draw ( drawer, list, constants, lamp_set, items, count ) && meshes_draw_skinned ( drawer, list, constants, MESH_DRAW_DATA, lamp_set, items, count, false, MESH_BLEND_OPAQUE ) && ( !drawer.decals || drawer.decals->empty ( ) || decals_draw ( drawer, list, constants, lamp_set, *drawer.decals ) ) && ( !laid || ( laying_points ( drawer, list, constants, lamp_set ) && laying_splats ( drawer, list, constants, lamp_set ) ) ) && ( solids || ( ( !drawer.broken || drawer.broken->work ( list, drawer.broken->data ) ) && meshes_draw_blended ( drawer, list, constants, lamp_offset, eye, light.origin, standing, items, count ) ) );

}

bool graphics::meshes_clear_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, const mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t lamp_offset = 0;

	drawer.way = sampling_way::PLAIN;
	drawer.painting = -1;
	meshes_constants ( view_projection, eye, light, constants );

	return meshes_lamps_write ( drawer, view_projection, eye, light, lamp_offset, constants [ 31 ] ) && meshes_draw_blended ( drawer, list, constants, lamp_offset, eye, light.origin, standing, items, count );

}

void graphics::meshes_blended_kept ( mesh_drawer& drawer, const double* origin, const solid_batch& standing ) {

	const standing_store* store = standing_store_find ( drawer.standing, standing );

	for ( int32_t m = 1; store && m < standing.materials.count ( ); m++ ) {

		const material_slot* look = materials_find ( drawer, standing.materials [ m ] );

		if ( !look || models::material_solid ( look->look ) )
			continue;

		for ( const auto& level : store->seen.groups [ m ].found ) {

			for ( const stock::list < uint32_t >& found : level ) {

				for ( uint32_t row : found ) {

					const solid_block* block = batches_block ( standing, row );
					const solid_spot& spot = block->spots [ static_cast < int32_t > ( row ) - block->first ];
					const solid_look& kept = block->looks [ static_cast < int32_t > ( row ) - block->first ];
					mesh_item made;

					for ( int32_t c = 0; c < 3; c++ ) {

						stock::bytes_copy ( made.model + c * 4, kept.turn + c * 3, 12 );
						made.model [ 12 + c ] = static_cast < float > ( spot.place [ c ] - origin [ c ] );

					}

					stock::bytes_copy ( made.color, kept.color, 16 );
					stock::bytes_copy ( made.own, kept.own, 16 );
					made.layers = kept.layers;
					made.order = kept.order;
					made.shape = spot.shape;
					made.metal = kept.metal;
					made.rough = kept.rough;
					made.material = standing.materials [ m ];
					drawer.blended_kept.push ( stock::move ( made ) );

				}

			}

		}

	}

}

void graphics::meshes_blended_order ( mesh_drawer& drawer, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	drawer.blended.clear ( );
	drawer.blended_kept.clear ( );

	for ( int32_t& stage : drawer.blended_stages )
		stage = 0;

	if ( standing )
		meshes_blended_kept ( drawer, origin, *standing );

	for ( int32_t i = 0; i < count + drawer.blended_kept.count ( ); i++ ) {

		const mesh_item& one = i < count ? items [ i ] : drawer.blended_kept [ i - count ];
		mesh_layer made;

		if ( meshes_carded ( drawer, one, false ) || materials_blend ( drawer, one ) == MESH_BLEND_OPAQUE )
			continue;

		float dx = one.model [ 12 ] - eye [ 0 ];
		float dy = one.model [ 13 ] - eye [ 1 ];
		float dz = one.model [ 14 ] - eye [ 2 ];

		made.item = &one;
		made.stage = meshes_stage ( drawer, one );
		made.at = i;

		if ( made.stage != MESH_STAGE_MIXED )
			made.far = stock::sqrt ( dx * dx + dy * dy + dz * dz ) + liquids_reach ( drawer, one );

		drawer.blended.push ( made );
		drawer.blended_stages [ made.stage ]++;

	}

	stock::sort_in_place ( drawer.blended, meshes_layer_before );

}

bool graphics::meshes_layer_before ( const mesh_layer& a, const mesh_layer& b ) {

	if ( a.stage != b.stage )
		return a.stage < b.stage;

	if ( a.stage != MESH_STAGE_MIXED && a.item->order != b.item->order )
		return a.item->order < b.item->order;

	return a.far != b.far ? a.far > b.far : a.at < b.at;

}

int32_t graphics::meshes_stage ( const mesh_drawer& drawer, const mesh_item& item ) {

	if ( !drawer.mixing.by || item.liquid || materials_glass ( drawer, item.material ) )
		return MESH_STAGE_SORTED;

	return materials_blend ( drawer, item ) == MESH_BLEND_ADD ? MESH_STAGE_ADDED : MESH_STAGE_MIXED;

}

bool graphics::meshes_draw_blended ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, const float* eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	meshes_blended_order ( drawer, eye, origin, standing, items, count );

	if ( drawer.blended.empty ( ) )
		return true;

	overlaps_order ( drawer, constants );

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( drawer.blended.count ( ) ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t k = 0; k < drawer.blended.count ( ); k++ ) {

		const mesh_item& one = *drawer.leveled [ k ];
		mesh_instance made = meshes_instance ( one );

		wind_place ( drawer, one, -0.5f, one.shape == solid::PLANE ? -0.5f : 0.5f, made );
		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );

	}

	gpu::buffer instances = drawer.instances.buffer;
	const int32_t* stages = drawer.blended_stages;
	int32_t mixed = stages [ MESH_STAGE_SORTED ] + stages [ MESH_STAGE_MIXED ];
	bool fine = meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, 0, stages [ MESH_STAGE_SORTED ] );

	if ( fine && stages [ MESH_STAGE_MIXED ] > 0 ) {

		fine = mixing_open ( list, drawer.mixing, drawer.behind->pass, drawer.samples );
		drawer.mixing_open = true;
		fine = fine && meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, stages [ MESH_STAGE_SORTED ], mixed );
		drawer.mixing_open = false;
		fine = fine && mixing_close ( list, drawer.mixing, drawer.behind->pass, drawer.samples );

	}

	return fine && meshes_draw_layers ( drawer, list, constants, lamp_offset, instances, offset, mixed, drawer.blended.count ( ) );

}

bool graphics::meshes_draw_layers ( mesh_drawer& drawer, gpu::commands list, const float* constants, int64_t lamp_offset, gpu::buffer instances, int64_t offset, int32_t from, int32_t end ) {

	gpu::bind_set lamps = meshes_lamp_set ( drawer, lamp_offset, gpu::texture ( ) );
	int32_t taken = -1;
	bool fine = true;

	while ( fine && from < end ) {

		const mesh_item& first = *drawer.leveled [ from ];
		const mesh_sheet* sheet = first.sheet.get ( );
		const sheet_place* place = sheet && !sheet->corners.empty ( ) ? sheets_put ( drawer, *sheet ) : nullptr;
		bool filed = !first.file.empty ( ) && !sheet;
		int32_t blend = materials_blend ( drawer, first );
		int32_t sides = materials_sides ( drawer, first );
		int32_t paint = materials_paint ( drawer, first.material );
		int32_t until = from + 1;
		bool glass = materials_glass ( drawer, first.material );

		if ( glass && drawer.behind && drawer.levels [ from ] != taken ) {

			if ( !behind_take ( list, *drawer.behind ) )
				return false;

			taken = drawer.levels [ from ];
			lamps = meshes_lamp_set ( drawer, lamp_offset, drawer.behind->into->picture );

		}

		while ( until < end && drawer.levels [ until ] == drawer.levels [ from ] && first.file.empty ( ) && meshes_draw_alike ( first, *drawer.leveled [ until ] ) && materials_sides ( drawer, *drawer.leveled [ until ] ) == sides )
			until++;

		if ( first.ribbon_count > 0 ) {

			drawer.painting = -1;
			fine = ribbons_draw ( drawer, list, constants, lamps, first );
			from = until;

			continue;

		}

		sampled_pipeline& plain = blend == MESH_BLEND_ADD ? drawer.shine [ sides ] : drawer.mixing_open ? drawer.mixed [ sides ] : drawer.glass [ sides ];
		gpu::bind_set look = filed ? gpu::bind_set ( ) : meshes_item_set ( drawer, first, false );
		const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( first.shape ) ];
		bool mirrored = materials_mirrored ( first );

		for ( int32_t turn = 0; fine && turn < ( first.liquid ? 2 : 1 ); turn++ ) {

			gpu::pipeline pipeline = first.liquid ? liquids_take ( drawer, paint, plain, ( turn == 1 ) != mirrored ? liquid_faces::BACKS : liquid_faces::FRONTS ) : paints_take ( drawer, paint, plain );

			drawer.painting = first.liquid ? liquids_key ( paint ) : paint;
			fine = gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps );

			if ( filed ) {

				fine = fine && meshes_draw_files ( drawer, list, &first, 1, false, blend );

				continue;

			}

			if ( !look.value || ( sheet && !place ) )
				continue;

			fine = fine && gpu::bind_set_use ( list, 2, look ) && gpu::vertices_set ( list, 1, instances, offset );

			if ( place )
				fine = fine && gpu::vertices_set ( list, 0, place->buffer, place->points ) && gpu::indices_set ( list, place->buffer, place->corners, true ) && gpu::draw_indexed ( list, first.sheet_count > 0 ? first.sheet_count : sheet->corners.count ( ), 1, first.sheet_first, 0, from );
			else
				fine = fine && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true ) && gpu::draw_indexed ( list, range.index_count, until - from, range.first_index, 0, from );
			drawer.draws++;

		}

		if ( filed )
			fine = fine && meshes_draw_skinned ( drawer, list, constants, MESH_DRAW_DATA, lamps, &first, 1, false, blend );

		from = until;

	}

	return fine;

}

bool graphics::meshes_draw_alike ( const mesh_item& a, const mesh_item& b ) {

	return a.ribbon_count == 0 && b.ribbon_count == 0 && !a.liquid && !b.liquid && !a.sheet.get ( ) && !b.sheet.get ( ) && a.blend == b.blend && a.shape == b.shape && a.round == b.round && a.picture == b.picture && a.material == b.material && b.file.empty ( );

}