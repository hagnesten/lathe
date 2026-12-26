#include "graphics/holes/holes.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "gpu/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"

constinit const char* const graphics::holes_source =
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
	"pixel float4 hole_pixel ( shadow_to_pixel from ) {\n"
	"\tfloat4 eye = mesh_camera.sun;\n"
	"\tfloat share = from.level - floor ( from.level * 0.25 + 0.5 ) * 4.0;\n"
	"\tif ( from.over > 0 || ( abs ( share ) > 0.0005 && detail_faded ( uint2 ( from.position.xy ), share ) ) )\n"
	"\t\tdiscard;\n"
	"\tsurface_place at;\n"
	"\tsurface made;\n"
	"\tfloat2 uv = from.uv * mesh_material.tiling.xy + mesh_material.tiling.zw;\n"
	"\tfloat4 worn = look_finish ( uv, 0.0 );\n"
	"\tfloat3 bump = look_bumps ( uv, 0.0 ).xyz * 2.0 - 1.0;\n"
	"\tfloat3 down = float3 ( mesh_camera.view_projection [ 0 ].z, mesh_camera.view_projection [ 1 ].z, mesh_camera.view_projection [ 2 ].z );\n"
	"\tat.world = from.world + mesh_camera.ambient.xyz;\n"
	"\tat.normal = normalize ( from.normal );\n"
	"\tat.toward_eye = normalize ( eye.w > 0 ? eye.xyz - from.world : down );\n"
	"\tat.uv = uv;\n"
	"\tat.time = mesh_camera.ambient.w;\n"
	"\tat.own = from.own;\n"
	"\tat.tint = from.tint;\n"
	"\tat.below = 0.0;\n"
	"\tat.quality = mesh_camera.eye.x;\n"
	"\tmade.color = from.color * from.tint * mesh_material.color * look_color ( uv, 0.0 );\n"
	"\tmade.bump = bump * float3 ( mesh_material.surface.zz, 1.0 );\n"
	"\tmade.metal = mesh_material.surface.x * worn.b;\n"
	"\tmade.rough = mesh_material.surface.y * worn.g;\n"
	"\tmade.glow = mesh_material.glow.rgb * look_glow ( uv, 0.0 ).rgb;\n"
	"\tmade.shade = lerp ( 1.0, look_shade ( uv, 0.0 ).r, mesh_material.glow.w );\n"
	"\tmade.coat = mesh_material.coat.x;\n"
	"\tmade.coat_rough = mesh_material.coat.y;\n"
	"\tmade.stretch = mesh_material.coat.z;\n"
	"\tmade.stretch_turn = mesh_material.coat.w;\n"
	"\tmade.cloth = mesh_material.cloth.rgb;\n"
	"\tmade.cloth_rough = mesh_material.cloth.w;\n"
	"\tmade.through = mesh_material.through.rgb;\n"
	"\tmade.soft_spread = max ( mesh_material.through.w, 0.0 );\n"
	"\tmade.soft = mesh_material.soft.rgb;\n"
	"\tmade.soft_depth = mesh_material.soft.w;\n"
	"\tmade.glass = mesh_material.glass.x;\n"
	"\tmade.bend = mesh_material.glass.y;\n"
	"\tmade.thick = mesh_material.glass.z;\n"
	"\tmade.hair = mesh_material.strand.x;\n"
	"\tmade.hair_lift = mesh_material.strand.y;\n"
	"\tmade.strand = float3 ( 0.0 );\n"
	"\tmade = paint ( made, at );\n"
	"\tif ( made.color.a < max ( from.cut, mesh_material.surface.w ) )\n"
	"\t\tdiscard;\n"
	"\treturn float4 ( eye.w > 0 ? length ( from.world - eye.xyz ) * eye.w : from.depth, 0, 0, 1 );\n"
	"}";

void graphics::holes_begin ( mesh_drawer& drawer, const mesh_light& light ) {

	drawer.holes.time = light.time;
	drawer.holes.quality = light.quality;

}

int32_t graphics::holes_paint ( const mesh_drawer& drawer, stock::name material ) {

	int32_t paint = materials_paint ( drawer, material );

	return paint >= 0 && drawer.paints [ paint ].hole.value ? paint : -1;

}

gpu::pipeline graphics::holes_take ( mesh_drawer& drawer, int32_t paint, hole_kind kind ) {

	const gpu::pipeline plains [ HOLES_KINDS ] = { drawer.shadow_pipeline, drawer.standing.shadow, drawer.skinned.shadow };
	const gpu::pipeline_desc* descs [ HOLES_KINDS ] = { &drawer.shadow_desc, &drawer.standing.shadow_desc, &drawer.skinned.shadow_desc };
	int32_t at = static_cast < int32_t > ( kind );

	if ( paint < 0 )
		return plains [ at ];

	paint_slot& from = drawer.paints [ paint ];

	if ( from.holes [ at ].value )
		return from.holes [ at ];

	gpu::pipeline_desc desc = *descs [ at ];

	desc.pixel = from.hole;
	desc.layouts [ 2 ] = from.layout;
	from.holes [ at ] = gpu::pipeline_make ( drawer.on, desc );

	return from.holes [ at ];

}

bool graphics::holes_use ( mesh_drawer& drawer, gpu::commands list, stock::name material, hole_kind kind ) {

	int32_t paint = holes_paint ( drawer, material );

	if ( drawer.painting == paint )
		return true;

	drawer.painting = paint;

	return gpu::pipeline_set ( list, holes_take ( drawer, paint, kind ) );

}

uint64_t graphics::holes_key ( const mesh_drawer& drawer, stock::name material ) {

	int32_t paint = holes_paint ( drawer, material );

	if ( paint < 0 )
		return 0;

	const paint_slot& from = drawer.paints [ paint ];

	return stock::hash_bytes ( &from.version, 8, from.program.timed ? stock::float_bits ( drawer.holes.time ) + 1ull : 0ull ) | 1;

}

uint64_t graphics::holes_item_key ( const mesh_drawer& drawer, const mesh_item& item ) {

	uint64_t key = holes_key ( drawer, item.material );

	return key ? stock::hash_bytes ( item.own, sizeof ( item.own ), stock::hash_bytes ( item.color, sizeof ( item.color ), key ) ) | 1 : 0;

}

uint64_t graphics::holes_batch_key ( const mesh_drawer& drawer, const solid_batch& of ) {

	uint64_t key = 0;

	for ( const stock::name& material : of.materials )
		key = key * 31 + holes_key ( drawer, material );

	return key;

}