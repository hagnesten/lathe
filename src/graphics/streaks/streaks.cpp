#include "graphics/streaks/streaks.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/shaders/shaders.h"
#include "graphics/steadying/steadying.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::streaks_boxes_source =
	"struct streak_box {\n"
	"\tfloat4 middle;\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 moved_x;\n"
	"\tfloat4 moved_y;\n"
	"\tfloat4 moved_z;\n"
	"}\n"
	"\n"
	"struct streak_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 middle;\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 moved_x;\n"
	"\tfloat4 moved_y;\n"
	"\tfloat4 moved_z;\n"
	"}\n"
	"\n"
	"[draw] uniform streak_lens {\n"
	"\tfloat4 right;\n"
	"\tfloat4 up;\n"
	"\tfloat4 ahead;\n"
	"\tfloat4 deep_by;\n"
	"\tfloat4 view;\n"
	"\tfloat4 size;\n"
	"}\n"
	"\n"
	"[material] texture2d streak_deep;\n"
	"\n"
	"float3 streak_seen ( float3 world ) {\n"
	"\tfloat3 gap = world - float3 ( streak_lens.view.zw, streak_lens.size.z );\n"
	"\tfloat away = dot ( gap, streak_lens.ahead.xyz );\n"
	"\tfloat by = streak_lens.ahead.w > 0.5 ? 1.0 : away;\n"
	"\tfloat2 on = float2 ( dot ( gap, streak_lens.right.xyz ) / streak_lens.right.w, dot ( gap, streak_lens.up.xyz ) / streak_lens.up.w );\n"
	"\treturn float3 ( on + streak_lens.view.xy * by, by );\n"
	"}\n"
	"\n"
	"vertex streak_to_pixel streak_vertex ( streak_box from, uint corner : vertex_index ) {\n"
	"\tstreak_to_pixel out;\n"
	"\tuint face = corner / 6u;\n"
	"\tuint turn = corner % 6u;\n"
	"\tfloat a = turn == 1u || turn == 2u || turn == 4u ? 1.0 : -1.0;\n"
	"\tfloat b = turn == 2u || turn == 4u || turn == 5u ? 1.0 : -1.0;\n"
	"\tfloat side = ( face & 1u ) == 0u ? 1.0 : -1.0;\n"
	"\tfloat3 at = float3 ( a * side, b, side );\n"
	"\tif ( face / 2u == 1u )\n"
	"\t\tat = at.zxy;\n"
	"\tif ( face / 2u == 2u )\n"
	"\t\tat = at.yzx;\n"
	"\tfloat3 seen = streak_seen ( from.middle.xyz + from.across.xyz * at.x + from.up.xyz * at.y + from.forward.xyz * at.z );\n"
	"\tout.position = float4 ( seen.xy, 0.0, seen.z );\n"
	"\tout.middle = from.middle;\n"
	"\tout.across = from.across;\n"
	"\tout.up = from.up;\n"
	"\tout.forward = from.forward;\n"
	"\tout.moved_x = from.moved_x;\n"
	"\tout.moved_y = from.moved_y;\n"
	"\tout.moved_z = from.moved_z;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float streak_along ( float3 gap, float3 axis ) {\n"
	"\treturn abs ( dot ( gap, axis ) ) / max ( dot ( axis, axis ), 0.00000001 );\n"
	"}\n"
	"\n"
	"pixel float4 streak_pixel ( streak_to_pixel from ) {\n"
	"\tfloat depth = load ( streak_deep, int2 ( from.position.xy ), 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\tdiscard;\n"
	"\tfloat4 by = streak_lens.deep_by;\n"
	"\tfloat away = ( by.x * depth + by.y ) / ( by.z * depth + by.w );\n"
	"\tfloat2 on = from.position.xy / streak_lens.size.xy * 2.0 - 1.0;\n"
	"\tfloat2 aside = ( float2 ( on.x, -on.y ) - streak_lens.view.xy ) * float2 ( streak_lens.right.w, streak_lens.up.w ) * ( streak_lens.ahead.w > 0.5 ? 1.0 : away );\n"
	"\tfloat3 world = float3 ( streak_lens.view.zw, streak_lens.size.z ) + streak_lens.ahead.xyz * away + streak_lens.right.xyz * aside.x + streak_lens.up.xyz * aside.y;\n"
	"\tfloat3 gap = world - from.middle.xyz;\n"
	"\tif ( max ( max ( streak_along ( gap, from.across.xyz ), streak_along ( gap, from.up.xyz ) ), streak_along ( gap, from.forward.xyz ) ) > 1.0 )\n"
	"\t\tdiscard;\n"
	"\tfloat4 spot = float4 ( world, 1.0 );\n"
	"\tfloat3 now = streak_seen ( world );\n"
	"\tfloat3 before = streak_seen ( float3 ( dot ( from.moved_x, spot ), dot ( from.moved_y, spot ), dot ( from.moved_z, spot ) ) );\n"
	"\tif ( before.z <= 0.0 )\n"
	"\t\tdiscard;\n"
	"\treturn float4 ( ( now.xy / now.z - before.xy / before.z ) * float2 ( 0.5, -0.5 ) * streak_lens.size.xy, 0.0, 0.0 );\n"
	"}";

constinit const char* const graphics::streaks_shader_source =
	"\n"
	"\n"
	"pixel float4 streaks_whole ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy * post_knobs.e.zw );\n"
	"\tfloat depth = load ( post_source, at, 0 ).r;\n"
	"\tfloat2 moved = load ( post_glow, at, 0 ).xy / post_knobs.e.zw;\n"
	"\tfloat4 spot = float4 ( from.uv.x * 2.0 - 1.0, 1.0 - from.uv.y * 2.0, max ( depth, 0.00000001 ), 1.0 );\n"
	"\tfloat4 before = post_knobs.a * spot.x + post_knobs.b * spot.y + post_knobs.c * spot.z + post_knobs.d;\n"
	"\tif ( post_knobs.f.x > 0.0 && before.w > 0.0 )\n"
	"\t\tmoved += ( spot.xy - before.xy / before.w ) * float2 ( 0.5, -0.5 ) * post_knobs.e.xy * post_knobs.f.x;\n"
	"\tfloat far = length ( moved );\n"
	"\tif ( far > post_knobs.f.y )\n"
	"\t\tmoved *= post_knobs.f.y / far;\n"
	"\tfloat4 by = post_knobs.g;\n"
	"\treturn float4 ( moved, min ( ( by.x * depth + by.y ) / ( by.z * depth + by.w ), 60000.0 ), min ( far, post_knobs.f.y ) );\n"
	"}\n"
	"\n"
	"pixel float4 streaks_tiles ( post_to_pixel from ) {\n"
	"\tint tile = int ( post_knobs.f.z );\n"
	"\tint2 at = int2 ( from.position.xy ) * tile;\n"
	"\tint2 last = int2 ( post_knobs.e.xy ) - 1;\n"
	"\tfloat4 farthest = float4 ( 0.0 );\n"
	"\tfor ( int y = 0; y < tile; y++ )\n"
	"\t\tfor ( int x = 0; x < tile; x++ ) {\n"
	"\t\t\tfloat4 one = load ( post_source, min ( at + int2 ( x, y ), last ), 0 );\n"
	"\t\t\tif ( one.a > farthest.a )\n"
	"\t\t\t\tfarthest = one;\n"
	"\t\t}\n"
	"\treturn farthest;\n"
	"}\n"
	"\n"
	"pixel float4 streaks_around ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( ceil ( post_knobs.e.xy / post_knobs.f.z ) ) - 1;\n"
	"\tfloat4 farthest = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tfloat4 one = load ( post_source, clamp ( at + int2 ( i % 3 - 1, i / 3 - 1 ), int2 ( 0, 0 ), last ), 0 );\n"
	"\t\tif ( one.a > farthest.a )\n"
	"\t\t\tfarthest = one;\n"
	"\t}\n"
	"\treturn farthest;\n"
	"}\n"
	"\n"
	"pixel float4 streaks_blur ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( post_knobs.e.xy ) - 1;\n"
	"\tfloat4 own = load ( post_source, at, 0 );\n"
	"\tfloat4 widest = load ( post_eye, at / int ( post_knobs.f.z ), 0 );\n"
	"\tif ( widest.a < 0.5 )\n"
	"\t\treturn own;\n"
	"\tfloat4 here = load ( post_glow, at, 0 );\n"
	"\tint steps = int ( post_knobs.f.w );\n"
	"\tfloat loose = float ( ( ( ( at.x + at.y ) & 3 ) << 2 ) + ( at.x & 3 ) ) * 0.0625 + 0.03125;\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat left = 0.0;\n"
	"\tfor ( int i = 0; i < steps; i++ ) {\n"
	"\t\tfloat share = ( float ( i ) + loose ) / float ( steps ) - 0.5;\n"
	"\t\tint2 there = clamp ( int2 ( floor ( float2 ( at ) + 0.5 + widest.xy * share ) ), int2 ( 0, 0 ), last );\n"
	"\t\tfloat4 met = load ( post_glow, there, 0 );\n"
	"\t\tfloat apart = clamp ( ( met.z - here.z ) * 25.0 / max ( min ( met.z, here.z ), 0.001 ), -0.5, 0.5 );\n"
	"\t\tfloat away = abs ( share ) * widest.a;\n"
	"\t\tfloat weight = ( 0.5 + apart ) * clamp ( here.a * 0.5 - away + 1.0, 0.0, 1.0 ) + ( 0.5 - apart ) * clamp ( met.a * 0.5 - away + 1.0, 0.0, 1.0 );\n"
	"\t\tsum += load ( post_source, there, 0 ).rgb * weight;\n"
	"\t\tleft += 1.0 - weight;\n"
	"\t}\n"
	"\treturn float4 ( ( sum + own.rgb * left ) / float ( steps ), own.a );\n"
	"}";

bool graphics::streaks_begin ( streak_drawer& drawer, gpu::device on ) {

	drawer = streak_drawer ( );
	drawer.on = on;
	drawer.rows.name = "moving boxes";

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( streaks_boxes_source, "streak_vertex", vertex_code, drawer.problem ) || !shaders_compile ( streaks_boxes_source, "streak_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.deep_binding = shaders_binding ( pixel_code.reflect, "streak_deep" );

	if ( shaders_layouts ( on, stages, 2, drawer.layouts ) && drawer.vertex.value && drawer.pixel.value ) {

		desc.vertex = drawer.vertex;
		desc.pixel = drawer.pixel;
		desc.layout_count = 3;

		for ( int32_t i = 0; i < 3; i++ )
			desc.layouts [ i ] = drawer.layouts [ i ];

		desc.draw_data_size = sizeof ( crease_lens );
		desc.streams [ 0 ].stride = STREAKS_ROW_BYTES;
		desc.streams [ 0 ].per_instance = true;
		desc.stream_count = 1;

		for ( int32_t i = 0; i < STREAKS_ROW_BYTES / 16; i++ )
			desc.attributes [ i ] = gpu::vertex_attribute { i, 0, gpu::vertex_format::FLOAT4, i * 16 };

		desc.attribute_count = STREAKS_ROW_BYTES / 16;
		desc.shape = gpu::topology::TRIANGLES;
		desc.culling = gpu::cull::NONE;
		desc.colors [ 0 ] = gpu::format::RG16_FLOAT;
		desc.color_count = 1;
		desc.name = "moving boxes";
		drawer.pipeline = gpu::pipeline_make ( on, desc );

	}

	if ( !drawer.pipeline.value )
		drawer.problem = stock::text ( "the shaders that follow moving things could not be made" );

	return drawer.pipeline.value != 0;

}

void graphics::streaks_end ( streak_drawer& drawer ) {

	instances_drop ( drawer.on, drawer.rows );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = streak_drawer ( );

}

bool graphics::streaks_post_begin ( post_drawer& drawer, const char* source ) {

	const char* names [ POST_STREAK_PASSES ] = { "streaks_whole", "streaks_tiles", "streaks_around", "streaks_blur" };

	for ( int32_t i = 0; i < POST_STREAK_PASSES; i++ ) {

		shade::result code;

		if ( !shaders_compile ( source, names [ i ], code, drawer.problem ) )
			return false;

		drawer.streak_shaders [ i ] = shaders_make ( drawer.on, code );
		drawer.streak_pipelines [ i ] = post_pipeline ( drawer, drawer.streak_shaders [ i ], drawer.light, gpu::blend_desc ( ), names [ i ] );

		if ( drawer.streak_pipelines [ i ].value )
			continue;

		drawer.problem = stock::text ( "the pipelines that blur what moves could not be made" );

		return false;

	}

	return true;

}

void graphics::streaks_post_end ( post_drawer& drawer ) {

	for ( int32_t i = 0; i < POST_STREAK_PASSES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.streak_pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.streak_shaders [ i ] );

	}

}

bool graphics::streaks_make ( streak_drawer& drawer, int32_t width, int32_t height, const crease_picture& surfaces, streak_picture& out ) {

	gpu::texture_desc desc;
	gpu::bind_item item;

	out = streak_picture ( );
	out.width = width;
	out.height = height;
	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RG16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "own motion";
	out.own = gpu::texture_make ( drawer.on, desc );
	item.slot = drawer.deep_binding;
	item.picture = gpu::texture_view ( drawer.on, surfaces.deep );
	out.set = out.own.value ? gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], &item, 1 ) : gpu::bind_set ( );

	if ( !out.set.value )
		streaks_drop ( drawer.on, out );

	return out.set.value != 0;

}

bool graphics::streaks_blur_make ( post_drawer& drawer, int32_t width, int32_t height, streak_picture& out ) {

	gpu::texture* all [ 4 ] = { &out.whole, &out.tiles, &out.around, &out.light };
	const char* names [ 4 ] = { "whole motion", "motion tiles", "motion around", "moved light" };
	bool fine = true;

	out.blur_width = width;
	out.blur_height = height;
	out.tile = ( height + STREAKS_TILES_HIGH - 1 ) / STREAKS_TILES_HIGH;

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::texture_desc desc;
		bool small = i == 1 || i == 2;

		desc.width = small ? ( width + out.tile - 1 ) / out.tile : width;
		desc.height = small ? ( height + out.tile - 1 ) / out.tile : height;
		desc.pixels = drawer.light;
		desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		desc.name = names [ i ];
		*all [ i ] = gpu::texture_make ( drawer.on, desc );
		fine = fine && all [ i ]->value;

	}

	if ( !fine )
		streaks_blur_drop ( drawer.on, out );

	return fine;

}

void graphics::streaks_blur_drop ( gpu::device on, streak_picture& which ) {

	gpu::texture* all [ 4 ] = { &which.whole, &which.tiles, &which.around, &which.light };

	for ( gpu::texture* one : all ) {

		gpu::texture_destroy ( on, *one );
		*one = gpu::texture ( );

	}

	which.known = false;

}

void graphics::streaks_drop ( gpu::device on, streak_picture& which ) {

	streaks_blur_drop ( on, which );
	gpu::bind_set_destroy ( on, which.set );
	gpu::texture_destroy ( on, which.own );
	which = streak_picture ( );

}

bool graphics::streaks_row ( const streak_mover& mover, const float* low, const float* high, streak_row& out ) {

	stock::matrix4 model;
	stock::matrix4 before;
	stock::matrix4 back;

	stock::bytes_copy ( &model, mover.model, 64 );
	stock::bytes_copy ( &before, mover.before, 64 );

	if ( !stock::invert ( model, back ) )
		return false;

	stock::matrix4 moved = before * back;
	stock::vector4 middle = model * stock::vector4 { ( low [ 0 ] + high [ 0 ] ) * 0.5f, ( low [ 1 ] + high [ 1 ] ) * 0.5f, ( low [ 2 ] + high [ 2 ] ) * 0.5f, 1.0f };
	float* axes [ 3 ] = { out.across, out.up, out.forward };

	stock::bytes_copy ( out.middle, &middle, 12 );

	for ( int32_t a = 0; a < 3; a++ ) {

		stock::vector4 column = model.columns [ a ];
		float length = stock::sqrt ( column.x * column.x + column.y * column.y + column.z * column.z );
		float half = ( stock::max ( ( high [ a ] - low [ a ] ) * 0.5f * length, 0.0f ) + STREAKS_THIN ) / stock::max ( length, 0.000001f );

		axes [ a ] [ 0 ] = column.x * half;
		axes [ a ] [ 1 ] = column.y * half;
		axes [ a ] [ 2 ] = column.z * half;

	}

	for ( int32_t c = 0; c < 4; c++ ) {

		out.moved [ 0 ] [ c ] = moved.columns [ c ].x;
		out.moved [ 1 ] [ c ] = moved.columns [ c ].y;
		out.moved [ 2 ] [ c ] = moved.columns [ c ].z;

	}

	return true;

}

void graphics::streaks_bones ( const streak_mover& mover, const mesh_model_slot& file, stock::list < streak_row >& out ) {

	if ( mover.pose.count ( ) != file.nodes.count ( ) || mover.pose_before.count ( ) != file.nodes.count ( ) || file.skinning.boxes.empty ( ) )
		return;

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > now;
	stock::list < stock::matrix4 > then;
	stock::matrix4 model;
	stock::matrix4 before;

	models::model_deltas ( file.nodes, mover.pose, deltas );
	skinning_joints ( file.skins, file.nodes, deltas, now );
	models::model_deltas ( file.nodes, mover.pose_before, deltas );
	skinning_joints ( file.skins, file.nodes, deltas, then );
	stock::bytes_copy ( &model, mover.model, 64 );
	stock::bytes_copy ( &before, mover.before, 64 );

	for ( int32_t j = 0; j < file.skinning.boxes.count ( ) && j < now.count ( ) && j < then.count ( ); j++ ) {

		const skin_box& box = file.skinning.boxes [ j ];
		streak_mover bone;
		streak_row row;
		stock::matrix4 at = model * now [ j ];
		stock::matrix4 was = before * then [ j ];

		stock::bytes_copy ( bone.model, &at, 64 );
		stock::bytes_copy ( bone.before, &was, 64 );

		if ( box.any && streaks_row ( bone, box.low, box.high, row ) )
			out.push ( row );

	}

}

bool graphics::streaks_boxes ( streak_drawer& drawer, const mesh_drawer& meshes, gpu::commands list, const stock::list < streak_mover >& movers, const float* view_projection, const float* eye, streak_picture& into ) {

	gpu::pass_desc pass;
	crease_lens lens;
	int64_t offset = 0;
	stock::list < streak_row > rows;

	for ( int32_t i = 0; i < movers.count ( ); i++ ) {

		const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
		const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };
		int32_t slot = movers [ i ].file.empty ( ) ? -1 : modeling_find ( meshes, movers [ i ].file );
		streak_row row;

		if ( ( slot < 0 && !movers [ i ].file.empty ( ) ) || !streaks_row ( movers [ i ], slot < 0 ? low : meshes.files [ slot ].low, slot < 0 ? high : meshes.files [ slot ].high, row ) )
			continue;

		rows.push ( row );

		if ( slot >= 0 )
			streaks_bones ( movers [ i ], meshes.files [ slot ], rows );

	}

	int64_t bytes = static_cast < int64_t > ( rows.count ( ) ) * STREAKS_ROW_BYTES;
	uint8_t* filled = rows.empty ( ) ? nullptr : instances_take ( drawer.on, drawer.rows, bytes, offset );
	int32_t count = filled ? rows.count ( ) : 0;

	if ( filled )
		stock::bytes_copy ( filled, rows.data ( ), bytes );

	creases_lens ( view_projection, eye, lens );
	lens.middle [ 2 ] = eye [ 0 ];
	lens.middle [ 3 ] = eye [ 1 ];
	lens.size [ 0 ] = static_cast < float > ( into.width );
	lens.size [ 1 ] = static_cast < float > ( into.height );
	lens.size [ 2 ] = eye [ 2 ];
	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.own );
	pass.color_count = 1;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "moving boxes";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
	gpu::scissor_set ( list, 0, 0, into.width, into.height );

	bool fine = count == 0 || ( gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, &lens, sizeof ( crease_lens ) ) && gpu::bind_set_use ( list, 2, into.set ) && gpu::vertices_set ( list, 0, drawer.rows.buffer, offset ) && gpu::draw ( list, 36, count ) );

	gpu::pass_end ( list );

	return fine;

}

float graphics::streaks_back ( const streak_picture& before, const streak_frame& now, float shutter, float* out ) {

	double step = now.time - before.time;

	steadying_back ( now.view_projection, now.origin, before.view_projection, before.origin, out );

	if ( !before.known || before.camera != now.camera || step <= 0.0 || step > STREAKS_LONGEST_STEP )
		return 0.0f;

	return shutter / static_cast < float > ( step );

}

bool graphics::streaks_draw ( post_drawer& drawer, gpu::commands list, gpu::texture light, const crease_picture& surfaces, const streak_frame& now, const streak_settings& settings, streak_picture& into ) {

	tools::mark_scope marked ( "motion", tools::mark_group::PASS );
	float knobs [ POST_KNOBS ] = { };

	const gpu::texture_desc* lit = gpu::texture_about ( drawer.on, light );

	if ( into.whole.value && ( into.blur_width != lit->width || into.blur_height != lit->height ) )
		streaks_blur_drop ( drawer.on, into );

	if ( !into.whole.value && !streaks_blur_make ( drawer, lit->width, lit->height, into ) )
		return false;

	int32_t across = ( into.blur_width + into.tile - 1 ) / into.tile;
	int32_t down = ( into.blur_height + into.tile - 1 ) / into.tile;
	crease_lens lens;

	creases_lens ( now.view_projection, now.eye, lens );
	knobs [ 20 ] = streaks_back ( into, now, settings.shutter, knobs ) * settings.camera;
	knobs [ 16 ] = static_cast < float > ( into.blur_width );
	knobs [ 17 ] = static_cast < float > ( into.blur_height );
	knobs [ 18 ] = static_cast < float > ( into.width ) / knobs [ 16 ];
	knobs [ 19 ] = static_cast < float > ( into.height ) / knobs [ 17 ];
	knobs [ 21 ] = settings.most * static_cast < float > ( into.blur_height );
	knobs [ 22 ] = static_cast < float > ( into.tile );
	knobs [ 23 ] = static_cast < float > ( settings.steps );

	for ( int32_t i = 0; i < 4; i++ )
		knobs [ 24 + i ] = lens.deep_by [ i ];

	const gpu::texture parts [ POST_PICTURES ] = { surfaces.deep, into.own };
	const gpu::texture whole [ POST_PICTURES ] = { into.whole };
	const gpu::texture tiled [ POST_PICTURES ] = { into.tiles };
	const gpu::texture mixed [ POST_PICTURES ] = { light, into.whole, into.around };

	into.camera = now.camera;
	into.time = now.time;
	into.known = true;
	stock::bytes_copy ( into.origin, now.origin, 24 );
	stock::bytes_copy ( into.view_projection, now.view_projection, 64 );

	return post_pass ( drawer, list, drawer.streak_pipelines [ 0 ], into.whole, into.blur_width, into.blur_height, false, parts, knobs, "whole motion" )
		&& post_pass ( drawer, list, drawer.streak_pipelines [ 1 ], into.tiles, across, down, false, whole, knobs, "motion tiles" )
		&& post_pass ( drawer, list, drawer.streak_pipelines [ 2 ], into.around, across, down, false, tiled, knobs, "motion around" )
		&& post_pass ( drawer, list, drawer.streak_pipelines [ 3 ], into.light, into.blur_width, into.blur_height, false, mixed, knobs, "moved light" );

}