#include "graphics/decals/decals.h"
#include "graphics/meshes/meshes.h"
#include "graphics/paints/paints.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::decals_source =
	"\n"
	"pixel float4 decal_pixel ( mesh_to_pixel given ) {\n"
	"\tint2 at = int2 ( given.position.xy );\n"
	"\tfloat depth = load ( mesh_deep, at, 0 ).r;\n"
	"\tfloat reach;\n"
	"\tfloat3 ray = mesh_ray ( given.world, reach );\n"
	"\tfloat past = mesh_deep_away ( given.position.z ) - mesh_deep_away ( depth );\n"
	"\tfloat3 world = given.world - ray * ( past / dot ( ray, mesh_lamps [ 36u ].xyz ) );\n"
	"\tfloat4 spot = float4 ( world, 1 );\n"
	"\tfloat3 inside = float3 ( dot ( given.fill, spot ), dot ( given.top, spot ), dot ( given.glow, spot ) );\n"
	"\tfloat3 off = abs ( inside );\n"
	"\tmesh_to_pixel from = given;\n"
	"\tfrom.position.z = depth;\n"
	"\tfrom.world = world;\n"
	"\tfrom.normal = facing_smooth ( load ( mesh_facing, at, 0 ).xyz );\n"
	"\tfrom.uv = float2 ( inside.x + 0.5, 0.5 - inside.y );\n"
	"\tfrom.tangent = float4 ( given.fill.xyz, dot ( cross ( given.fill.xyz, given.top.xyz ), given.glow.xyz ) < 0.0 ? 1.0 : -1.0 );\n"
	"\tfrom.finish = float4 ( given.finish.w, given.finish.y, 1, 0 );\n"
	"\tfrom.glow = float4 ( 0, 0, 0, 0 );\n"
	"\tfrom.fill = float4 ( 0, 0, 0, 0 );\n"
	"\tfrom.top = float4 ( 0, 0, 0, 0 );\n"
	"\tfloat faced = dot ( from.normal, normalize ( given.glow.xyz ) );\n"
	"\tfloat share = clamp ( ( faced - given.finish.x ) / max ( ( 1.0 - given.finish.x ) * given.finish.z, 0.0001 ), 0.0, 1.0 );\n"
	"\tshare *= clamp ( ( 0.5 - off.z ) / max ( given.finish.z * 0.5, 0.0001 ), 0.0, 1.0 );\n"
	"\tfloat4 made = mesh_surface ( from );\n"
	"\tif ( depth <= 0.0 || max ( off.x, max ( off.y, off.z ) ) > 0.5 || share <= 0.0 )\n"
	"\t\tdiscard;\n"
	"\treturn float4 ( made.rgb, made.a * share );\n"
	"}\n";

gpu::bind_set graphics::decals_pictures ( mesh_drawer& drawer, const decal_item& of ) {

	if ( materials_find ( drawer, of.material ) )
		return materials_set ( drawer, of.material, false );

	gpu::texture picture = of.picture.empty ( ) ? drawer.white : picturing_found ( drawer, of.picture );
	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { picture, drawer.flat, drawer.white, drawer.white, drawer.white };

	return picture.value ? meshes_material_set ( drawer, pictures, drawer.plain_values, drawer.picture_clamp ) : gpu::bind_set ( );

}

graphics::decal_look& graphics::decals_look ( mesh_drawer& drawer, int32_t paint ) {

	uint64_t version = paint < 0 ? 0 : drawer.paints [ paint ].version;
	int32_t at = 0;

	while ( at < drawer.decal_looks.count ( ) && drawer.decal_looks [ at ].paint != paint )
		at++;

	if ( at == drawer.decal_looks.count ( ) )
		drawer.decal_looks.push ( decal_look ( ) );
	else if ( drawer.decal_looks [ at ].version == version )
		return drawer.decal_looks [ at ];

	decal_look& made = drawer.decal_looks [ at ];
	paint_program program;
	const paint_program* painted = paint < 0 ? nullptr : &drawer.paints [ paint ].program;

	decals_drop ( drawer, made );
	made.paint = paint;
	made.version = version;

	if ( paints_compile ( drawer.content_root, painted ? painted->asked : paint_ask ( ), paint_use::DECAL, program ) )
		made.pixel = shaders_make ( drawer.on, program.made );

	made.own.desc = drawer.glass [ 0 ].desc;
	made.own.desc.pixel = made.pixel;
	made.own.desc.layouts [ 2 ] = paint < 0 ? drawer.layouts [ 2 ] : drawer.paints [ paint ].layout;
	made.own.desc.culling = gpu::cull::FRONT;
	made.own.desc.depth_test = false;
	made.own.desc.name = "decal";
	return made;

}

void graphics::decals_instance ( const decal_item& from, mesh_instance& into ) {

	const float* m = from.model;
	stock::vector3 across = { m [ 0 ], m [ 1 ], m [ 2 ] };
	stock::vector3 up = { m [ 4 ], m [ 5 ], m [ 6 ] };
	stock::vector3 forward = { m [ 8 ], m [ 9 ], m [ 10 ] };
	stock::vector3 place = { m [ 12 ], m [ 13 ], m [ 14 ] };
	float volume = stock::dot ( stock::cross ( up, forward ), across );

	if ( stock::abs ( volume ) < 0.000000001f )
		return;

	stock::vector3 rows [ 3 ] = { stock::cross ( up, forward ) / volume, stock::cross ( forward, across ) / volume, stock::cross ( across, up ) / volume };
	float* out [ 3 ] = { into.fill, into.top, into.glow };

	stock::bytes_copy ( into.model, m, 64 );

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ i ] [ 0 ] = rows [ i ].x;
		out [ i ] [ 1 ] = rows [ i ].y;
		out [ i ] [ 2 ] = rows [ i ].z;
		out [ i ] [ 3 ] = -stock::dot ( rows [ i ], place );

	}

	if ( volume < 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			into.model [ i ] = -m [ i ];

	stock::bytes_copy ( into.color, from.color, 16 );
	into.surface [ 0 ] = stock::cos ( stock::clamp ( from.turn, 0.0f, 89.0f ) * stock::pi_float / 180.0f );
	into.surface [ 1 ] = from.rough;
	into.surface [ 2 ] = stock::clamp ( from.soft, 0.0f, 1.0f );
	into.surface [ 3 ] = from.metal;
	stock::bytes_copy ( into.own, from.own, 16 );
	into.lit [ 0 ] = static_cast < float > ( from.layers );

}

bool graphics::decals_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const stock::list < decal_item >& decals ) {

	const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CUBE ) ];
	stock::list < int32_t >& order = drawer.decal_order;
	int32_t count = decals.count ( );
	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	drawer.decal_keys.clear ( );
	order.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		drawer.decal_keys.push ( static_cast < uint64_t > ( static_cast < int64_t > ( decals [ i ].order ) + 2147483648ll ) );
		order.push ( i );

	}

	stock::sort_by_keys ( drawer.decal_keys, order );

	for ( int32_t k = 0; k < count; k++ ) {

		mesh_instance made;

		decals_instance ( decals [ order [ k ] ], made );
		stock::bytes_copy ( into + static_cast < int64_t > ( k ) * MESH_INSTANCE_BYTES, &made, MESH_INSTANCE_BYTES );

	}

	bool fine = gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t from = 0, until = 0; fine && from < count; from = until ) {

		const decal_item& one = decals [ order [ from ] ];

		while ( until < count && decals [ order [ until ] ].picture == one.picture && decals [ order [ until ] ].material == one.material )
			until++;

		decal_look& look = decals_look ( drawer, materials_paint ( drawer, one.material ) );
		gpu::bind_set pictures = decals_pictures ( drawer, one );

		if ( !look.pixel.value || !pictures.value )
			continue;

		fine = gpu::pipeline_set ( list, sampling_take ( drawer.on, look.own, drawer.samples, drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps ) && gpu::bind_set_use ( list, 2, pictures ) && gpu::draw_indexed ( list, range.index_count, until - from, range.first_index, 0, from );
		drawer.draws++;

	}

	return fine;

}
void graphics::decals_drop ( mesh_drawer& drawer, decal_look& from ) {

	if ( from.pixel.value )
		switching_halt ( drawer );

	sampling_drop ( drawer.on, from.own );
	gpu::shader_destroy ( drawer.on, from.pixel );
	from.pixel = gpu::shader ( );

}

void graphics::decals_end ( mesh_drawer& drawer ) {

	for ( decal_look& one : drawer.decal_looks )
		decals_drop ( drawer, one );

}