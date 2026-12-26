#include "graphics/palettes/palettes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::palettes_single_source =
	"[material] texture2d mesh_picture;\n"
	"[material] texture2d mesh_bumps;\n"
	"[material] texture2d mesh_finish;\n"
	"[material] texture2d mesh_glow;\n"
	"[material] texture2d mesh_shade;\n"
	"[material] sampler mesh_picture_filter;\n"
	"\n"
	"float4 look_plain ( float2 uv ) {\n"
	"\treturn sample ( mesh_picture, mesh_picture_filter, uv );\n"
	"}\n"
	"\n"
	"float4 look_color ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( mesh_picture, mesh_picture_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_bumps ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( mesh_bumps, mesh_picture_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float2 look_bumps_size ( ) {\n"
	"\treturn float2 ( size ( mesh_bumps ) );\n"
	"}\n"
	"\n"
	"float4 look_finish ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( mesh_finish, mesh_picture_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_glow ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( mesh_glow, mesh_picture_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_shade ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( mesh_shade, mesh_picture_filter, uv, finer );\n"
	"}\n"
	"\n";

constinit const char* const graphics::palettes_chosen_source =
	"float look_chosen ( float place ) {\n"
	"\treturn min ( place, 1.0 );\n"
	"}\n"
	"\n";

constinit const char* const graphics::palettes_table_source =
	"struct palette_look {\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 tiling;\n"
	"\tfloat4 coat;\n"
	"\tfloat4 cloth;\n"
	"\tfloat4 through;\n"
	"\tfloat4 soft;\n"
	"\tfloat4 glass;\n"
	"\tfloat4 strand;\n"
	"\tfloat4 wind_bend;\n"
	"\tfloat4 wind_phase;\n"
	WIND_NEAR_FIELDS
	"}\n"
	"\n"
	"[material] buffer < palette_look > palette_looks;\n"
	"[material] texture2d palette_pictures [ 5120 ];\n"
	"[material] sampler palette_filter;\n"
	"[own] palette_look mesh_material;\n"
	"[own] uint palette_first;\n"
	"\n"
	"float look_chosen ( float place ) {\n"
	"\tuint which = uint ( place + 0.5 );\n"
	"\tmesh_material = palette_looks [ which ];\n"
	"\tpalette_first = which * 5u;\n"
	"\treturn place;\n"
	"}\n"
	"\n"
	"float4 look_plain ( float2 uv ) {\n"
	"\treturn sample ( palette_pictures [ palette_first ], palette_filter, uv );\n"
	"}\n"
	"\n"
	"float4 look_color ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( palette_pictures [ palette_first ], palette_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_bumps ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( palette_pictures [ palette_first + 1u ], palette_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float2 look_bumps_size ( ) {\n"
	"\treturn float2 ( size ( palette_pictures [ palette_first + 1u ] ) );\n"
	"}\n"
	"\n"
	"float4 look_finish ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( palette_pictures [ palette_first + 2u ], palette_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_glow ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( palette_pictures [ palette_first + 3u ], palette_filter, uv, finer );\n"
	"}\n"
	"\n"
	"float4 look_shade ( float2 uv, float finer ) {\n"
	"\treturn sample_bias ( palette_pictures [ palette_first + 4u ], palette_filter, uv, finer );\n"
	"}\n"
	"\n"
	WIND_NEAR_CODE;

constinit const char* const graphics::palettes_pixel_source =
	"\n"
	"\n"
	"pixel mesh_shown palette_pixel ( mesh_to_pixel from ) {\n"
	"\tmesh_to_pixel worn = from;\n"
	"\tworn.finish.z = min ( look_chosen ( from.finish.z ), 1.0 );\n"
	"\tuint covered;\n"
	"\tfloat4 color = mesh_surface_over ( worn, mesh_samples ( ), covered );\n"
	"\tmesh_shown out = mixing_shown ( color, from.world - mesh_camera.eye.xyz );\n"
	"\tout.covered = covered;\n"
	"\treturn out;\n"
	"}";

bool graphics::palettes_begin ( mesh_drawer& drawer, gpu::format color, gpu::format depth ) {

	palette_state& state = drawer.palettes;

	if ( !gpu::device_features ( drawer.on ).bindless )
		return true;

	shade::result vertex_code;
	shade::result pixel_code;
	stock::writer pixel_source;
	stock::text vertex_source = stock::writer ( ).add ( palettes_table_source ).add ( wind_source ).add ( standing_mesh_source ).take ( );

	pixel_source.add ( palettes_table_source );
	meshes_source_shared ( pixel_source, meeting_plain_source );
	pixel_source.add ( palettes_pixel_source );

	if ( !shaders_compile ( vertex_source.get ( ), "standing_vertex", vertex_code, drawer.problem ) || !shaders_compile ( pixel_source.get ( ), "palette_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::bind_layout made [ 4 ];

	state.vertex = shaders_make ( drawer.on, vertex_code );
	state.pixel = shaders_make ( drawer.on, pixel_code );

	bool fine = shaders_layouts ( drawer.on, stages, 2, made ) && state.vertex.value && state.pixel.value;

	for ( int32_t i = 0; i < 4; i++ )
		if ( i != 2 )
			gpu::bind_layout_destroy ( drawer.on, made [ i ] );

	state.layout = made [ 2 ];

	if ( !fine ) {

		drawer.problem = stock::text ( "the shared material shaders or their layout could not be made" );

		return false;

	}

	state.looks_slot = shaders_binding ( pixel_code.reflect, "palette_looks" );
	state.pictures_slot = shaders_binding ( pixel_code.reflect, "palette_pictures" );
	state.filter_slot = shaders_binding ( pixel_code.reflect, "palette_filter" );

	gpu::pipeline_desc desc;

	desc.vertex = state.vertex;
	desc.pixel = state.pixel;
	desc.layout_count = 4;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.layouts [ 2 ] = state.layout;
	desc.layouts [ 3 ] = drawer.standing.layout;
	desc.draw_data_size = STANDING_MESH_DRAW_DATA;
	standing_streams ( desc );
	desc.colors [ 0 ] = color;
	desc.depth = depth;
	desc.name = "kept meshes of many materials";
	state.mesh.desc = desc;
	state.ready = true;

	return true;

}

void graphics::palettes_end ( mesh_drawer& drawer ) {

	palette_state& state = drawer.palettes;

	if ( gpu::device_valid ( drawer.on ) ) {

		for ( palette_store& store : state.stores ) {

			gpu::bind_set_destroy ( drawer.on, store.set );
			gpu::buffer_destroy ( drawer.on, store.values );

		}

		sampling_drop ( drawer.on, state.mesh );
		gpu::shader_destroy ( drawer.on, state.vertex );
		gpu::shader_destroy ( drawer.on, state.pixel );
		gpu::bind_layout_destroy ( drawer.on, state.layout );

	}

	state = palette_state ( );

}

graphics::palette_store* graphics::palettes_find ( palette_state& state, const solid_batch& of ) {

	for ( palette_store& store : state.stores )
		if ( store.batch == of.serial && store.values.value )
			return &store;

	return nullptr;

}

bool graphics::palettes_send ( mesh_drawer& drawer, gpu::commands list, const solid_batch& of ) {

	palette_state& state = drawer.palettes;
	int32_t count = of.materials.count ( );

	if ( !state.ready || count < 2 || count > PALETTES_LOOKS_MOST )
		return true;

	palette_store* store = palettes_find ( state, of );

	if ( !store ) {

		store = &state.stores [ 0 ];

		for ( palette_store& other : state.stores )
			if ( other.frame < store->frame )
				store = &other;

		store->batch = of.serial;
		store->sent = 0;

	}

	store->frame = gpu::frame_number ( drawer.on );

	if ( count > store->room ) {

		gpu::buffer_desc desc;

		gpu::bind_set_destroy ( drawer.on, store->set );
		gpu::buffer_destroy ( drawer.on, store->values );
		store->set = gpu::bind_set ( );
		store->sent = 0;
		store->room = stock::min ( stock::max ( stock::max ( count, store->room * 2 ), PALETTES_ROOM_LEAST ), PALETTES_LOOKS_MOST );
		desc.size = static_cast < int64_t > ( store->room ) * MATERIALS_BUFFER_BYTES;
		desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
		desc.name = "kept materials";
		store->values = gpu::buffer_make ( drawer.on, desc );

		if ( !store->values.value ) {

			store->room = 0;

			return false;

		}

	}

	state.sending.clear ( );

	for ( int32_t m = 0; m < count; m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, of.materials [ m ] ) : nullptr;

		state.sending.push ( look ? look->told : material_buffer ( ) );

	}

	int64_t size = static_cast < int64_t > ( count ) * MATERIALS_BUFFER_BYTES;
	uint64_t key = stock::hash_bytes ( state.sending.data ( ), size );

	store->count = count;

	if ( key == store->sent )
		return true;

	store->sent = key;
	state.looks_sent += count;

	return gpu::upload_to_buffer ( list, store->values, 0, state.sending.data ( ), size );

}

int32_t graphics::palettes_merge ( mesh_drawer& drawer, const solid_batch& of ) {

	palette_state& state = drawer.palettes;
	gpu::pipeline plain = drawer.kept_pipelines [ 0 ];
	int32_t found = 0;

	state.merged.clear ( );

	for ( int32_t m = 0; m < drawer.kept_looks.count ( ); m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, of.materials [ m ] ) : nullptr;
		bool plainly = !look || picturing_filter ( drawer, look->pictures [ 0 ], look->look.edges == models::material_edges::CLAMP, false ).value == drawer.picture_filter.value;
		bool merges = plainly && drawer.kept_looks [ m ].value && drawer.kept_pipelines [ m ].value == plain.value;

		state.merged.push ( merges );

		if ( merges )
			found++;

	}

	return found;

}

gpu::bind_set graphics::palettes_set ( mesh_drawer& drawer, const solid_batch& of ) {

	palette_state& state = drawer.palettes;
	palette_store* store = state.ready && !state.apart && drawer.rules.wants ( cull_rule::SHARED ) ? palettes_find ( state, of ) : nullptr;

	if ( !store || store->count != of.materials.count ( ) || palettes_merge ( drawer, of ) < 2 )
		return gpu::bind_set ( );

	bool same = store->set.value && store->filter == drawer.picture_filter.value && store->pictures.count ( ) == store->count * MESH_MATERIAL_PICTURES;

	state.views.clear ( );

	for ( int32_t m = 0; m < store->count; m++ ) {

		gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

		materials_pictures ( drawer, m > 0 && state.merged [ m ] ? materials_find ( drawer, of.materials [ m ] ) : nullptr, pictures );

		for ( const gpu::texture& picture : pictures ) {

			gpu::view seen = gpu::texture_view ( drawer.on, picture );

			same = same && store->pictures [ state.views.count ( ) ] == seen.value;
			state.views.push ( seen );

		}

	}

	if ( same )
		return store->set;

	gpu::bind_item items [ 2 ];

	items [ 0 ].slot = state.looks_slot;
	items [ 0 ].data = store->values;
	items [ 0 ].size = static_cast < int64_t > ( store->room ) * MATERIALS_BUFFER_BYTES;
	items [ 1 ].slot = state.filter_slot;
	items [ 1 ].filter = drawer.picture_filter;
	gpu::bind_set_destroy ( drawer.on, store->set );
	store->set = gpu::bind_set_make ( drawer.on, state.layout, items, 2 );
	store->pictures.clear ( );
	store->filter = drawer.picture_filter.value;
	state.sets_made++;

	bool fine = store->set.value != 0;

	for ( int32_t i = 0; fine && i < state.views.count ( ); i++ ) {

		fine = gpu::bind_table_put ( drawer.on, store->set, state.pictures_slot, i, state.views [ i ] );
		store->pictures.push ( state.views [ i ].value );

	}

	if ( !fine ) {

		gpu::bind_set_destroy ( drawer.on, store->set );
		store->set = gpu::bind_set ( );

	}

	return store->set;

}