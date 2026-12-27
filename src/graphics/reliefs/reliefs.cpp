#include "graphics/reliefs/reliefs.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/panels/panels.h"
#include "graphics/softness/softness.h"
#include "graphics/layering/layering.h"
#include "graphics/lobes/lobes.h"
#include "graphics/facings/facings.h"
#include "graphics/mixing/mixing.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "graphics/shading/shading.h"
#include "graphics/traced/sources/sources.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::relief_card_source =
	"\n"
	"\n"
	"struct relief_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 world;\n"
	"\tfloat3 across;\n"
	"\tfloat3 up;\n"
	"\tfloat3 front;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 color;\n"
	"\tfloat4 finish;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 deep;\n"
	"\tfloat2 lit;\n"
	"}\n"
	"\n"
	"struct relief_card_to_screen {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 gloss : target1;\n"
	"}\n"
	"\n"
	"struct relief_to_screen {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 gloss : target1;\n"
	"\tfloat depth : depth;\n"
	"}\n"
	"\n"
	"float3 relief_moved ( relief_to_pixel from, float3 world, float deep ) {\n"
	"\tfloat reach;\n"
	"\tfloat3 ray = mesh_ray ( world, reach );\n"
	"\tfloat slope = -dot ( ray, normalize ( from.front ) );\n"
	"\tslope = slope < 0 ? min ( slope, -0.1 ) : max ( slope, 0.1 );\n"
	"\treturn world + ray * max ( deep / slope, -0.95 * reach );\n"
	"}\n"
	"\n"
	"float3 relief_middle ( relief_to_pixel from ) {\n"
	"\tif ( from.deep.w < 0.5 )\n"
	"\t\treturn from.world;\n"
	"\tfloat2 cells = float2 ( size ( mesh_picture ) );\n"
	"\tfloat2 gap = ( floor ( from.uv * cells ) + 0.5 ) / cells - from.uv;\n"
	"\treturn from.world + from.across * gap.x - from.up * gap.y;\n"
	"}\n"
	"\n"
	"float4 relief_lit ( relief_to_pixel from, float3 world, out float4 gloss ) {\n"
	"\tmesh_to_pixel seen;\n"
	"\tfloat hand = dot ( cross ( from.front, from.across ), from.up ) < 0 ? -1.0 : 1.0;\n"
	"\tseen.position = from.position;\n"
	"\tseen.normal = from.front;\n"
	"\tseen.world = world;\n"
	"\tseen.color = from.color;\n"
	"\tseen.uv = from.uv;\n"
	"\tseen.finish = from.finish;\n"
	"\tseen.tangent = float4 ( from.across, hand );\n"
	"\tseen.glow = from.glow;\n"
	"\tseen.own = float4 ( 0, 0, 0, 0 );\n"
	"\tseen.fill = float4 ( 0, 0, 0, 0 );\n"
	"\tseen.top = float4 ( 0, 0, 0, 0 );\n"
	"\tseen.lit = from.lit;\n"
	"\tseen.tint = float4 ( 1, 1, 1, 1 );\n"
	"\tuint covered;\n"
	"\treturn mesh_surface_over ( seen, 1u, covered, gloss );\n"
	"}\n"
	"\n"
	"vertex relief_to_pixel relief_vertex ( mesh_point point, mesh_instance from ) {\n"
	"\trelief_to_pixel out;\n"
	"\tout.world = from.across.xyz * point.position.x + from.up.xyz * point.position.y + from.forward.xyz * point.position.z + from.place.xyz;\n"
	"\tout.position = mesh_camera.view_projection * float4 ( out.world, 1 );\n"
	"\tout.across = from.across.xyz;\n"
	"\tout.up = from.up.xyz;\n"
	"\tout.front = from.forward.xyz;\n"
	"\tout.uv = point.uv;\n"
	"\tout.color = from.color;\n"
	"\tout.finish = from.surface;\n"
	"\tout.glow = from.glow;\n"
	"\tout.deep = float4 ( from.across.w, from.up.w, from.forward.w, from.place.w );\n"
	"\tout.lit = from.lit.xy;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel relief_card_to_screen relief_card_pixel ( relief_to_pixel from ) {\n"
	"\trelief_card_to_screen out;\n"
	"\tfloat4 gloss;\n"
	"\tout.color = relief_lit ( from, from.world, gloss );\n"
	"\tout.gloss = gloss;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel relief_to_screen relief_deep_pixel ( relief_to_pixel from ) {\n"
	"\trelief_to_screen out;\n"
	"\tfloat reach;\n"
	"\tbool behind = dot ( mesh_ray ( from.world, reach ), from.front ) > 0;\n"
	"\tfloat deep = lerp ( from.deep.x, from.deep.y, sample_level ( mesh_shade, mesh_picture_filter, from.uv, 0 ).r );\n"
	"\tif ( behind )\n"
	"\t\tdeep += from.deep.z;\n"
	"\tfloat4 placed = mesh_camera.view_projection * float4 ( relief_moved ( from, from.world, deep ), 1 );\n"
	"\tfloat4 gloss;\n"
	"\tout.color = relief_lit ( from, relief_moved ( from, relief_middle ( from ), deep ), gloss );\n"
	"\tout.gloss = gloss;\n"
	"\tout.depth = clamp ( placed.z / placed.w, 0.0, 1.0 );\n"
	"\treturn out;\n"
	"}";

constinit const char* const graphics::relief_shadow_source =
	"struct relief_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct relief_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 lit;\n"
	"}\n"
	"\n"
	"[draw] uniform shadow_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"\tfloat4 origin;\n"
	"}\n"
	"\n"
	"[material] texture2d relief_picture;\n"
	"[material] texture2d relief_depths;\n"
	"[material] sampler relief_filter;\n"
	"\n"
	"const int RELIEF_STEPS = 48;\n"
	"const int RELIEF_HALVINGS = 6;\n"
	"\n"
	"struct relief_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 world;\n"
	"\tfloat3 across;\n"
	"\tfloat3 up;\n"
	"\tfloat3 front;\n"
	"\tfloat3 place;\n"
	"\tfloat4 knobs;\n"
	"\tfloat alpha;\n"
	"}\n"
	"\n"
	"struct relief_to_shadow {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat depth : depth;\n"
	"}\n"
	"\n"
	"float relief_under ( relief_to_pixel from, float3 at, out bool solid ) {\n"
	"\tfloat2 uv = float2 ( at.x + 0.5, 0.5 - at.y );\n"
	"\tfloat top = -lerp ( from.knobs.x, from.knobs.y, sample_level ( relief_depths, relief_filter, uv, 0 ).r );\n"
	"\tsolid = sample_level ( relief_picture, relief_filter, uv, 0 ).a * from.alpha >= from.knobs.w;\n"
	"\treturn top - at.z;\n"
	"}\n"
	"\n"
	"float relief_step ( relief_to_pixel from, float3 at ) {\n"
	"\tfloat2 cell = 1.0 / float2 ( size ( relief_depths ) );\n"
	"\tfloat deepest = 0;\n"
	"\tfor ( int k = 0; k < 4; k++ ) {\n"
	"\t\tfloat side = float ( ( k & 1 ) * 2 - 1 );\n"
	"\t\tfloat3 beside = at + ( k < 2 ? float3 ( side * cell.x, 0, 0 ) : float3 ( 0, side * cell.y, 0 ) );\n"
	"\t\tbool solid;\n"
	"\t\tfloat under = relief_under ( from, beside, solid );\n"
	"\t\tif ( solid )\n"
	"\t\t\tdeepest = max ( deepest, -under );\n"
	"\t}\n"
	"\treturn deepest;\n"
	"}\n"
	"\n"
	"vertex relief_to_pixel relief_shadow_vertex ( relief_point point, relief_instance from ) {\n"
	"\trelief_to_pixel out;\n"
	"\tfloat low = -max ( from.surface.x, from.surface.y ) - from.surface.z;\n"
	"\tfloat high = -min ( from.surface.x, from.surface.y );\n"
	"\tfloat3 front = normalize ( from.forward.xyz );\n"
	"\tfloat3 world = from.place.xyz + from.across.xyz * point.position.x + from.up.xyz * point.position.y + front * lerp ( low, high, point.position.z + 0.5 );\n"
	"\tout.position = shadow_camera.view_projection * float4 ( world, 1 );\n"
	"\tout.world = world;\n"
	"\tout.across = from.across.xyz;\n"
	"\tout.up = from.up.xyz;\n"
	"\tout.front = front;\n"
	"\tout.place = from.place.xyz;\n"
	"\tout.knobs = from.surface;\n"
	"\tout.alpha = from.color.a;\n"
	"\tif ( ( uint ( from.lit.x + 0.5 ) & uint ( shadow_camera.origin.w ) ) == 0u )\n"
	"\t\tout.position = float4 ( 0, 0, -1, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel relief_to_shadow relief_shadow_pixel ( relief_to_pixel from ) {\n"
	"\trelief_to_shadow out;\n"
	"\tfloat4x4 lens = shadow_camera.view_projection;\n"
	"\tbool lamp = shadow_camera.eye.w > 0;\n"
	"\tfloat3 away = lamp ? from.world - shadow_camera.eye.xyz : -float3 ( lens [ 0 ].z, lens [ 1 ].z, lens [ 2 ].z );\n"
	"\tfloat reach = max ( length ( away ), 0.0000001 );\n"
	"\tfloat3 ray = away / reach;\n"
	"\tfloat3 gap = from.world - from.place;\n"
	"\tfloat wide = max ( dot ( from.across, from.across ), 0.0000001 );\n"
	"\tfloat high = max ( dot ( from.up, from.up ), 0.0000001 );\n"
	"\tfloat3 start = float3 ( dot ( gap, from.across ) / wide, dot ( gap, from.up ) / high, dot ( gap, from.front ) );\n"
	"\tfloat3 along = float3 ( dot ( ray, from.across ) / wide, dot ( ray, from.up ) / high, dot ( ray, from.front ) );\n"
	"\talong.x = abs ( along.x ) < 0.000001 ? 0.000001 : along.x;\n"
	"\talong.y = abs ( along.y ) < 0.000001 ? 0.000001 : along.y;\n"
	"\talong.z = abs ( along.z ) < 0.000001 ? 0.000001 : along.z;\n"
	"\tfloat3 least = float3 ( -0.5, -0.5, -max ( from.knobs.x, from.knobs.y ) - from.knobs.z );\n"
	"\tfloat3 most = float3 ( 0.5, 0.5, -min ( from.knobs.x, from.knobs.y ) );\n"
	"\tfloat3 one = ( least - start ) / along;\n"
	"\tfloat3 two = ( most - start ) / along;\n"
	"\tfloat3 first = min ( one, two );\n"
	"\tfloat3 last = max ( one, two );\n"
	"\tfloat enter = max ( first.x, max ( first.y, first.z ) );\n"
	"\tfloat leave = min ( last.x, min ( last.y, last.z ) );\n"
	"\tif ( lamp )\n"
	"\t\tenter = max ( enter, -reach );\n"
	"\tif ( leave <= enter || leave + enter > 0 )\n"
	"\t\tdiscard;\n"
	"\tfloat pace = ( leave - enter ) / float ( RELIEF_STEPS );\n"
	"\tfloat found = 0;\n"
	"\tfloat before = 0;\n"
	"\tfloat above = 0;\n"
	"\tbool open = false;\n"
	"\tbool hit = false;\n"
	"\tfor ( int k = 0; k <= RELIEF_STEPS; k++ ) {\n"
	"\t\tfloat t = enter + pace * float ( k );\n"
	"\t\tbool solid;\n"
	"\t\tfloat3 at = start + along * t;\n"
	"\t\tfloat under = relief_under ( from, at, solid );\n"
	"\t\tfloat top = under + at.z;\n"
	"\t\tbool crossed = open && under > from.knobs.z && abs ( top - above ) < from.knobs.z + abs ( along.z ) * pace;\n"
	"\t\tif ( solid && under >= 0 && ( under <= from.knobs.z || crossed ) ) {\n"
	"\t\t\tfound = t;\n"
	"\t\t\tbefore = k > 0 ? t - pace : t;\n"
	"\t\t\thit = true;\n"
	"\t\t\tbreak;\n"
	"\t\t}\n"
	"\t\topen = solid && under < 0;\n"
	"\t\tabove = top;\n"
	"\t}\n"
	"\tif ( !hit )\n"
	"\t\tdiscard;\n"
	"\tfor ( int k = 0; k < RELIEF_HALVINGS; k++ ) {\n"
	"\t\tfloat t = ( before + found ) * 0.5;\n"
	"\t\tbool solid;\n"
	"\t\tfloat under = relief_under ( from, start + along * t, solid );\n"
	"\t\tif ( solid && under >= 0 )\n"
	"\t\t\tfound = t;\n"
	"\t\telse\n"
	"\t\t\tbefore = t;\n"
	"\t}\n"
	"\tfloat spare = relief_step ( from, start + along * found );\n"
	"\tfloat3 spot = from.world + ray * min ( found + min ( spare, from.knobs.z ) / max ( abs ( along.z ), 0.2 ), leave );\n"
	"\tfloat4 placed = lens * float4 ( spot, 1 );\n"
	"\tout.depth = clamp ( placed.z / placed.w, 0.0, 1.0 );\n"
	"\tout.color = float4 ( lamp ? length ( spot - shadow_camera.eye.xyz ) * shadow_camera.eye.w : out.depth, 0, 0, 1 );\n"
	"\treturn out;\n"
	"}";

bool graphics::reliefs_item ( const mesh_item& item ) {

	return item.shape == solid::CARD && item.blend == MESH_BLEND_OPAQUE && !item.picture.empty ( ) && ( item.crisp || !item.bumps.empty ( ) || !item.depths.empty ( ) );

}

bool graphics::reliefs_deep ( const mesh_drawer& drawer, const mesh_item& item ) {

	return !item.depths.empty ( ) && reliefs_item ( item ) && picturing_found ( drawer, item.depths, false ).value != 0;

}

void graphics::reliefs_streams ( gpu::pipeline_desc& desc ) {

	const gpu::vertex_format point [ 4 ] = { gpu::vertex_format::FLOAT3, gpu::vertex_format::FLOAT3, gpu::vertex_format::FLOAT2, gpu::vertex_format::FLOAT4 };
	const int32_t places [ 4 ] = { 0, 12, 24, 32 };

	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;

	for ( int32_t i = 0; i < 4; i++ )
		desc.attributes [ i ] = gpu::vertex_attribute { i, 0, point [ i ], places [ i ] };

	for ( int32_t i = 4; i < desc.attribute_count; i++ )
		desc.attributes [ i ] = gpu::vertex_attribute { i, 1, gpu::vertex_format::FLOAT4, ( i - 4 ) * 16 };

	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.color_count = 1;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;

}

bool graphics::reliefs_cards_begin ( mesh_drawer& drawer ) {

	relief_state& kept = drawer.reliefs;
	stock::text source ( stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( details_source ).add ( panels_shader_source ).add ( paints_surface_source ).add ( paints_plain_source ).add ( layering_plain_source ).add ( lobes_plain_source ).add ( softness_source ).add ( mirrors_source ).add ( fogs_share_source ).add ( fogs_source ).add ( reveals_source ).add ( facings_source ).add ( mixing_source ).add ( palettes_single_source ).add ( mesh_shader_source ).add ( meeting_plain_source ).add ( liquids_plain_source ).add ( relief_card_source ).get ( ) );
	shade::result vertex_code;
	shade::result card_code;
	shade::result deep_code;

	if ( !shaders_compile ( source.get ( ), "relief_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "relief_card_pixel", card_code, drawer.problem ) || !shaders_compile ( source.get ( ), "relief_deep_pixel", deep_code, drawer.problem ) )
		return false;

	gpu::pipeline_desc desc;

	kept.vertex = shaders_make ( drawer.on, vertex_code );
	kept.card_pixel = shaders_make ( drawer.on, card_code );
	kept.deep_pixel = shaders_make ( drawer.on, deep_code );
	desc.vertex = kept.vertex;
	desc.pixel = kept.card_pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = MESH_DRAW_DATA;
	desc.attribute_count = 15;
	reliefs_streams ( desc );
	desc.colors [ 0 ] = kept.color;
	desc.depth = kept.depth;
	desc.name = "relief cards";
	kept.card.desc = desc;
	desc.pixel = kept.deep_pixel;
	desc.name = "reliefs";
	kept.deep.desc = desc;

	return sampling_take ( drawer.on, kept.card, drawer.samples ).value && sampling_take ( drawer.on, kept.deep, drawer.samples ).value;

}

bool graphics::reliefs_shadows_begin ( mesh_drawer& drawer ) {

	relief_state& kept = drawer.reliefs;
	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( relief_shadow_source, "relief_shadow_vertex", vertex_code, drawer.problem ) || !shaders_compile ( relief_shadow_source, "relief_shadow_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	kept.shadow_vertex = shaders_make ( drawer.on, vertex_code );
	kept.shadow_pixel = shaders_make ( drawer.on, pixel_code );

	if ( !shaders_layouts ( drawer.on, stages, 2, kept.shadow_layouts ) )
		return false;

	kept.shadow_bindings [ 0 ] = shaders_binding ( pixel_code.reflect, "relief_picture" );
	kept.shadow_bindings [ 1 ] = shaders_binding ( pixel_code.reflect, "relief_depths" );
	kept.shadow_filter_binding = shaders_binding ( pixel_code.reflect, "relief_filter" );
	desc.vertex = kept.shadow_vertex;
	desc.pixel = kept.shadow_pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = kept.shadow_layouts [ i ];

	desc.draw_data_size = MESH_SHADOW_DRAW_DATA;
	desc.attribute_count = 10;
	reliefs_streams ( desc );
	desc.attributes [ 10 ] = gpu::vertex_attribute { 10, 1, gpu::vertex_format::FLOAT4, 160 };
	desc.attribute_count = 11;
	desc.colors [ 0 ] = gpu::format::R32_FLOAT;
	desc.depth = gpu::format::D32_FLOAT;
	desc.name = "relief shadows";
	kept.shadow = gpu::pipeline_make ( drawer.on, desc );

	return kept.shadow.value != 0;

}

bool graphics::reliefs_ready ( mesh_drawer& drawer ) {

	relief_state& kept = drawer.reliefs;

	if ( kept.ready || kept.failed )
		return kept.ready;

	gpu::sampler_desc filter;

	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.w = gpu::address::CLAMP;
	filter.name = "relief pictures";
	kept.smooth = gpu::sampler_make ( drawer.on, filter );
	filter.larger = gpu::filter::NEAREST;
	filter.name = "relief pixels";
	kept.crisp = gpu::sampler_make ( drawer.on, filter );
	kept.ready = kept.smooth.value && kept.crisp.value && reliefs_cards_begin ( drawer ) && reliefs_shadows_begin ( drawer );
	kept.failed = !kept.ready;

	if ( kept.failed && drawer.problem.empty ( ) )
		drawer.problem = stock::text ( "the relief pipelines could not be made" );

	return kept.ready;

}

void graphics::reliefs_end ( mesh_drawer& drawer ) {

	relief_state& kept = drawer.reliefs;

	for ( const relief_set& one : kept.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	sampling_drop ( drawer.on, kept.card );
	sampling_drop ( drawer.on, kept.deep );
	gpu::pipeline_destroy ( drawer.on, kept.shadow );
	gpu::shader_destroy ( drawer.on, kept.vertex );
	gpu::shader_destroy ( drawer.on, kept.card_pixel );
	gpu::shader_destroy ( drawer.on, kept.deep_pixel );
	gpu::shader_destroy ( drawer.on, kept.shadow_vertex );
	gpu::shader_destroy ( drawer.on, kept.shadow_pixel );
	gpu::sampler_destroy ( drawer.on, kept.crisp );
	gpu::sampler_destroy ( drawer.on, kept.smooth );

	for ( gpu::bind_layout layout : kept.shadow_layouts )
		gpu::bind_layout_destroy ( drawer.on, layout );

	kept = relief_state ( );

}

gpu::bind_set graphics::reliefs_set ( mesh_drawer& drawer, gpu::bind_layout layout, const int32_t* bindings, const gpu::texture* pictures, int32_t count, int32_t filter_binding, gpu::sampler filter, gpu::buffer values ) {

	stock::list < relief_set >& sets = drawer.reliefs.sets;
	gpu::bind_item items [ RELIEFS_PICTURES + 2 ];
	relief_set made;

	made.layout = layout.value;
	made.filter = filter.value;

	for ( int32_t p = 0; p < count; p++ )
		made.pictures [ p ] = pictures [ p ].value;

	for ( const relief_set& one : sets )
		if ( one.layout == made.layout && one.filter == made.filter && stock::bytes_equal ( one.pictures, made.pictures, sizeof ( made.pictures ) ) )
			return one.set;

	if ( sets.count ( ) >= RELIEFS_SETS_MOST ) {

		for ( const relief_set& one : sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		sets.clear ( );

	}

	for ( int32_t p = 0; p < count; p++ ) {

		items [ p ].slot = bindings [ p ];
		items [ p ].picture = gpu::texture_view ( drawer.on, pictures [ p ] );

	}

	items [ count ].slot = filter_binding;
	items [ count ].filter = filter;
	items [ count + 1 ].slot = drawer.values_binding;
	items [ count + 1 ].data = values;
	items [ count + 1 ].size = MATERIALS_BUFFER_BYTES;
	made.set = gpu::bind_set_make ( drawer.on, layout, items, values.value ? count + 2 : count + 1 );

	if ( made.set.value )
		sets.push ( made );

	return made.set;

}

bool graphics::reliefs_pick ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only ) {

	stock::list < int32_t >& picked = drawer.reliefs.picked;

	picked.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		bool wanted = casters_only ? stays_casts ( drawer, items [ i ] ) && reliefs_deep ( drawer, items [ i ] ) : reliefs_item ( items [ i ] ) && !meshes_carded ( drawer, items [ i ], false );

		if ( wanted && picturing_found ( drawer, items [ i ].picture ).value )
			picked.push ( i );

	}

	return !picked.empty ( );

}

bool graphics::reliefs_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const mesh_item* items, int32_t count ) {

	relief_state& kept = drawer.reliefs;

	if ( !reliefs_pick ( drawer, items, count, false ) )
		return true;

	if ( !reliefs_ready ( drawer ) )
		return false;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( kept.picked.count ( ) ) * MESH_INSTANCE_BYTES, offset );
	const solid_range& card = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CARD ) ];
	bool was_deep = false;
	bool fine = into != nullptr;

	for ( int32_t k = 0; fine && k < kept.picked.count ( ); k++ ) {

		const mesh_item& one = items [ kept.picked [ k ] ];
		bool deep = reliefs_deep ( drawer, one );
		gpu::texture bumps = picturing_found ( drawer, one.bumps, false );
		const gpu::texture pictures [ RELIEFS_PICTURES ] = { picturing_found ( drawer, one.picture ), bumps.value ? bumps : drawer.flat, drawer.white, drawer.white, deep ? picturing_found ( drawer, one.depths, false ) : drawer.white };
		gpu::bind_set look = reliefs_set ( drawer, drawer.layouts [ 2 ], drawer.material_bindings, pictures, RELIEFS_PICTURES, drawer.picture_filter_binding, one.crisp ? kept.crisp : kept.smooth, drawer.plain_values );

		if ( k == 0 || deep != was_deep )
			fine = gpu::pipeline_set ( list, sampling_take ( drawer.on, deep ? kept.deep : kept.card, drawer.samples, drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

		was_deep = deep;

		mesh_instance made = meshes_instance ( one );

		made.model [ 3 ] = one.deep_near;
		made.model [ 7 ] = one.deep_far;
		made.model [ 11 ] = one.deep_thick;
		made.model [ 15 ] = one.crisp ? 1.0f : 0.0f;
		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );
		fine = fine && look.value && gpu::bind_set_use ( list, 2, look ) && gpu::draw_indexed ( list, card.index_count, 1, card.first_index, 0, k );
		drawer.draws++;

	}

	return fine;

}

bool graphics::reliefs_shadow ( mesh_drawer& drawer, gpu::commands list, const float* constants, const mesh_item* items, int32_t count ) {

	relief_state& kept = drawer.reliefs;

	if ( !reliefs_pick ( drawer, items, count, true ) )
		return true;

	if ( !reliefs_ready ( drawer ) )
		return false;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( kept.picked.count ( ) ) * MESH_INSTANCE_BYTES, offset );
	const solid_range& cube = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CUBE ) ];
	bool fine = into != nullptr && gpu::pipeline_set ( list, kept.shadow ) && gpu::draw_data ( list, constants, MESH_SHADOW_DRAW_DATA ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t k = 0; fine && k < kept.picked.count ( ); k++ ) {

		const mesh_item& one = items [ kept.picked [ k ] ];
		const gpu::texture pictures [ RELIEFS_SHADOW_PICTURES ] = { picturing_found ( drawer, one.picture ), picturing_found ( drawer, one.depths, false ) };
		gpu::bind_set look = reliefs_set ( drawer, kept.shadow_layouts [ 2 ], kept.shadow_bindings, pictures, RELIEFS_SHADOW_PICTURES, kept.shadow_filter_binding, one.crisp ? kept.crisp : kept.smooth, gpu::buffer ( ) );
		mesh_instance made = meshes_instance ( one );

		made.surface [ 0 ] = one.deep_near;
		made.surface [ 1 ] = one.deep_far;
		made.surface [ 2 ] = stock::max ( one.deep_thick, RELIEFS_THICK_LEAST );
		made.surface [ 3 ] = stock::max ( one.cutout, RELIEFS_CUT_LEAST );
		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );
		fine = look.value && gpu::bind_set_use ( list, 2, look ) && gpu::draw_indexed ( list, cube.index_count, 1, cube.first_index, 0, k );
		drawer.draws++;

	}

	return fine;

}