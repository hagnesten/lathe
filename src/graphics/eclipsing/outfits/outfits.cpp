#include "graphics/eclipsing/outfits/outfits.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::outfits_source =
	"\n"
	"vertex mesh_to_pixel outfit_vertex ( mesh_point point, mesh_instance from, mesh_tint tint, uint at : vertex_index ) {\n"
	"\tlook_chosen ( from.fill.x );\n"
	"\tmesh_to_pixel out = mesh_placed ( point, from );\n"
	"\tout.tint = tint.share;\n"
	"\tout.baked = mesh_baked_at ( from.lit, at );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel mesh_shown outfit_pixel ( mesh_to_pixel from ) {\n"
	"\tmesh_to_pixel worn = from;\n"
	"\tlook_chosen ( from.fill.x );\n"
	"\tworn.fill.x = 0.0;\n"
	"\tuint covered;\n"
	"\tfloat4 color = mesh_surface_over ( worn, mesh_samples ( ), covered );\n"
	"\tmesh_shown out = mixing_shown ( color, from.world - mesh_camera.eye.xyz );\n"
	"\tout.covered = covered;\n"
	"\treturn out;\n"
	"}";

bool graphics::outfits_begin ( mesh_drawer& drawer, stock::text& problem ) {

	outfit_state& state = drawer.eclipse.outfits;

	if ( !drawer.palettes.ready )
		return true;

	shade::result vertex_code;
	shade::result pixel_code;
	stock::writer source;

	source.add ( palettes_table_source );
	meshes_source_shared ( source, meeting_plain_source );
	source.add ( outfits_source );

	if ( !shaders_compile ( source.get ( ), "outfit_vertex", vertex_code, problem ) || !shaders_compile ( source.get ( ), "outfit_pixel", pixel_code, problem ) )
		return false;

	state.vertex = shaders_make ( drawer.on, vertex_code );
	state.pixel = shaders_make ( drawer.on, pixel_code );
	state.mesh.desc = drawer.opaque.desc;
	state.mesh.desc.vertex = state.vertex;
	state.mesh.desc.pixel = state.pixel;
	state.mesh.desc.layouts [ 2 ] = drawer.palettes.layout;
	state.mesh.desc.name = "models of many materials";
	state.ready = state.vertex.value && state.pixel.value;

	return state.ready;

}

void graphics::outfits_end ( gpu::device on, outfit_state& state ) {

	if ( gpu::device_valid ( on ) ) {

		for ( outfit_store& store : state.stores ) {

			gpu::bind_set_destroy ( on, store.set );
			gpu::buffer_destroy ( on, store.values );

		}

		sampling_drop ( on, state.mesh );
		gpu::shader_destroy ( on, state.vertex );
		gpu::shader_destroy ( on, state.pixel );

	}

	state = outfit_state ( );

}

bool graphics::outfits_plain ( const mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of ) {

	const mesh_item& item = items [ of.item ];

	if ( of.slot < 0 || of.paint >= 0 || of.thin >= 0 || item.liquid )
		return false;

	const material_slot* look = materials_find ( drawer, item.material );

	return !look || picturing_filter ( drawer, look->pictures [ 0 ], look->look.edges == models::material_edges::CLAMP, false ).value == drawer.picture_filter.value;

}

bool graphics::outfits_beside ( const repeat_draw& a, const repeat_draw& b ) {

	return a.slot == b.slot && a.points.value == b.points.value && a.points_at == b.points_at;

}

int32_t graphics::outfits_look ( mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of ) {

	outfit_state& state = drawer.eclipse.outfits;
	int32_t size = state.places.count ( );
	int32_t at = static_cast < int32_t > ( stock::hash_bytes ( &of.look.value, sizeof ( of.look.value ) ) & static_cast < uint64_t > ( size - 1 ) );

	while ( state.places [ at ] >= 0 && state.named [ state.places [ at ] ] != of.look.value )
		at = ( at + 1 ) & ( size - 1 );

	if ( state.places [ at ] >= 0 )
		return state.places [ at ];

	if ( state.named.count ( ) >= PALETTES_LOOKS_MOST )
		return -1;

	const material_slot* look = materials_find ( drawer, items [ of.item ].material );
	gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

	if ( look )
		materials_pictures ( drawer, look, pictures );
	else
		meshes_part_pictures ( drawer, drawer.files [ of.slot ], drawer.files [ of.slot ].parts [ of.part ], pictures );

	for ( const gpu::texture& picture : pictures )
		state.views.push ( gpu::texture_view ( drawer.on, picture ) );

	state.places [ at ] = state.named.count ( );
	state.named.push ( of.look.value );
	state.sending.push ( look ? look->told : material_buffer ( ) );

	return state.places [ at ];

}

void graphics::outfits_gather ( mesh_drawer& drawer, const mesh_item* items, const repeat_state& groups ) {

	outfit_state& state = drawer.eclipse.outfits;
	int32_t count = groups.groups.count ( );
	int32_t size = 64;

	state.set = gpu::bind_set ( );
	state.runs.fill ( count, 1 );
	state.looks.fill ( count, -1 );

	if ( !state.ready || !drawer.rules.wants ( cull_rule::SHARED ) || drawer.meeting != meeting_kind::NONE )
		return;

	while ( size < count * 2 )
		size *= 2;

	state.places.fill ( size, -1 );
	state.named.clear ( );
	state.views.clear ( );
	state.sending.clear ( );

	for ( int32_t g = 0; g < count; ) {

		const repeat_draw& first = groups.draws [ groups.groups [ g ].first ];
		int32_t end = g + 1;

		if ( outfits_plain ( drawer, items, first ) )
			while ( end < count && outfits_beside ( first, groups.draws [ groups.groups [ end ].first ] ) && outfits_plain ( drawer, items, groups.draws [ groups.groups [ end ].first ] ) )
				end++;

		bool fits = end - g > 1;

		for ( int32_t i = g; fits && i < end; i++ ) {

			state.looks [ i ] = outfits_look ( drawer, items, groups.draws [ groups.groups [ i ].first ] );
			fits = state.looks [ i ] >= 0;

		}

		if ( fits )
			state.runs [ g ] = end - g;
		else
			for ( int32_t i = g; i < end; i++ )
				state.looks [ i ] = -1;

		g = end;

	}

}

bool graphics::outfits_send ( mesh_drawer& drawer, gpu::commands list ) {

	outfit_state& state = drawer.eclipse.outfits;
	int32_t count = state.sending.count ( );

	if ( !state.ready || !drawer.rules.wants ( cull_rule::SHARED ) || count == 0 )
		return true;

	int64_t size = static_cast < int64_t > ( count ) * MATERIALS_BUFFER_BYTES;
	const uint64_t parts [ 3 ] = { stock::hash_bytes ( state.sending.data ( ), size ), stock::hash_bytes ( state.views.data ( ), static_cast < int64_t > ( state.views.count ( ) ) * static_cast < int64_t > ( sizeof ( gpu::view ) ) ), drawer.picture_filter.value };
	uint64_t key = stock::hash_bytes ( parts, sizeof ( parts ) );
	uint64_t now = gpu::frame_number ( drawer.on );
	outfit_store* store = &state.stores [ 0 ];

	for ( outfit_store& one : state.stores ) {

		if ( one.set.value && one.key == key ) {

			one.frame = now;
			state.set = one.set;

			return true;

		}

		if ( one.frame < store->frame )
			store = &one;

	}

	gpu::bind_set_destroy ( drawer.on, store->set );
	store->set = gpu::bind_set ( );
	store->frame = now;
	store->key = key;

	if ( count > store->room ) {

		gpu::buffer_desc desc;

		gpu::buffer_destroy ( drawer.on, store->values );
		store->room = stock::min ( stock::max ( stock::max ( count, store->room * 2 ), PALETTES_ROOM_LEAST ), PALETTES_LOOKS_MOST );
		desc.size = static_cast < int64_t > ( store->room ) * MATERIALS_BUFFER_BYTES;
		desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
		desc.name = "materials of models";
		store->values = gpu::buffer_make ( drawer.on, desc );

		if ( !store->values.value ) {

			store->room = 0;

			return false;

		}

	}

	gpu::bind_item items [ 2 ];

	items [ 0 ].slot = drawer.palettes.looks_slot;
	items [ 0 ].data = store->values;
	items [ 0 ].size = static_cast < int64_t > ( store->room ) * MATERIALS_BUFFER_BYTES;
	items [ 1 ].slot = drawer.palettes.filter_slot;
	items [ 1 ].filter = drawer.picture_filter;
	store->set = gpu::bind_set_make ( drawer.on, drawer.palettes.layout, items, 2 );

	bool fine = store->set.value && gpu::upload_to_buffer ( list, store->values, 0, state.sending.data ( ), size );

	for ( int32_t i = 0; fine && i < state.views.count ( ); i++ )
		fine = gpu::bind_table_put ( drawer.on, store->set, drawer.palettes.pictures_slot, i, state.views [ i ] );

	if ( !fine ) {

		gpu::bind_set_destroy ( drawer.on, store->set );
		store->set = gpu::bind_set ( );

	}

	state.set = store->set;

	return fine;

}

bool graphics::outfits_use ( mesh_drawer& drawer, gpu::commands list ) {

	outfit_state& state = drawer.eclipse.outfits;

	if ( drawer.painting == OUTFITS_PAINTING )
		return true;

	drawer.painting = OUTFITS_PAINTING;

	return gpu::pipeline_set ( list, sampling_take ( drawer.on, state.mesh, drawer.samples, drawer.way ) ) && gpu::bind_set_use ( list, 2, state.set );

}