#include "graphics/impostors/impostors.h"
#include "graphics/details/details.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/paints/paints.h"
#include "graphics/picturing/picturing.h"
#include "graphics/reveals/reveals.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/frames/frames.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::impostors_paint_source =
	"surface paint ( surface made, surface_place at ) {\n"
	"\tconst float across = 12.0;\n"
	"\tfloat frame = floor ( at.own.x + 0.25 );\n"
	"\tfloat2 cell = float2 ( frame - across * floor ( frame / across ), floor ( frame / across ) );\n"
	"\tfloat3 spot = float3 ( at.uv.x - 0.5, 0.5 - at.uv.y, 0.0 );\n"
	"\tfloat3 eye = at.own.yzw;\n"
	"\tfloat3 toward = ( eye - spot ) / max ( eye.z, 0.0001 );\n"
	"\tfloat2 wide = float2 ( size ( mesh_picture ) ) / across;\n"
	"\tfloat dense = max ( length ( ddx ( at.uv ) * wide ), length ( ddy ( at.uv ) * wide ) );\n"
	"\tfloat level = clamp ( log2 ( max ( dense, 0.0001 ) ) - 0.25, 0.0, log2 ( wide.x ) - 2.0 );\n"
	"\tfloat edge = 0.5 * exp2 ( ceil ( level ) ) / wide.x;\n"
	"\tfloat near = 0.5;\n"
	"\tfloat gap = 0.0;\n"
	"\tfloat found = 0.0;\n"
	"\tfloat pace = 1.0 / 16.0;\n"
	"\tfor ( int k = 0; k < 17; k++ ) {\n"
	"\t\tfloat2 shown = clamp ( float2 ( spot.x + toward.x * near + 0.5, 0.5 - spot.y - toward.y * near ), float2 ( edge ), float2 ( 1.0 - edge ) );\n"
	"\t\tfloat high = sample_level ( mesh_bumps, mesh_picture_filter, ( cell + shown ) / across, level ).a - 0.5;\n"
	"\t\tif ( high >= near ) {\n"
	"\t\t\tfound = near + pace * ( k > 0 ? ( high - near ) / max ( high - near + gap, 0.00001 ) : 0.0 );\n"
	"\t\t\tbreak;\n"
	"\t\t}\n"
	"\t\tgap = near - high;\n"
	"\t\tnear -= pace;\n"
	"\t}\n"
	"\tfloat2 held = float2 ( spot.x + toward.x * found + 0.5, 0.5 - spot.y - toward.y * found );\n"
	"\tfloat2 shown = clamp ( held, float2 ( edge ), float2 ( 1.0 - edge ) );\n"
	"\tfloat2 uv = ( cell + shown ) / across;\n"
	"\tfloat4 color = sample_level ( mesh_picture, mesh_picture_filter, uv, level );\n"
	"\tfloat4 bumps = sample_level ( mesh_bumps, mesh_picture_filter, uv, level );\n"
	"\tfloat4 worn = sample_level ( mesh_finish, mesh_picture_filter, uv, level );\n"
	"\tmade.color = float4 ( color.rgb * at.tint.rgb, color.a );\n"
	"\tmade.bump = bumps.rgb * 2.0 - 1.0;\n"
	"\tmade.shade = worn.r;\n"
	"\tmade.rough = worn.g;\n"
	"\tmade.metal = worn.b;\n"
	"\tmade.through = float3 ( worn.a );\n"
	"\tmade.glow = at.own.x - frame > 0.25 ? sample_level ( mesh_glow, mesh_picture_filter, uv, level ).rgb : float3 ( 0.0 );\n"
	"\tmade.nearer = found / max ( eye.z, 0.0001 );\n"
	"\tif ( abs ( held.x - 0.5 ) > 0.5 || abs ( held.y - 0.5 ) > 0.5 )\n"
	"\t\tmade.color.a = 0.0;\n"
	"\treturn made;\n"
	"}\n";

constinit const char* const graphics::impostors_bake_source =
	"struct far_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct far_made {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 normals : target1;\n"
	"\tfloat4 finish : target2;\n"
	"\tfloat4 glow : target3;\n"
	"}\n"
	"\n"
	"[draw] uniform far_of {\n"
	"\tint4 place;\n"
	"}\n"
	"\n"
	"[material] texture2d far_color;\n"
	"[material] texture2d far_normals;\n"
	"[material] texture2d far_depth;\n"
	"[material] texture2d far_worn;\n"
	"[material] texture2d far_through;\n"
	"[material] texture2d far_glow;\n"
	"\n"
	"vertex far_to_pixel far_vertex ( uint corner : vertex_index ) {\n"
	"\tfar_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float far_add ( inout far_made made, int2 at ) {\n"
	"\tfloat4 color = load ( far_color, at, 0 );\n"
	"\tfloat3 worn = load ( far_worn, at, 0 ).rgb;\n"
	"\tfloat share = saturate ( color.a );\n"
	"\tmade.color.rgb += color.rgb * share;\n"
	"\tmade.normals += float4 ( load ( far_normals, at, 0 ).rgb, load ( far_depth, at, 0 ).r ) * share;\n"
	"\tmade.finish += float4 ( worn.b, worn.r, worn.g, ( far_of.place.w & 1 ) != 0 ? load ( far_through, at, 0 ).r : 0.0 ) * share;\n"
	"\tif ( ( far_of.place.w & 2 ) != 0 )\n"
	"\t\tmade.glow.rgb += load ( far_glow, at, 0 ).rgb * share;\n"
	"\treturn share;\n"
	"}\n"
	"\n"
	"pixel far_made far_gather ( far_to_pixel from ) {\n"
	"\tfar_made made;\n"
	"\tmade.color = float4 ( 0.0 );\n"
	"\tmade.normals = float4 ( 0.0 );\n"
	"\tmade.finish = float4 ( 0.0 );\n"
	"\tmade.glow = float4 ( 0.0 );\n"
	"\tint side = far_of.place.z;\n"
	"\tint2 at = int2 ( floor ( from.position.xy ) ) * 2 - far_of.place.xy;\n"
	"\tint2 low = at / side * side;\n"
	"\tint2 high = low + int2 ( side - 1 );\n"
	"\tfloat shown = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ )\n"
	"\t\tshown += far_add ( made, at + int2 ( i & 1, i >> 1 ) );\n"
	"\tfloat whole = shown;\n"
	"\tfor ( int away = 2; away <= 32 && whole <= 0.0; away = away * 2 ) {\n"
	"\t\tfor ( int i = 0; i < 9; i++ )\n"
	"\t\t\twhole += far_add ( made, clamp ( at + int2 ( i % 3 - 1, i / 3 - 1 ) * away, low, high ) );\n"
	"\t}\n"
	"\tfloat each = 1.0 / max ( whole, 0.0001 );\n"
	"\tmade.color = float4 ( made.color.rgb * each, shown * 0.25 );\n"
	"\tmade.normals = whole > 0.0 ? made.normals * each : float4 ( 0.5, 0.5, 1.0, 0.0 );\n"
	"\tmade.finish = made.finish * each;\n"
	"\tmade.glow = float4 ( made.glow.rgb * each, 1.0 );\n"
	"\treturn made;\n"
	"}\n"
	"\n"
	"pixel far_made far_shrink ( far_to_pixel from ) {\n"
	"\tfar_made made;\n"
	"\tmade.color = float4 ( 0.0 );\n"
	"\tmade.normals = float4 ( 0.0 );\n"
	"\tmade.finish = float4 ( 0.0 );\n"
	"\tmade.glow = float4 ( 0.0 );\n"
	"\tint2 at = int2 ( floor ( from.position.xy ) ) * 2;\n"
	"\tfloat whole = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tint2 one = at + int2 ( i & 1, i >> 1 );\n"
	"\t\tfloat4 color = load ( far_color, one, 0 );\n"
	"\t\tfloat share = color.a + 0.002;\n"
	"\t\tmade.color += float4 ( color.rgb * share, color.a * 0.25 );\n"
	"\t\tmade.normals += load ( far_normals, one, 0 ) * share;\n"
	"\t\tmade.finish += load ( far_worn, one, 0 ) * share;\n"
	"\t\tif ( ( far_of.place.w & 2 ) != 0 )\n"
	"\t\t\tmade.glow += load ( far_glow, one, 0 ) * share;\n"
	"\t\twhole += share;\n"
	"\t}\n"
	"\tmade.color.rgb = made.color.rgb / whole;\n"
	"\tmade.normals = made.normals / whole;\n"
	"\tmade.finish = made.finish / whole;\n"
	"\tmade.glow = made.glow / whole;\n"
	"\treturn made;\n"
	"}\n";

bool graphics::impostors_code ( const stock::text& path, stock::text& source ) {

	if ( !( path == IMPOSTORS_CODE ) )
		return false;

	source = stock::text ( impostors_paint_source );

	return true;

}

void graphics::impostors_side ( int32_t frame, impostor_side& out ) {

	float x = ( static_cast < float > ( frame % IMPOSTORS_ACROSS ) + 0.5f ) * 2.0f / IMPOSTORS_ACROSS - 1.0f;
	float z = ( static_cast < float > ( frame / IMPOSTORS_ACROSS ) + 0.5f ) * 2.0f / IMPOSTORS_ACROSS - 1.0f;
	float y = 1.0f - stock::abs ( x ) - stock::abs ( z );

	if ( y < 0.0f ) {

		float folded = ( 1.0f - stock::abs ( z ) ) * ( x < 0.0f ? -1.0f : 1.0f );

		z = ( 1.0f - stock::abs ( x ) ) * ( z < 0.0f ? -1.0f : 1.0f );
		x = folded;

	}

	stock::vector3 toward = stock::normalize ( stock::vector3 { x, y, z } );
	stock::vector3 right = stock::normalize ( stock::vector3 { toward.z, 0.0f, -toward.x } );
	stock::vector3 up = stock::cross ( toward, right );

	stock::bytes_copy ( out.right, &right, 12 );
	stock::bytes_copy ( out.up, &up, 12 );
	stock::bytes_copy ( out.toward, &toward, 12 );

}

int32_t graphics::impostors_frame ( const float* toward ) {

	float whole = stock::max ( stock::abs ( toward [ 0 ] ) + stock::abs ( toward [ 1 ] ) + stock::abs ( toward [ 2 ] ), 0.000001f );
	float x = toward [ 0 ] / whole;
	float z = toward [ 2 ] / whole;

	if ( toward [ 1 ] < 0.0f ) {

		float folded = ( 1.0f - stock::abs ( z ) ) * ( x < 0.0f ? -1.0f : 1.0f );

		z = ( 1.0f - stock::abs ( x ) ) * ( z < 0.0f ? -1.0f : 1.0f );
		x = folded;

	}

	int32_t column = stock::clamp ( static_cast < int32_t > ( ( x * 0.5f + 0.5f ) * IMPOSTORS_ACROSS ), 0, IMPOSTORS_ACROSS - 1 );
	int32_t row = stock::clamp ( static_cast < int32_t > ( ( z * 0.5f + 0.5f ) * IMPOSTORS_ACROSS ), 0, IMPOSTORS_ACROSS - 1 );

	return row * IMPOSTORS_ACROSS + column;

}

bool graphics::impostors_begin ( mesh_drawer& drawer ) {

	const char* names [ static_cast < int32_t > ( impostor_part::COUNT ) ] = { "far_color", "far_normals", "far_depth", "far_worn", "far_through", "far_glow" };
	impostor_state& state = drawer.impostors;

	if ( state.begun || state.failed )
		return state.begun;

	shade::result codes [ 3 ];

	state.failed = true;

	if ( !shaders_compile ( impostors_bake_source, "far_vertex", codes [ 0 ], drawer.problem ) || !shaders_compile ( impostors_bake_source, "far_gather", codes [ 1 ], drawer.problem ) || !shaders_compile ( impostors_bake_source, "far_shrink", codes [ 2 ], drawer.problem ) )
		return false;

	const shade::reflection* stages [ 3 ] = { &codes [ 0 ].reflect, &codes [ 1 ].reflect, &codes [ 2 ].reflect };

	state.vertex = shaders_make ( drawer.on, codes [ 0 ] );
	state.gather = shaders_make ( drawer.on, codes [ 1 ] );
	state.shrink = shaders_make ( drawer.on, codes [ 2 ] );

	if ( !shaders_layouts ( drawer.on, stages, 3, state.layouts ) )
		return false;

	for ( int32_t i = 0; i < static_cast < int32_t > ( impostor_part::COUNT ); i++ )
		state.bindings [ i ] = shaders_binding ( codes [ 1 ].reflect, names [ i ] );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::pipeline_desc desc;

		desc.vertex = state.vertex;
		desc.pixel = i < 2 ? state.gather : state.shrink;
		desc.layout_count = 3;

		for ( int32_t k = 0; k < 3; k++ )
			desc.layouts [ k ] = state.layouts [ k ];

		desc.draw_data_size = 16;
		desc.shape = gpu::topology::TRIANGLES;
		desc.culling = gpu::cull::NONE;
		desc.colors [ 0 ] = gpu::format::RGBA8_SRGB;
		desc.colors [ 1 ] = gpu::format::RGBA8_UNORM;
		desc.colors [ 2 ] = gpu::format::RGBA8_UNORM;
		desc.colors [ 3 ] = gpu::format::RGBA16_FLOAT;
		desc.color_count = 3 + ( i & 1 );
		desc.name = "far pictures";
		( i < 2 ? state.gathers : state.shrinks ) [ i & 1 ] = gpu::pipeline_make ( drawer.on, desc );

	}

	state.begun = state.gathers [ 0 ].value && state.gathers [ 1 ].value && state.shrinks [ 0 ].value && state.shrinks [ 1 ].value;
	state.failed = !state.begun;

	return state.begun;

}

void graphics::impostors_end ( mesh_drawer& drawer ) {

	impostor_state& state = drawer.impostors;

	for ( mesh_model_slot& one : drawer.files )
		impostors_drop ( drawer, one.far );

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::pipeline_destroy ( drawer.on, state.gathers [ i ] );
		gpu::pipeline_destroy ( drawer.on, state.shrinks [ i ] );

	}

	gpu::shader_destroy ( drawer.on, state.vertex );
	gpu::shader_destroy ( drawer.on, state.gather );
	gpu::shader_destroy ( drawer.on, state.shrink );

	for ( gpu::bind_layout one : state.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	state = impostor_state ( );

}

void graphics::impostors_drop ( mesh_drawer& drawer, impostor_file& of ) {

	for ( gpu::texture& one : of.pictures ) {

		if ( one.value )
			picturing_drop ( drawer, one );

		one = gpu::texture ( );

	}

	drawer.impostors.bytes -= of.bytes;
	of.bytes = 0;
	of.made = false;
	of.wanted = false;

}

void graphics::impostors_keep ( mesh_drawer& drawer, mesh_model_slot& one ) {

	impostor_file& far = one.far;

	far = impostor_file ( );

	if ( one.data.far <= 0 || one.data.vertices.empty ( ) || !one.data.binds.empty ( ) || !one.data.skins.empty ( ) || !one.data.morphs.empty ( ) || !one.data.sways.empty ( ) )
		return;

	float most = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		far.middle [ c ] = ( one.data.low [ c ] + one.data.high [ c ] ) * 0.5f;

	for ( const models::model_vertex& vertex : one.data.vertices ) {

		float gap = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			gap += ( vertex.position [ c ] - far.middle [ c ] ) * ( vertex.position [ c ] - far.middle [ c ] );

		most = stock::max ( most, gap );

	}

	for ( const models::model_part& part : one.parts ) {

		far.glows = far.glows || part.glow [ 0 ] + part.glow [ 1 ] + part.glow [ 2 ] > 0.0f;
		far.thin = far.thin || part.thin;

	}

	far.wide = stock::sqrt ( most ) * 2.0f * IMPOSTORS_ROOM;
	far.texels = far.wide > 0.0f && gpu::device_limits ( drawer.on ).texture_2d_most >= one.data.far * IMPOSTORS_ACROSS ? one.data.far : 0;

}

bool graphics::impostors_fits ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item ) {

	if ( !drawer.details.pictured || file.far.texels <= 0 || file.far.failed || !drawer.rules.wants ( cull_rule::FAR ) || item.animated || item.liquid || item.own_finish || !item.material.empty ( ) || !item.pose.empty ( ) || !item.weights.empty ( ) || !item.materials.empty ( ) || item.cutout > 0.0f || item.blend != MESH_BLEND_OPAQUE )
		return false;

	for ( const models::model_part& part : file.parts )
		if ( !meshes_part_drawn ( item, part ) )
			return false;

	return true;

}

float graphics::impostors_take ( mesh_drawer& drawer, const mesh_item& item, int32_t slot, repeat_draw& made ) {

	mesh_model_slot& file = drawer.files [ slot ];
	impostor_file& far = file.far;

	if ( !impostors_fits ( drawer, file, item ) )
		return 0.0f;

	float allowed = details_allowed ( drawer.details, item.model, file.low, file.high );
	float least = far.wide / static_cast < float > ( far.texels );
	detail_pick picks [ 2 ];
	int32_t triangles = 0;

	if ( allowed < least )
		return 0.0f;

	for ( const models::model_part& part : file.parts ) {

		details_pick ( part, allowed, 0.0f, picks );
		triangles += picks [ 0 ].index_count / 3;

	}

	if ( triangles < IMPOSTORS_TRIANGLES_LEAST )
		return 0.0f;

	far.wanted = true;

	if ( !far.made )
		return 0.0f;

	const float* turn = item.model;
	stock::vector3 axes [ 3 ] = { { turn [ 0 ], turn [ 1 ], turn [ 2 ] }, { turn [ 4 ], turn [ 5 ], turn [ 6 ] }, { turn [ 8 ], turn [ 9 ], turn [ 10 ] } };
	stock::vector3 rows [ 3 ] = { stock::cross ( axes [ 1 ], axes [ 2 ] ), stock::cross ( axes [ 2 ], axes [ 0 ] ), stock::cross ( axes [ 0 ], axes [ 1 ] ) };
	float whole = stock::dot ( axes [ 0 ], rows [ 0 ] );

	if ( whole == 0.0f || !stock::is_finite ( whole ) )
		return 0.0f;

	const float* eye = drawer.details.eye;
	stock::vector3 away = { eye [ 0 ] - turn [ 12 ], eye [ 1 ] - turn [ 13 ], eye [ 2 ] - turn [ 14 ] };
	float seen [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		seen [ c ] = stock::dot ( away, rows [ c ] ) / whole - far.middle [ c ];

	int32_t frame = impostors_frame ( seen );
	impostor_side side;
	float over = drawer.details.fade > 0.0f ? ( allowed - least ) / ( least * drawer.details.fade ) : 1.0f;
	float share = over >= 1.0f ? 1.0f : stock::max ( over, 0.001f );
	const float* ways [ 3 ] = { side.right, side.up, side.toward };

	impostors_side ( frame, side );
	made.made = meshes_instance ( item );

	for ( int32_t a = 0; a < 3; a++ ) {

		stock::vector3 way = ( axes [ 0 ] * ways [ a ] [ 0 ] + axes [ 1 ] * ways [ a ] [ 1 ] + axes [ 2 ] * ways [ a ] [ 2 ] ) * far.wide;

		stock::bytes_copy ( made.made.model + a * 4, &way, 12 );
		made.made.own [ a + 1 ] = ( ways [ a ] [ 0 ] * seen [ 0 ] + ways [ a ] [ 1 ] * seen [ 1 ] + ways [ a ] [ 2 ] * seen [ 2 ] ) / far.wide;

	}

	stock::vector3 middle = axes [ 0 ] * far.middle [ 0 ] + axes [ 1 ] * far.middle [ 1 ] + axes [ 2 ] * far.middle [ 2 ];
	const float surface [ 4 ] = { 1.0f, 1.0f, 1.0f, IMPOSTORS_CUT };
	const gpu::texture pictures [ MESH_MATERIAL_PICTURES ] = { far.pictures [ 0 ], far.pictures [ 1 ], far.pictures [ 2 ], far.glows ? far.pictures [ 3 ] : drawer.white, drawer.white };
	const solid_range& card = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( solid::CARD ) ];

	made.made.model [ 12 ] = turn [ 12 ] + middle.x;
	made.made.model [ 13 ] = turn [ 13 ] + middle.y;
	made.made.model [ 14 ] = turn [ 14 ] + middle.z;
	made.made.own [ 0 ] = static_cast < float > ( frame ) + ( far.glows ? 0.5f : 0.0f );
	stock::bytes_copy ( made.made.surface, surface, 16 );
	stock::bytes_zero ( made.made.glow, 16 );
	made.made.lit [ 1 ] = static_cast < float > ( IMPOSTORS_LEVEL * 4 ) + ( share < 1.0f ? share : 0.0f );
	made.slot = -1;
	made.part = 0;
	made.paint = -1;
	made.shifted = 0;
	made.thin = drawer.impostors.paint;
	made.points = drawer.points;
	made.points_at = 0;
	made.first_index = card.first_index;
	made.index_count = card.index_count;
	made.look = meshes_material_set ( drawer, pictures, drawer.plain_values, drawer.picture_clamp, made.thin );

	if ( !made.look.value )
		return 0.0f;

	if ( !drawer.surfacing && !drawer.spreading && !drawer.marking && !drawer.glossing ) {

		drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::FAR ) ]++;
		drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::FAR_SPARED ) ] += share < 1.0f ? 0 : triangles - card.index_count / 3;

	}

	return share;

}

bool graphics::impostors_make ( mesh_drawer& drawer, mesh_model_slot& one, impostor_temps& temps ) {

	const gpu::format formats [ static_cast < int32_t > ( impostor_picture::COUNT ) ] = { gpu::format::RGBA8_SRGB, gpu::format::RGBA8_UNORM, gpu::format::RGBA8_UNORM, gpu::format::RGBA16_FLOAT };
	const char* names [ static_cast < int32_t > ( impostor_picture::COUNT ) ] = { "far color", "far normals", "far finish", "far glow" };
	impostor_file& far = one.far;
	gpu::texture_desc desc;
	bool fine = true;

	desc.width = far.texels * IMPOSTORS_ACROSS;
	desc.height = desc.width;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;

	while ( far.texels >> desc.mips >= 4 )
		desc.mips++;

	for ( int32_t i = 0; i < static_cast < int32_t > ( impostor_picture::COUNT ); i++ ) {

		if ( i == static_cast < int32_t > ( impostor_picture::GLOW ) && !far.glows )
			continue;

		desc.pixels = formats [ i ];
		desc.name = names [ i ];
		far.pictures [ i ] = gpu::texture_make ( drawer.on, desc );
		fine = fine && far.pictures [ i ].value;

		for ( int32_t mip = 0; mip < desc.mips; mip++ )
			far.bytes += static_cast < int64_t > ( desc.width >> mip ) * ( desc.height >> mip ) * ( formats [ i ] == gpu::format::RGBA16_FLOAT ? 8 : 4 );

	}

	drawer.impostors.bytes += far.bytes;
	temps.across = far.texels * IMPOSTORS_OVER * IMPOSTORS_BATCH;
	desc.width = temps.across;
	desc.height = temps.across;
	desc.mips = 1;
	desc.pixels = drawer.opaque.desc.colors [ 0 ];
	desc.name = "far sides";

	for ( int32_t i = 0; fine && i < static_cast < int32_t > ( impostor_part::COUNT ); i++ ) {

		if ( ( i == static_cast < int32_t > ( impostor_part::THROUGH ) && !far.thin ) || ( i == static_cast < int32_t > ( impostor_part::GLOW ) && !far.glows ) )
			continue;

		temps.parts [ i ] = gpu::texture_make ( drawer.on, desc );
		fine = temps.parts [ i ].value != 0;

	}

	desc.uses = GPU_TEXTURE_DEPTH_TARGET;
	desc.pixels = drawer.opaque.desc.depth;
	temps.depth = gpu::texture_make ( drawer.on, desc );

	return fine && temps.depth.value;

}

bool graphics::impostors_bake ( mesh_drawer& drawer, gpu::commands list ) {

	mesh_model_slot* next = nullptr;

	for ( mesh_model_slot& one : drawer.files )
		if ( !next && one.uploaded && one.far.wanted && !one.far.made && !one.far.failed )
			next = &one;

	if ( !next )
		return true;

	impostor_state& state = drawer.impostors;

	if ( state.paint < 0 ) {

		models::material look;

		look.code = stock::text ( IMPOSTORS_CODE );
		state.paint = paints_file ( drawer, look );

	}

	if ( state.paint >= 0 && !drawer.paints [ state.paint ].pixel.value && drawer.paints [ state.paint ].problem.empty ( ) )
		return true;

	impostor_temps temps;
	int32_t batches = ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH ) * ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH );
	bool fine = state.paint >= 0 && drawer.paints [ state.paint ].pixel.value && impostors_begin ( drawer ) && meshes_samples ( drawer, 1 ) && impostors_make ( drawer, *next, temps );
	gpu::view views [ static_cast < int32_t > ( impostor_part::COUNT ) ];
	tools::mark_scope marked ( "far pictures", tools::mark_group::PASS );
	detail_settings before = drawer.detail;

	drawer.detail.error = 0.5f;
	drawer.detail.fade = 0.0f;
	drawer.detail.hide = false;

	for ( int32_t i = 0; i < static_cast < int32_t > ( impostor_part::COUNT ); i++ )
		views [ i ] = gpu::texture_view ( drawer.on, temps.parts [ i ].value ? temps.parts [ i ] : drawer.white );

	for ( int32_t b = 0; fine && b < batches; b++ ) {

		int32_t part = next->far.texels * IMPOSTORS_BATCH;
		int32_t place [ 4 ] = { b % ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH ) * part, b / ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH ) * part, part, part };

		fine = impostors_draw ( drawer, list, *next, temps, b ) && impostors_pass ( drawer, list, next->far, views, 0, place, state.gathers [ next->far.glows ? 1 : 0 ], next->far.texels * IMPOSTORS_OVER );

	}

	for ( int32_t mip = 1; fine && next->far.texels >> mip >= 4; mip++ )
		fine = impostors_shrink ( drawer, list, next->far, mip );

	for ( gpu::texture one : temps.parts )
		gpu::texture_destroy ( drawer.on, one );

	gpu::texture_destroy ( drawer.on, temps.depth );
	drawer.detail = before;
	next->far.made = fine;
	next->far.failed = !fine;

	if ( !fine )
		impostors_drop ( drawer, next->far );

	return true;

}

bool graphics::impostors_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_model_slot& one, const impostor_temps& temps, int32_t batch ) {

	const int32_t outputs [ static_cast < int32_t > ( impostor_part::COUNT ) ] = { REVEAL_COLOR, MESH_OUTPUT_NORMAL, MESH_OUTPUT_DEPTH, REVEAL_WORN, REVEAL_THROUGH, REVEAL_GLOW };
	const impostor_file& far = one.far;
	const float side = static_cast < float > ( IMPOSTORS_BATCH );
	stock::list < mesh_item > items;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, IMPOSTORS_EYE }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::orthographic ( 0.0f, side, -side, 0.0f, IMPOSTORS_EYE - 1.0f, IMPOSTORS_EYE + 1.0f ) * look;
	const float eye [ 3 ] = { side * 0.5f, side * -0.5f, 10000.0f };
	float view_projection [ 16 ];
	mesh_light light;
	bool fine = true;

	stock::bytes_copy ( view_projection, &lens, 64 );
	light.sky = false;
	light.output_axis [ 0 ] = 0.0f;
	light.output_axis [ 1 ] = 0.0f;
	light.output_axis [ 2 ] = 1.0f;
	light.output_axis [ 3 ] = -0.5f;
	light.output_scale = 1.0f;

	for ( int32_t i = 0; i < IMPOSTORS_BATCH * IMPOSTORS_BATCH; i++ ) {

		int32_t column = batch % ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH ) * IMPOSTORS_BATCH + i % IMPOSTORS_BATCH;
		int32_t row = batch / ( IMPOSTORS_ACROSS / IMPOSTORS_BATCH ) * IMPOSTORS_BATCH + i / IMPOSTORS_BATCH;
		impostor_side from;
		mesh_item made;
		const float* ways [ 3 ] = { from.right, from.up, from.toward };
		const float middle [ 3 ] = { static_cast < float > ( i % IMPOSTORS_BATCH ) + 0.5f, -static_cast < float > ( i / IMPOSTORS_BATCH ) - 0.5f, 0.0f };

		impostors_side ( row * IMPOSTORS_ACROSS + column, from );
		made.file = one.path;
		made.casts = false;

		for ( int32_t r = 0; r < 3; r++ ) {

			made.model [ 12 + r ] = middle [ r ];

			for ( int32_t c = 0; c < 3; c++ ) {

				made.model [ c * 4 + r ] = ways [ r ] [ c ] / far.wide;
				made.model [ 12 + r ] -= made.model [ c * 4 + r ] * far.middle [ c ];

			}

		}

		items.push ( stock::move ( made ) );

	}

	for ( int32_t i = 0; fine && i < static_cast < int32_t > ( impostor_part::COUNT ); i++ ) {

		if ( !temps.parts [ i ].value )
			continue;

		gpu::pass_desc pass;

		light.output = outputs [ i ];
		pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, temps.parts [ i ] );
		pass.colors [ 0 ].clear.real [ 3 ] = 0.0f;
		pass.color_count = 1;
		pass.depth.target = gpu::texture_view ( drawer.on, temps.depth );
		pass.depth.clear.depth = 0.0f;
		pass.width = temps.across;
		pass.height = temps.across;
		pass.name = "far sides";

		if ( !gpu::pass_begin ( list, pass ) )
			return false;

		fine = meshes_draw ( drawer, list, view_projection, eye, static_cast < float > ( temps.across ), light, nullptr, items.data ( ), items.count ( ) );
		gpu::pass_end ( list );

	}

	return fine;

}

bool graphics::impostors_pass ( mesh_drawer& drawer, gpu::commands list, const impostor_file& into, const gpu::view* from, int32_t mip, const int32_t* place, gpu::pipeline by, int32_t side ) {

	const impostor_state& state = drawer.impostors;
	int32_t across = into.texels * IMPOSTORS_ACROSS >> mip;
	const int32_t knobs [ 4 ] = { place [ 0 ] * 2, place [ 1 ] * 2, side, ( into.thin ? 1 : 0 ) + ( into.glows ? 2 : 0 ) };
	gpu::view views [ static_cast < int32_t > ( impostor_picture::COUNT ) ];
	gpu::bind_item items [ static_cast < int32_t > ( impostor_part::COUNT ) ];
	gpu::pass_desc pass;

	for ( int32_t i = 0; i < static_cast < int32_t > ( impostor_part::COUNT ); i++ ) {

		items [ i ].slot = state.bindings [ i ];
		items [ i ].picture = from [ i ];

	}

	for ( int32_t i = 0; i < ( into.glows ? 4 : 3 ); i++ ) {

		gpu::view_desc level;

		level.of = into.pictures [ i ];
		level.first_mip = mip;
		level.mips = 1;
		views [ i ] = gpu::view_make ( drawer.on, level );
		pass.colors [ i ].target = views [ i ];
		pass.colors [ i ].load = place [ 0 ] + place [ 1 ] > 0 ? gpu::load_choice::LOAD : gpu::load_choice::CLEAR;
		pass.color_count = i + 1;

	}

	pass.width = across;
	pass.height = across;
	pass.name = "far pictures";

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, state.layouts [ 2 ], items, static_cast < int32_t > ( impostor_part::COUNT ) );
	bool fine = set.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, static_cast < float > ( place [ 0 ] ), static_cast < float > ( place [ 1 ] ), static_cast < float > ( place [ 2 ] ), static_cast < float > ( place [ 3 ] ) );
		gpu::scissor_set ( list, place [ 0 ], place [ 1 ], place [ 2 ], place [ 3 ] );
		fine = gpu::pipeline_set ( list, by ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw_data ( list, knobs, sizeof ( knobs ) ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	for ( gpu::view one : views )
		gpu::view_destroy ( drawer.on, one );

	return fine;

}

bool graphics::impostors_shrink ( mesh_drawer& drawer, gpu::commands list, const impostor_file& of, int32_t mip ) {

	gpu::view white = gpu::texture_view ( drawer.on, drawer.white );
	gpu::view views [ static_cast < int32_t > ( impostor_part::COUNT ) ] = { white, white, white, white, white, white };
	const int32_t takes [ static_cast < int32_t > ( impostor_picture::COUNT ) ] = { static_cast < int32_t > ( impostor_part::COLOR ), static_cast < int32_t > ( impostor_part::NORMALS ), static_cast < int32_t > ( impostor_part::WORN ), static_cast < int32_t > ( impostor_part::GLOW ) };
	int32_t across = of.texels * IMPOSTORS_ACROSS >> mip;
	const int32_t place [ 4 ] = { 0, 0, across, across };

	for ( int32_t i = 0; i < ( of.glows ? 4 : 3 ); i++ ) {

		gpu::view_desc above;

		above.of = of.pictures [ i ];
		above.first_mip = mip - 1;
		above.mips = 1;
		views [ takes [ i ] ] = gpu::view_make ( drawer.on, above );

	}

	bool fine = impostors_pass ( drawer, list, of, views, mip, place, drawer.impostors.shrinks [ of.glows ? 1 : 0 ], 1 );

	for ( int32_t i = 0; i < ( of.glows ? 4 : 3 ); i++ )
		gpu::view_destroy ( drawer.on, views [ takes [ i ] ] );

	return fine;

}