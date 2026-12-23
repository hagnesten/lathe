#include "graphics/finishes/finishes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/formats/formats.h"
#include "gpu/frames/frames.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::finishes_shader_source =
	"struct finish_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"struct finish_made {\n"
	"\tfloat4 color : target0;\n"
	"\tfloat4 surface : target1;\n"
	"}\n"
	"\n"
	"[material] uniform finish_of {\n"
	"\tfloat4 base_color;\n"
	"\tfloat4 base;\n"
	"\tfloat4 paint_color;\n"
	"\tfloat4 paint;\n"
	"\tfloat4 across;\n"
	"\tfloat4 down;\n"
	"\tfloat4 worn;\n"
	"\tfloat4 places [ 4 ];\n"
	"\tfloat4 scrapes;\n"
	"\tfloat4 stuck;\n"
	"}\n"
	"\n"
	"[material] texture2d finish_base;\n"
	"[material] texture2d finish_base_surface;\n"
	"[material] texture2d finish_paint;\n"
	"[material] texture2d finish_paint_surface;\n"
	"[material] texture2d finish_cover;\n"
	"[material] texture2d finish_worn;\n"
	"[material] texture2d finish_sticker1;\n"
	"[material] texture2d finish_sticker2;\n"
	"[material] texture2d finish_sticker3;\n"
	"[material] texture2d finish_sticker4;\n"
	"[material] sampler finish_repeat;\n"
	"[material] sampler finish_clamp;\n"
	"\n"
	"vertex finish_to_pixel finish_vertex ( uint corner : vertex_index ) {\n"
	"\tfinish_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0, 1 );\n"
	"\tout.uv = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float finish_speck ( float2 at ) {\n"
	"\tuint mixed = uint ( at.x ) * 1597334677u ^ uint ( at.y ) * 3812015801u;\n"
	"\tmixed = ( mixed ^ ( mixed >> 15u ) ) * 2654435761u;\n"
	"\treturn float ( mixed >> 8u ) / 16777216.0;\n"
	"}\n"
	"\n"
	"float finish_specks ( float2 at ) {\n"
	"\tfloat2 whole = floor ( at );\n"
	"\tfloat2 part = at - whole;\n"
	"\tpart = part * part * ( 3.0 - 2.0 * part );\n"
	"\tfloat above = lerp ( finish_speck ( whole ), finish_speck ( whole + float2 ( 1, 0 ) ), part.x );\n"
	"\tfloat below = lerp ( finish_speck ( whole + float2 ( 0, 1 ) ), finish_speck ( whole + float2 ( 1, 1 ) ), part.x );\n"
	"\treturn lerp ( above, below, part.y );\n"
	"}\n"
	"\n"
	"float finish_kept ( float early, float wear, float edge ) {\n"
	"\treturn saturate ( ( 1.0 - wear * ( 1.0 + edge ) - early ) / edge + 1.0 );\n"
	"}\n"
	"\n"
	"float4 finish_stick ( float4 seen, float2 at, float shown ) {\n"
	"\tbool inside = at.x >= 0 && at.y >= 0 && at.x <= 1 && at.y <= 1;\n"
	"\treturn float4 ( seen.rgb, inside ? seen.a * shown : 0.0 );\n"
	"}\n"
	"\n"
	"float2 finish_place ( float2 uv, float4 place ) {\n"
	"\tfloat2 away = uv - place.xy;\n"
	"\treturn float2 ( dot ( away, place.zw ), dot ( away, float2 ( -place.w, place.z ) ) ) + 0.5;\n"
	"}\n"
	"\n"
	"void finish_over ( inout finish_made made, float4 sticker, float rough ) {\n"
	"\tmade.color.rgb = lerp ( made.color.rgb, sticker.rgb, sticker.a );\n"
	"\tmade.surface.gb = lerp ( made.surface.gb, float2 ( rough, 0 ), sticker.a );\n"
	"}\n"
	"\n"
	"pixel finish_made finish_pixel ( finish_to_pixel from ) {\n"
	"\tfinish_made made;\n"
	"\tfloat2 at = float2 ( dot ( finish_of.across.xyz, float3 ( from.uv, 1 ) ), dot ( finish_of.down.xyz, float3 ( from.uv, 1 ) ) );\n"
	"\tfloat4 metal = sample ( finish_base_surface, finish_repeat, from.uv );\n"
	"\tfloat4 coat = sample ( finish_paint, finish_repeat, at ) * finish_of.paint_color;\n"
	"\tfloat4 coat_metal = sample ( finish_paint_surface, finish_repeat, at );\n"
	"\tfloat4 mapped = sample ( finish_worn, finish_repeat, from.uv );\n"
	"\tfloat2 spot = from.uv + finish_of.worn.xy;\n"
	"\tfloat specks = finish_specks ( spot * 9.0 ) * 0.5 + finish_specks ( spot * 31.0 ) * 0.3 + finish_specks ( spot * 97.0 ) * 0.2;\n"
	"\tspecks = saturate ( ( specks - 0.5 ) * 1.6 + 0.5 );\n"
	"\tfloat early = finish_of.worn.z > 0 ? mapped.r : specks;\n"
	"\tfloat edge = finish_of.paint.z;\n"
	"\tfloat covered = sample ( finish_cover, finish_repeat, from.uv ).r * coat.a * finish_kept ( early, finish_of.paint.w, edge );\n"
	"\tmade.color = sample ( finish_base, finish_repeat, from.uv ) * finish_of.base_color;\n"
	"\tmade.color.rgb = lerp ( made.color.rgb, coat.rgb, covered );\n"
	"\tmade.surface = float4 ( 1, finish_of.base.y * metal.g, finish_of.base.x * metal.b, 1 );\n"
	"\tmade.surface.gb = lerp ( made.surface.gb, float2 ( finish_of.paint.y * coat_metal.g, finish_of.paint.x * coat_metal.b ), covered );\n"
	"\tfloat2 a = finish_place ( from.uv, finish_of.places [ 0 ] );\n"
	"\tfloat2 b = finish_place ( from.uv, finish_of.places [ 1 ] );\n"
	"\tfloat2 c = finish_place ( from.uv, finish_of.places [ 2 ] );\n"
	"\tfloat2 d = finish_place ( from.uv, finish_of.places [ 3 ] );\n"
	"\tfloat rough = finish_of.base.z;\n"
	"\tfinish_over ( made, finish_stick ( sample ( finish_sticker1, finish_clamp, a ), a, finish_of.stuck.x * finish_kept ( specks, finish_of.scrapes.x, edge ) ), rough );\n"
	"\tfinish_over ( made, finish_stick ( sample ( finish_sticker2, finish_clamp, b ), b, finish_of.stuck.y * finish_kept ( specks, finish_of.scrapes.y, edge ) ), rough );\n"
	"\tfinish_over ( made, finish_stick ( sample ( finish_sticker3, finish_clamp, c ), c, finish_of.stuck.z * finish_kept ( specks, finish_of.scrapes.z, edge ) ), rough );\n"
	"\tfinish_over ( made, finish_stick ( sample ( finish_sticker4, finish_clamp, d ), d, finish_of.stuck.w * finish_kept ( specks, finish_of.scrapes.w, edge ) ), rough );\n"
	"\treturn made;\n"
	"}\n"
	"\n"
	"pixel finish_made finish_shrink ( finish_to_pixel from ) {\n"
	"\tfinish_made made;\n"
	"\tmade.color = sample_level ( finish_base, finish_clamp, from.uv, 0 );\n"
	"\tmade.surface = sample_level ( finish_base_surface, finish_clamp, from.uv, 0 );\n"
	"\treturn made;\n"
	"}";

bool graphics::finishes_begin ( mesh_drawer& drawer, gpu::format color ) {

	const char* names [ FINISHES_PICTURES ] = { "finish_base", "finish_base_surface", "finish_paint", "finish_paint_surface", "finish_cover", "finish_worn", "finish_sticker1", "finish_sticker2", "finish_sticker3", "finish_sticker4" };
	finish_drawer& by = drawer.finishing;
	shade::result vertex_code;
	shade::result pixel_code;
	shade::result shrink_code;

	if ( !shaders_compile ( finishes_shader_source, "finish_vertex", vertex_code, drawer.problem ) || !shaders_compile ( finishes_shader_source, "finish_pixel", pixel_code, drawer.problem ) || !shaders_compile ( finishes_shader_source, "finish_shrink", shrink_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };

	by.vertex = shaders_make ( drawer.on, vertex_code );
	by.pixel = shaders_make ( drawer.on, pixel_code );
	by.shrink_pixel = shaders_make ( drawer.on, shrink_code );

	for ( int32_t p = 0; p < FINISHES_PICTURES; p++ )
		by.pictures [ p ] = shaders_binding ( pixel_code.reflect, names [ p ] );

	by.repeat = shaders_binding ( pixel_code.reflect, "finish_repeat" );
	by.clamp = shaders_binding ( pixel_code.reflect, "finish_clamp" );
	by.values = shaders_binding ( pixel_code.reflect, "finish_of" );

	if ( shaders_layouts ( drawer.on, stages, 2, by.layouts ) ) {

		by.pipeline = finishes_pipeline ( drawer, by.pixel, color );
		by.shrink = finishes_pipeline ( drawer, by.shrink_pixel, color );

	}

	if ( !by.pipeline.value || !by.shrink.value )
		drawer.problem = stock::text ( "the pipelines that paint finishes could not be made" );

	return by.pipeline.value && by.shrink.value;

}

gpu::pipeline graphics::finishes_pipeline ( mesh_drawer& drawer, gpu::shader pixel, gpu::format color ) {

	gpu::pipeline_desc desc;

	desc.vertex = drawer.finishing.vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.finishing.layouts [ i ];

	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.colors [ 1 ] = gpu::format::RGBA8_UNORM;
	desc.color_count = 2;
	desc.name = "finishes";

	return gpu::pipeline_make ( drawer.on, desc );

}

void graphics::finishes_end ( mesh_drawer& drawer ) {

	finish_drawer& by = drawer.finishing;

	for ( material_slot& one : drawer.looks )
		finishes_drop ( drawer, one.finish );

	gpu::pipeline_destroy ( drawer.on, by.pipeline );
	gpu::pipeline_destroy ( drawer.on, by.shrink );
	gpu::shader_destroy ( drawer.on, by.vertex );
	gpu::shader_destroy ( drawer.on, by.pixel );
	gpu::shader_destroy ( drawer.on, by.shrink_pixel );

	for ( gpu::bind_layout one : by.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

}

void graphics::finishes_fill ( mesh_drawer& drawer, material_slot& made ) {

	const char* baked [ 3 ] = { "color", "metal", "rough" };
	finish_look& look = made.finish;
	stock::list < stock::text > paint_files;

	finishes_drop ( drawer, look );
	made.failed = !models::finishing_read ( made.path, look.asked );

	if ( made.failed )
		made.problem = stock::writer ( ).add ( "the finish of " ).add ( stock::text ( made.path.get ( ), stock::text ( made.path.get ( ) ).find ( "|" ) ) ).add ( " cannot be read: its file names together may have " ).number ( FINISHING_LETTERS_MOST ).add ( " letters" ).take ( );

	if ( !made.failed && !look.asked.material.empty ( ) )
		made.failed = !models::material_load ( drawer.content_root, stock::text ( look.asked.material.get ( ) ), made.look, made.files, made.problem );

	look.paint = models::material ( );

	if ( !look.asked.paint.empty ( ) && !models::material_inherit ( drawer.content_root, stock::text ( look.asked.paint.get ( ) ), look.paint, paint_files, made.problem ) ) {

		look.asked.paint = stock::name ( );
		look.paint = models::material ( );

	}

	for ( const stock::text& file : paint_files )
		made.files.push ( file );

	for ( const char* part : baked )
		for ( int32_t i = made.look.links.count ( ) - 1; i >= 0; i-- )
			if ( made.look.links [ i ].part == part )
				made.look.links.remove ( i );

	look.wanted = !made.failed;

}

void graphics::finishes_drop ( mesh_drawer& drawer, finish_look& look ) {

	if ( look.bytes > 0 ) {

		finishes_forget ( drawer, look.color );
		finishes_forget ( drawer, look.surface );
		gpu::texture_destroy ( drawer.on, look.color );
		gpu::texture_destroy ( drawer.on, look.surface );
		drawer.finishing.bytes -= look.bytes;

	}

	look.color = gpu::texture ( );
	look.surface = gpu::texture ( );
	look.bytes = 0;
	look.wanted = false;

}

void graphics::finishes_forget ( mesh_drawer& drawer, gpu::texture which ) {

	for ( int32_t i = drawer.materials.count ( ) - 1; i >= 0; i-- ) {

		bool shows = false;

		for ( uint32_t picture : drawer.materials [ i ].pictures )
			shows = shows || picture == which.value;

		if ( !shows )
			continue;

		gpu::bind_set_destroy ( drawer.on, drawer.materials [ i ].set );
		drawer.materials.remove_fast ( i );

	}

	for ( int32_t i = drawer.shadow_sets.count ( ) - 1; i >= 0; i-- ) {

		if ( drawer.shadow_sets [ i ].texture != which.value )
			continue;

		gpu::bind_set_destroy ( drawer.on, drawer.shadow_sets [ i ].set );
		drawer.shadow_sets.remove_fast ( i );

	}

}

int64_t graphics::finishes_bytes ( int32_t size ) {

	int64_t all = 0;

	for ( int32_t across = size; across > 0; across /= 2 )
		all += static_cast < int64_t > ( across ) * across * 8;

	return all;

}

int32_t graphics::finishes_oldest ( const mesh_drawer& drawer ) {

	uint64_t now = gpu::frame_number ( drawer.on );
	int32_t oldest = -1;

	for ( int32_t i = 0; i < drawer.looks.count ( ); i++ ) {

		const material_slot& one = drawer.looks [ i ];

		if ( one.finished && one.finish.used < now && ( oldest < 0 || one.finish.used < drawer.looks [ oldest ].finish.used ) )
			oldest = i;

	}

	return oldest;

}

bool graphics::finishes_make_room ( mesh_drawer& drawer, int64_t bytes ) {

	while ( drawer.finishing.bytes + bytes > drawer.finishing.budget ) {

		int32_t oldest = finishes_oldest ( drawer );

		if ( oldest < 0 )
			return false;

		materials_remove ( drawer, oldest );

	}

	return true;

}

void graphics::finishes_gather ( mesh_drawer& drawer, const material_slot& one ) {

	const models::material& paint = one.finish.paint;

	meshes_picture_file ( drawer, stock::name ( paint.pictures [ 0 ] ), true, paint.packing );
	meshes_picture_file ( drawer, stock::name ( paint.pictures [ 2 ] ), false, paint.packing );
	meshes_picture_file ( drawer, stock::name ( paint.pictures [ MATERIAL_COVER ] ), false, paint.packing );
	meshes_picture_file ( drawer, stock::name ( paint.pictures [ MATERIAL_WORN ] ), false, paint.packing );

	for ( const models::finishing_sticker& sticker : one.finish.asked.stickers )
		meshes_picture_file ( drawer, sticker.picture, true, paint.packing );

}

void graphics::finishes_values ( const material_slot& from, bool worn, finish_values& out ) {

	const models::finishing& asked = from.finish.asked;
	const models::material& paint = from.finish.paint;
	stock::random_state random = stock::random_seeded ( static_cast < uint32_t > ( asked.seed ) );
	float size = 1.0f + paint.vary_size * stock::random_between ( random, -1.0f, 1.0f );
	float turn = paint.vary_turn * stock::random_between ( random, -1.0f, 1.0f );
	float slide [ 2 ] = { };
	float across [ 2 ] = { stock::cos ( stock::radians ( turn ) ) / size, stock::sin ( stock::radians ( turn ) ) / size };
	float down [ 2 ] = { -across [ 1 ], across [ 0 ] };

	for ( float& one : slide )
		one = paint.vary_place * stock::random_unit ( random );

	gpu::format_srgb_light ( from.look.color, out.base_color );
	gpu::format_srgb_light ( paint.color, out.paint_color );
	out.base [ 0 ] = from.look.metal;
	out.base [ 1 ] = from.look.rough;
	out.base [ 2 ] = asked.sticker_rough;
	out.paint_color [ 3 ] = asked.paint.empty ( ) ? 0.0f : out.paint_color [ 3 ];
	out.paint [ 0 ] = paint.metal;
	out.paint [ 1 ] = paint.rough;
	out.paint [ 2 ] = stock::max ( paint.worn_edge, FINISHES_EDGE_LEAST );
	out.paint [ 3 ] = asked.wear;

	for ( int32_t i = 0; i < 2; i++ ) {

		out.across [ i ] = across [ i ] * paint.tiling [ 0 ];
		out.down [ i ] = down [ i ] * paint.tiling [ 1 ];
		out.worn [ i ] = static_cast < float > ( stock::random_below ( random, FINISHES_SPECKS_APART ) );

	}

	out.across [ 2 ] = ( 0.5f - ( across [ 0 ] + across [ 1 ] ) * 0.5f ) * paint.tiling [ 0 ] + paint.offset [ 0 ] + slide [ 0 ];
	out.down [ 2 ] = ( 0.5f - ( down [ 0 ] + down [ 1 ] ) * 0.5f ) * paint.tiling [ 1 ] + paint.offset [ 1 ] + slide [ 1 ];
	out.worn [ 2 ] = worn ? 1.0f : 0.0f;

	for ( int32_t s = 0; s < FINISHING_STICKERS; s++ ) {

		const models::finishing_sticker& one = asked.stickers [ s ];
		float angle = stock::radians ( one.place [ 3 ] );
		float wide = stock::max ( one.place [ 2 ], 1.0f / FINISHING_STEPS );

		out.places [ s ] [ 0 ] = one.place [ 0 ];
		out.places [ s ] [ 1 ] = one.place [ 1 ];
		out.places [ s ] [ 2 ] = stock::cos ( angle ) / wide;
		out.places [ s ] [ 3 ] = stock::sin ( angle ) / wide;
		out.scrapes [ s ] = one.scrape;

	}

}

bool graphics::finishes_bake ( mesh_drawer& drawer, gpu::commands list ) {

	uint64_t now = gpu::frame_number ( drawer.on );

	for ( int32_t done = 0; done < FINISHES_FRAME_MOST; done++ ) {

		int32_t next = -1;

		for ( int32_t i = 0; next < 0 && i < drawer.looks.count ( ); i++ )
			next = drawer.looks [ i ].finish.wanted && drawer.looks [ i ].finish.used == now ? i : -1;

		if ( next < 0 )
			return true;

		stock::name path = drawer.looks [ next ].path;
		int32_t size = FINISHING_DETAIL_LEAST;

		while ( size * 2 <= drawer.looks [ next ].finish.asked.detail )
			size *= 2;

		while ( size >= FINISHING_DETAIL_LEAST && !finishes_make_room ( drawer, finishes_bytes ( size ) ) )
			size /= 2;

		if ( size < FINISHING_DETAIL_LEAST )
			return true;

		material_slot& one = drawer.looks [ materials_slot ( drawer, path ) ];

		one.finish.wanted = false;

		if ( !finishes_make ( drawer, one, size ) || !finishes_paint ( drawer, list, one, size ) )
			return false;

	}

	return true;

}

bool graphics::finishes_make ( mesh_drawer& drawer, material_slot& one, int32_t size ) {

	gpu::texture_desc desc;

	desc.width = size;
	desc.height = size;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;

	while ( size >> desc.mips > 0 )
		desc.mips++;

	desc.pixels = gpu::format::RGBA8_SRGB;
	desc.name = "finish color";
	one.finish.color = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.name = "finish surface";
	one.finish.surface = gpu::texture_make ( drawer.on, desc );
	one.finish.bytes = finishes_bytes ( size );
	drawer.finishing.bytes += one.finish.bytes;

	return one.finish.color.value && one.finish.surface.value;

}

bool graphics::finishes_pass ( mesh_drawer& drawer, gpu::commands list, const finish_look& into, int32_t mip, int32_t size, gpu::pipeline by, gpu::bind_set from ) {

	const gpu::texture targets [ 2 ] = { into.color, into.surface };
	int32_t across = gpu::texture_mip_size ( size, mip );
	gpu::view views [ 2 ];
	gpu::pass_desc pass;

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::view_desc level;

		level.of = targets [ i ];
		level.first_mip = mip;
		level.mips = 1;
		views [ i ] = gpu::view_make ( drawer.on, level );
		pass.colors [ i ].target = views [ i ];
		pass.colors [ i ].load = gpu::load_choice::DISCARD;

	}

	pass.color_count = 2;
	pass.width = across;
	pass.height = across;
	pass.name = "finish";

	bool fine = gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( across ), static_cast < float > ( across ) );
		gpu::scissor_set ( list, 0, 0, across, across );
		fine = gpu::pipeline_set ( list, by ) && gpu::bind_set_use ( list, 2, from ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	for ( gpu::view one : views )
		gpu::view_destroy ( drawer.on, one );

	return fine;

}

gpu::bind_set graphics::finishes_set ( mesh_drawer& drawer, const gpu::view* pictures, const gpu::upload_slice& values ) {

	finish_drawer& by = drawer.finishing;
	gpu::bind_item items [ FINISHES_PICTURES + 3 ];

	for ( int32_t p = 0; p < FINISHES_PICTURES; p++ ) {

		items [ p ].slot = by.pictures [ p ];
		items [ p ].picture = pictures [ p ];

	}

	items [ FINISHES_PICTURES ].slot = by.repeat;
	items [ FINISHES_PICTURES ].filter = drawer.picture_filter;
	items [ FINISHES_PICTURES + 1 ].slot = by.clamp;
	items [ FINISHES_PICTURES + 1 ].filter = drawer.picture_clamp;
	items [ FINISHES_PICTURES + 2 ].slot = by.values;
	items [ FINISHES_PICTURES + 2 ].data = values.from;
	items [ FINISHES_PICTURES + 2 ].offset = values.offset;
	items [ FINISHES_PICTURES + 2 ].size = FINISHES_VALUE_BYTES;

	return gpu::bind_set_make ( drawer.on, by.layouts [ 2 ], items, FINISHES_PICTURES + 3 );

}

bool graphics::finishes_paint ( mesh_drawer& drawer, gpu::commands list, material_slot& one, int32_t size ) {

	tools::mark_scope marked ( "finish", tools::mark_group::PASS );
	const models::finishing& asked = one.finish.asked;
	const stock::text* paints = one.finish.paint.pictures;
	gpu::texture pictures [ FINISHES_PICTURES ] = {
		meshes_picture_found ( drawer, one.pictures [ 0 ], true ), meshes_picture_found ( drawer, one.pictures [ 2 ], false ),
		meshes_picture_found ( drawer, stock::name ( paints [ 0 ] ), true ), meshes_picture_found ( drawer, stock::name ( paints [ 2 ] ), false ),
		meshes_picture_found ( drawer, stock::name ( paints [ MATERIAL_COVER ] ), false ), meshes_picture_found ( drawer, stock::name ( paints [ MATERIAL_WORN ] ), false )
	};
	gpu::view views [ FINISHES_PICTURES ];
	finish_values values;
	gpu::upload_slice sent = gpu::upload ( drawer.on, FINISHES_VALUE_BYTES, FINISHES_VALUE_ALIGNMENT );

	if ( !sent.write )
		return false;

	finishes_values ( one, pictures [ 5 ].value != 0, values );

	for ( int32_t s = 0; s < FINISHING_STICKERS; s++ ) {

		pictures [ 6 + s ] = meshes_picture_found ( drawer, asked.stickers [ s ].picture, true );
		values.stuck [ s ] = pictures [ 6 + s ].value ? 1.0f : 0.0f;

	}

	stock::bytes_copy ( sent.write, &values, FINISHES_VALUE_BYTES );

	for ( int32_t p = 0; p < FINISHES_PICTURES; p++ )
		views [ p ] = gpu::texture_view ( drawer.on, pictures [ p ].value ? pictures [ p ] : drawer.white );

	gpu::bind_set from = finishes_set ( drawer, views, sent );
	bool fine = from.value && finishes_pass ( drawer, list, one.finish, 0, size, drawer.finishing.pipeline, from );

	gpu::bind_set_destroy ( drawer.on, from );

	for ( int32_t mip = 1; fine && size >> mip > 0; mip++ )
		fine = finishes_shrink ( drawer, list, one.finish, mip, size, sent );

	for ( float& part : one.look.color )
		part = 1.0f;

	one.look.metal = 1.0f;
	one.look.rough = 1.0f;
	one.sent = false;
	drawer.finishing.baked++;

	return fine;

}

bool graphics::finishes_shrink ( mesh_drawer& drawer, gpu::commands list, const finish_look& of, int32_t mip, int32_t size, const gpu::upload_slice& values ) {

	gpu::view views [ FINISHES_PICTURES ];
	gpu::view_desc above;

	for ( gpu::view& one : views )
		one = gpu::texture_view ( drawer.on, drawer.white );

	above.first_mip = mip - 1;
	above.mips = 1;
	above.of = of.color;
	views [ 0 ] = gpu::view_make ( drawer.on, above );
	above.of = of.surface;
	views [ 1 ] = gpu::view_make ( drawer.on, above );

	gpu::bind_set from = finishes_set ( drawer, views, values );
	bool fine = from.value && finishes_pass ( drawer, list, of, mip, size, drawer.finishing.shrink, from );

	gpu::bind_set_destroy ( drawer.on, from );
	gpu::view_destroy ( drawer.on, views [ 0 ] );
	gpu::view_destroy ( drawer.on, views [ 1 ] );

	return fine;

}