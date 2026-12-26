#include "graphics/shadows/shadows.h"
#include "graphics/holes/holes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::shadows_source =
	"struct shadow_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct shadow_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 fill;\n"
	"\tfloat4 lit;\n"
	"}\n"
	"\n"
	"struct shadow_own {\n"
	"\tfloat4 numbers;\n"
	"}\n"
	"\n"
	"struct shadow_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"[draw] uniform shadow_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"\tfloat4 origin;\n"
	"}\n"
	"\n"
	"[material] texture2d shadow_picture;\n"
	"[material] sampler shadow_picture_filter;\n"
	"\n"
	"struct shadow_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat depth;\n"
	"\tfloat3 world;\n"
	"\tfloat2 uv;\n"
	"\tfloat cut;\n"
	"\tfloat alpha;\n"
	"\tfloat over;\n"
	"\tfloat level;\n"
	"\tfloat3 normal;\n"
	"\tfloat4 color;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"vertex shadow_to_pixel shadow_vertex ( shadow_point point, shadow_instance from, shadow_tint tint, shadow_own own ) {\n"
	"\tshadow_to_pixel out;\n"
	"\tfloat3 still = from.across.xyz * point.position.x + from.up.xyz * point.position.y + from.forward.xyz * point.position.z + from.place.xyz;\n"
	"\tfloat3 facing = from.across.xyz * point.normal.x + from.up.xyz * point.normal.y + from.forward.xyz * point.normal.z;\n"
	"\tfloat3 world = wind_moved ( still, point.position, facing, from.up.xyz, float2 ( from.across.w, from.up.w ), float2 ( from.forward.w, from.place.w ) );\n"
	"\tout.position = shadow_camera.view_projection * float4 ( world, 1 );\n"
	"\tout.depth = out.position.z / out.position.w;\n"
	"\tout.world = world;\n"
	"\tout.uv = point.uv;\n"
	"\tout.cut = from.surface.w;\n"
	"\tout.alpha = from.color.a * tint.share.a;\n"
	"\tout.over = dot ( from.fill.xyz, world ) - from.fill.w;\n"
	"\tout.level = from.lit.y;\n"
	"\tfloat3 side = cross ( from.up.xyz, from.forward.xyz );\n"
	"\tfloat3 turned = side * point.normal.x + cross ( from.forward.xyz, from.across.xyz ) * point.normal.y + cross ( from.across.xyz, from.up.xyz ) * point.normal.z;\n"
	"\tout.normal = dot ( side, from.across.xyz ) < 0 ? -turned : turned;\n"
	"\tout.color = from.color;\n"
	"\tout.tint = tint.share;\n"
	"\tout.own = own.numbers;\n"
	"\tif ( ( uint ( from.lit.x + 0.5 ) & uint ( shadow_camera.origin.w ) ) == 0u )\n"
	"\t\tout.position = float4 ( 0, 0, -1, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 shadow_pixel ( shadow_to_pixel from ) {\n"
	"\tfloat share = from.level - floor ( from.level * 0.25 + 0.5 ) * 4.0;\n"
	"\tif ( from.over > 0 || ( abs ( share ) > 0.0005 && detail_faded ( uint2 ( from.position.xy ), share ) ) )\n"
	"\t\tdiscard;\n"
	"\tfloat cut = max ( from.cut, mesh_material.surface.w );\n"
	"\tif ( cut > 0 ) {\n"
	"\t\tfloat2 uv = from.uv * mesh_material.tiling.xy + mesh_material.tiling.zw;\n"
	"\t\tif ( sample ( shadow_picture, shadow_picture_filter, uv ).a * from.alpha * mesh_material.color.a < cut )\n"
	"\t\t\tdiscard;\n"
	"\t}\n"
	"\tif ( shadow_camera.eye.w > 0 )\n"
	"\t\treturn float4 ( length ( from.world - shadow_camera.eye.xyz ) * shadow_camera.eye.w, 0, 0, 1 );\n"
	"\treturn float4 ( from.depth, 0, 0, 1 );\n"
	"}";

bool graphics::shadows_begin ( mesh_drawer& drawer, gpu::device on ) {

	shade::result vertex_code;
	shade::result pixel_code;
	stock::text source = stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( details_source ).add ( shadows_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "shadow_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "shadow_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;
	gpu::sampler_desc filter;

	drawer.shadow_vertex = shaders_make ( on, vertex_code );
	drawer.shadow_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.shadow_layouts ) || !drawer.shadow_vertex.value || !drawer.shadow_pixel.value ) {

		drawer.problem = stock::text ( "the shadow shaders or layouts could not be made" );

		return false;

	}

	drawer.shadow_picture_binding = shaders_binding ( pixel_code.reflect, "shadow_picture" );
	drawer.shadow_picture_filter_binding = shaders_binding ( pixel_code.reflect, "shadow_picture_filter" );
	drawer.shadow_values_binding = shaders_binding ( pixel_code.reflect, "mesh_material" );
	desc.vertex = drawer.shadow_vertex;
	desc.pixel = drawer.shadow_pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.shadow_layouts [ i ];

	desc.draw_data_size = MESH_SHADOW_DRAW_DATA;
	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };

	for ( int32_t i = 0; i < 6; i++ )
		desc.attributes [ 4 + i ] = gpu::vertex_attribute { 4 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attributes [ 10 ] = gpu::vertex_attribute { 10, 1, gpu::vertex_format::FLOAT4, 128 };
	desc.attributes [ 11 ] = gpu::vertex_attribute { 11, 1, gpu::vertex_format::FLOAT4, 160 };
	desc.attributes [ 12 ] = gpu::vertex_attribute { 12, 0, gpu::vertex_format::HALF4, SOLIDS_POINT_TINT };
	desc.attributes [ 13 ] = gpu::vertex_attribute { 13, 1, gpu::vertex_format::FLOAT4, 112 };
	desc.attribute_count = 14;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::R32_FLOAT;
	desc.color_count = 1;
	desc.depth = gpu::format::D32_FLOAT;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "shadows";
	drawer.shadow_desc = desc;
	drawer.shadow_pipeline = gpu::pipeline_make ( on, desc );
	filter.larger = gpu::filter::NEAREST;
	filter.smaller = gpu::filter::NEAREST;
	filter.between_mips = gpu::filter::NEAREST;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.w = gpu::address::CLAMP;
	filter.name = "sun shadow filter";
	drawer.shadow_filter = gpu::sampler_make ( on, filter );

	if ( !drawer.shadow_pipeline.value || !drawer.shadow_filter.value || !shadows_resize ( drawer, MESH_RING_SIZE, MESH_RINGS_NEAR ) ) {

		drawer.problem = stock::text ( "the shadow pipeline, target or filter could not be made" );

		return false;

	}

	if ( !standing_shadows_begin ( drawer.standing, drawer.shadow_pixel, drawer.shadow_layouts ) ) {

		drawer.problem = drawer.standing.problem;

		return false;

	}

	if ( !skinning_shadows_begin ( drawer.skinned, drawer.shadow_pixel, drawer.shadow_layouts ) ) {

		drawer.problem = drawer.skinned.problem;

		return false;

	}

	return true;

}

int32_t graphics::shadows_across ( int32_t rings ) {

	return rings > MESH_RINGS_NEAR ? MESH_RINGS_ACROSS : 2;

}

int32_t graphics::shadows_down ( int32_t rings ) {

	return rings > MESH_RINGS_NEAR ? ( rings + MESH_RINGS_ACROSS - 1 ) / MESH_RINGS_ACROSS : 2;

}

bool graphics::shadows_resize ( mesh_drawer& drawer, int32_t ring_size, int32_t rings ) {

	int32_t across = shadows_across ( rings );
	int32_t down = shadows_down ( rings );

	if ( ring_size == drawer.ring_size && across == drawer.rings_across && down == drawer.rings_down )
		return true;

	gpu::texture_desc desc;

	meshes_lamp_sets_drop ( drawer );
	gpu::texture_destroy ( drawer.on, drawer.shadow_color );
	gpu::texture_destroy ( drawer.on, drawer.shadow_depth );
	desc.width = ring_size * across;
	desc.height = ring_size * down;
	desc.pixels = gpu::format::R32_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	desc.name = "sun shadow";
	drawer.shadow_color = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	desc.name = "sun shadow depth";
	drawer.shadow_depth = gpu::texture_make ( drawer.on, desc );

	for ( shadow_kept& key : drawer.ring_keys )
		key = shadow_kept ( );

	drawer.ring_size = drawer.shadow_color.value && drawer.shadow_depth.value ? ring_size : 0;
	drawer.rings_across = across;
	drawer.rings_down = down;

	return drawer.ring_size != 0;

}

float graphics::shadows_ring_reach ( const mesh_light& light, int32_t ring ) {

	float reach = light.shadow_reach;

	for ( int32_t c = light.rings - 1; c > ring; c-- )
		reach /= light.ring_step;

	return reach;

}

float graphics::shadows_ring_depth ( const mesh_light& light, int32_t ring ) {

	return stock::max ( MESH_SHADOW_DEPTH, shadows_ring_reach ( light, ring ) * 4.0f );

}

float graphics::shadows_ring_span ( const mesh_light& light, int32_t ring ) {

	return shadows_ring_reach ( light, ring ) / ( 1.0f - ( MESH_RING_SLIDE_TEXELS + MESH_RING_MARGIN_TEXELS * 2.0f ) / static_cast < float > ( light.ring_size ) );

}

uint64_t graphics::shadows_matrix ( const mesh_light& light, int32_t ring, float* out ) {

	float span = shadows_ring_span ( light, ring );
	float depth = shadows_ring_depth ( light, ring );
	stock::vector3 toward = stock::normalize ( stock::vector3 { light.sun [ 0 ], light.sun [ 1 ], light.sun [ 2 ] } );
	stock::vector3 up = stock::abs ( toward.y ) > 0.95f ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 0.0f }, toward, up );
	double step = static_cast < double > ( span ) * 2.0 * MESH_RING_SLIDE_TEXELS / light.ring_size;
	double along [ 3 ] = { };
	double steps [ 3 ] = { };
	float slide [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		along [ 0 ] += static_cast < double > ( look.columns [ k ].x ) * light.origin [ k ];
		along [ 1 ] += static_cast < double > ( look.columns [ k ].y ) * light.origin [ k ];
		along [ 2 ] += static_cast < double > ( look.columns [ k ].z ) * light.origin [ k ];

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		steps [ i ] = stock::floor ( along [ i ] / step + 0.5 );
		slide [ i ] = static_cast < float > ( along [ i ] - steps [ i ] * step );

	}

	stock::matrix4 lens = stock::orthographic ( -span - slide [ 0 ], span - slide [ 0 ], -span - slide [ 1 ], span - slide [ 1 ], slide [ 2 ] - depth * 0.5f, slide [ 2 ] + depth * 0.5f );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( out, &both, 64 );

	return stock::hash_bytes ( steps, sizeof ( steps ), stock::hash_bytes ( light.sun, sizeof ( light.sun ), stock::hash_bytes ( &span, 4 ) ) );

}

uint64_t graphics::shadows_look_key ( const mesh_item& item ) {

	const uint64_t looks [ 14 ] = { reinterpret_cast < uint64_t > ( item.material.at ), reinterpret_cast < uint64_t > ( item.file.at ), reinterpret_cast < uint64_t > ( item.picture.at ), meshes_pose_key ( item ), stock::float_bits ( item.cutout ), stock::float_bits ( item.color [ 3 ] ), stock::float_bits ( item.fill ), stock::float_bits ( item.lean [ 0 ] ), stock::float_bits ( item.lean [ 1 ] ), item.layers, item.others ? 1ull : 0ull, stock::hash_bytes ( item.materials.data ( ), static_cast < int64_t > ( item.materials.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::name ) ), 0 ), item.sheet.get ( ) ? item.sheet.get ( )->key : 0, static_cast < uint64_t > ( item.sheet_first ) << 32 | static_cast < uint32_t > ( item.sheet_count ) };

	return stock::hash_bytes ( looks, sizeof ( looks ), static_cast < uint64_t > ( item.shape ) );

}

bool graphics::shadows_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count ) {

	tools::mark_scope marked ( "sun shadow", tools::mark_group::PASS );

	light.shadow_ready = false;

	if ( !light.sun_shadows || ( count <= 0 && !standing ) || !drawer.shadow_pipeline.value )
		return true;

	light.ring_size = stock::min ( light.ring_size, gpu::device_limits ( drawer.on ).texture_2d_most / shadows_across ( light.rings ) );
	holes_begin ( drawer, light );

	if ( !shadows_resize ( drawer, light.ring_size, light.rings ) )
		return false;

	bool any = !drawer.stays.casters.empty ( );
	uint64_t casters = standing ? standing->serial + ( standing->materials.count ( ) > 1 || any ? drawer.loads : 0 ) + holes_batch_key ( drawer, *standing ) + ~light.sees : drawer.loads;
	bool keeps = stays_ready ( drawer, drawer.stays.rings, light.ring_size * drawer.rings_across, light.ring_size * drawer.rings_down );
	const float nowhere [ 3 ] = { };
	ground_state* ground = grounds_turn ( drawer, standing );
	uint64_t blowing = wind_key ( drawer.wind );
	shadow_tile tile;

	tile.color = drawer.shadow_color;
	tile.depth = drawer.shadow_depth;
	tile.size = light.ring_size;
	tile.name = "sun shadow";
	tile.casters = light.sun_casters;

	for ( int32_t c = 0; c < light.rings; c++ ) {

		tile.left = ( c % drawer.rings_across ) * light.ring_size;
		tile.top = ( c / drawer.rings_across ) * light.ring_size;

		float texel = shadows_ring_span ( light, c ) * 2.0f / static_cast < float > ( light.ring_size );
		uint64_t place = shadows_matrix ( light, c, light.shadow_matrices [ c ] );
		float least = c >= MESH_RINGS_NEAR ? texel * SHADOWS_LEAST : 0.0f;
		solid_cut cut;

		batches_cut ( light.shadow_matrices [ c ], nowhere, 1.0f, cut );

		stay_sum sum = stays_sort ( drawer, cut, light.sun_casters, texel, least );
		const uint64_t parts [ 4 ] = { casters, static_cast < uint64_t > ( tile.casters ), place, ground ? grounds_touched ( *ground, cut, light.origin, drawer.ring_keys [ c ] ) ^ ground->looks : 0 };

		if ( ground )
			grounds_moving ( *ground, cut, light.origin, light.sun_casters, texel, least, blowing, sum );

		uint64_t whole = sum.still + sum.moving;

		tile.still = stock::hash_bytes ( &sum.still, 8, stock::hash_bytes ( parts, sizeof ( parts ) ) );
		tile.key = stock::hash_bytes ( &whole, 8, stock::hash_bytes ( parts, sizeof ( parts ) ) );
		tile.movers = sum.movers;
		tile.texel = texel;
		tile.least = least;
		tile.ground = ground;
		tile.layer = keeps ? &drawer.stays.rings : nullptr;
		reaching_sun ( drawer, light, c );

		if ( !shadows_tile ( drawer, list, tile, light.shadow_matrices [ c ], nullptr, light.origin, light.sees, standing, items, count, drawer.ring_keys [ c ] ) )
			return false;

	}

	light.shadow_ready = true;

	return true;

}

gpu::pass_desc graphics::shadows_target ( const mesh_drawer& drawer, const shadow_tile& tile, bool loads ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, tile.color );
	pass.colors [ 0 ].load = loads ? gpu::load_choice::LOAD : gpu::load_choice::CLEAR;
	pass.colors [ 0 ].clear.real [ 0 ] = tile.clear;
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, tile.depth );
	pass.depth.load = pass.colors [ 0 ].load;
	pass.depth.clear.depth = 0.0f;
	pass.left = tile.left;
	pass.top = tile.top;
	pass.width = tile.size;
	pass.height = tile.size;
	pass.name = tile.name;

	return pass;

}

bool graphics::shadows_tile ( mesh_drawer& drawer, gpu::commands list, const shadow_tile& tile, const float* matrix, const float* eye, const double* origin, uint32_t sees, const solid_batch* standing, const mesh_item* items, int32_t count, shadow_kept& held ) {

	if ( reaching_fresh ( drawer, held, tile.key ) )
		return true;

	stay_state& stays = drawer.stays;
	const solid_beyond* beyond = drawer.repeats.cut.beyond;
	bool keeps = stays_wanted ( tile, held );
	bool fine = true;
	ground_part part;

	part.of = tile.ground;
	part.texel = tile.texel;
	part.least = tile.least;
	held.still_asked = tile.still;
	stays.told [ 0 ]++;

	if ( keeps && held.still == tile.still ) {

		fine = stays_copy ( list, tile, true );
		stays.told [ 1 ]++;

	} else if ( keeps ) {

		held.still = 0;
		stays.part = stay_part::STILL;
		drawer.repeats.cut.beyond = nullptr;
		fine = shadows_flakes ( drawer, list, matrix, eye, tile.size, items, count ) && gpu::pass_begin ( list, shadows_target ( drawer, tile, false ) );

		if ( fine ) {

			fine = shadows_casters ( drawer, list, matrix, eye, static_cast < float > ( tile.size ), tile.casters, origin, sees, standing, tile.ground ? &part : nullptr, items, count );
			gpu::pass_end ( list );
			drawer.shadow_draws++;

		}

		fine = fine && stays_copy ( list, tile, false );
		held.still = fine ? tile.still : 0;
		drawer.repeats.cut.beyond = beyond;

	}

	if ( fine && ( !keeps || tile.movers > 0 ) ) {

		stays.part = keeps ? stay_part::MOVING : stay_part::WHOLE;
		part.moving = true;
		part.whole = !keeps;
		fine = shadows_flakes ( drawer, list, matrix, eye, tile.size, items, count ) && gpu::pass_begin ( list, shadows_target ( drawer, tile, keeps ) );

		if ( fine ) {

			fine = shadows_casters ( drawer, list, matrix, eye, static_cast < float > ( tile.size ), tile.casters, origin, sees, standing, tile.ground ? &part : nullptr, items, count );
			gpu::pass_end ( list );
			drawer.shadow_draws++;

		}

	}

	stays.part = stay_part::WHOLE;
	flakes_close ( drawer );

	if ( fine )
		reaching_told ( drawer, held, tile.key );

	drawer.repeats.cut.beyond = nullptr;

	return fine;

}

bool graphics::shadows_flakes ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, int32_t size, const mesh_item* items, int32_t count ) {

	flake_state& state = drawer.eclipse.flakes;

	if ( !flakes_ready ( drawer ) )
		return true;

	if ( !flakes_shadow ( drawer, list, matrix, eye, size, items, count ) )
		return false;

	flakes_open ( drawer, state.rest, flake_way::REST );

	return true;

}

bool graphics::shadows_casters ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, uint32_t casters, const double* origin, uint32_t sees, const solid_batch* standing, const ground_part* part, const mesh_item* items, int32_t count ) {

	float data [ MESH_SHADOW_DRAW_DATA / 4 ] = { };
	gpu::bind_set plain = meshes_plain_set ( drawer, true );

	stock::bytes_copy ( data, matrix, 64 );
	data [ 23 ] = meshes_layers ( casters );
	details_view ( matrix, pixels_high, drawer.detail.error > 0.0f ? DETAILS_SHADOW_TEXELS : 0.0f, drawer.detail.fade, drawer.details );

	if ( eye )
		stock::bytes_copy ( data + 16, eye, 16 );

	for ( int32_t c = 0; c < 3; c++ )
		data [ 24 + c ] = static_cast < float > ( origin [ c ] );

	data [ 27 ] = drawer.holes.time;
	data [ 28 ] = drawer.holes.quality;
	drawer.painting = -1;

	batches_cut ( matrix, data + 16, pixels_high, drawer.repeats.cut );

	bool fine = plain.value && ( !standing || materials_sets ( drawer, *standing, true ) );

	if ( fine && standing ) {

		standing_view kept;

		kept.batch = standing;
		kept.solids = &drawer.solids;
		kept.points = drawer.points;
		kept.indices = drawer.indices;
		kept.materials = &drawer.kept_looks;
		kept.pipelines = &drawer.kept_pipelines;
		kept.origin = origin;
		kept.sees = sees;
		kept.eye = data + 16;
		kept.reach = wind_reach_most ( drawer, *standing );
		kept.pixels_high = pixels_high;
		kept.shadow = true;
		kept.beyond = drawer.repeats.cut.beyond;
		kept.part = part;
		fine = standing_draw ( drawer.standing, list, kept, data );

	}

	fine = fine && gpu::pipeline_set ( list, drawer.shadow_pipeline ) && gpu::draw_data ( list, data, MESH_SHADOW_DRAW_DATA ) && gpu::bind_set_use ( list, 2, plain ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::indices_set ( list, drawer.indices, 0, true );

	return fine && meshes_draw_solids ( drawer, list, items, count, true ) && meshes_draw_files ( drawer, list, items, count, true, MESH_BLEND_OPAQUE ) && sheets_draw ( drawer, list, items, count, true ) && meshes_draw_pictures ( drawer, list, items, count, true ) && reliefs_shadow ( drawer, list, data, items, count ) && meshes_draw_skinned ( drawer, list, data, MESH_SHADOW_DRAW_DATA, gpu::bind_set ( ), items, count, true, MESH_BLEND_OPAQUE );

}

gpu::bind_set graphics::shadows_material ( mesh_drawer& drawer, gpu::texture picture, gpu::buffer values, gpu::sampler filter ) {

	for ( const mesh_shadow_set& one : drawer.shadow_sets )
		if ( one.texture == picture.value && one.values == values.value && one.filter == filter.value )
			return one.set;

	if ( drawer.shadow_sets.count ( ) >= MESH_SHADOW_SETS_MOST ) {

		for ( const mesh_shadow_set& one : drawer.shadow_sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.shadow_sets.clear ( );

	}

	gpu::bind_item items [ 3 ];
	mesh_shadow_set made;

	items [ 0 ].slot = drawer.shadow_picture_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, picture );
	items [ 1 ].slot = drawer.shadow_picture_filter_binding;
	items [ 1 ].filter = filter;
	items [ 2 ].slot = drawer.shadow_values_binding;
	items [ 2 ].data = values;
	items [ 2 ].size = MATERIALS_BUFFER_BYTES;
	made.texture = picture.value;
	made.values = values.value;
	made.filter = filter.value;
	made.set = gpu::bind_set_make ( drawer.on, drawer.shadow_layouts [ 2 ], items, 3 );

	if ( made.set.value )
		drawer.shadow_sets.push ( made );

	return made.set;

}

void graphics::shadows_lamp_matrix ( const mesh_lamp& lamp, int32_t face, float* out ) {

	const stock::vector3 faces [ 6 ] = { { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } };
	stock::vector3 from = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] };
	stock::vector3 toward = face >= 0 && face < 6 ? faces [ face ] : stock::normalize ( stock::vector3 { lamp.toward [ 0 ], lamp.toward [ 1 ], lamp.toward [ 2 ] } );
	stock::vector3 up = stock::abs ( toward.y ) > 0.95f ? stock::vector3 { 0.0f, 0.0f, 1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };
	float field = MESH_LAMP_FACE_FIELD;

	if ( face < 0 )
		field = stock::clamp ( stock::acos ( stock::clamp ( lamp.outer, -1.0f, 1.0f ) ) * 2.0f * MESH_LAMP_SPOT_SPARE, 0.05f, 2.9f );

	stock::matrix4 look = stock::look_at ( from, from + toward, up );
	stock::matrix4 lens = stock::perspective ( field, 1.0f, MESH_LAMP_NEAR, stock::max ( lamp.range, MESH_LAMP_NEAR * 2.0f ) );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( out, &both, 64 );

}

uint64_t graphics::shadows_lamp_key ( const mesh_light& light, const mesh_lamp& lamp, int32_t face ) {

	double place [ 3 ] = { };
	bool spot = lamp.kind == MESH_LAMP_SPOT;
	const float cone [ 5 ] = { lamp.range, spot ? lamp.outer : 0.0f, spot ? lamp.toward [ 0 ] : 0.0f, spot ? lamp.toward [ 1 ] : 0.0f, spot ? lamp.toward [ 2 ] : 0.0f };

	for ( int32_t i = 0; i < 3; i++ )
		place [ i ] = stock::floor ( ( light.origin [ i ] + lamp.position [ i ] ) * MESH_LAMP_PLACE_STEPS + 0.5 );

	return stock::hash_bytes ( place, sizeof ( place ), stock::hash_bytes ( cone, sizeof ( cone ), static_cast < uint64_t > ( spot ? 6 : face ) ) );

}