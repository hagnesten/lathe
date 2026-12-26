#include "graphics/coats/coats.h"
#include "graphics/materials/materials.h"
#include "graphics/pictures/pictures.h"
#include "graphics/shaders/shaders.h"
#include "graphics/wind/wind.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "image/resize/resize.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::coats_source =
	"[draw] uniform mesh_coat {\n"
	"\tfloat4x4 view;\n"
	"\tfloat4 cut;\n"
	"\tfloat4 place;\n"
	"\tfloat4 own;\n"
	"\tfloat4 rest;\n"
	"}\n"
	"\n"
	"[material] texture2d mesh_picture;\n"
	"[material] sampler mesh_page_filter;\n"
	"[material] sampler mesh_picture_filter;\n"
	"\n"
	"struct coat_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"float3 coat_light ( float3 shown ) {\n"
	"\tfloat3 c = max ( shown, float3 ( 0.0 ) );\n"
	"\tfloat3 high = pow ( ( c + float3 ( 0.055 ) ) / 1.055, float3 ( 2.4 ) );\n"
	"\treturn lerp ( high, c / 12.92, step ( c, float3 ( 0.04045 ) ) );\n"
	"}\n"
	"\n"
	"float3 coat_shown ( float3 light ) {\n"
	"\tfloat3 c = clamp ( light, float3 ( 0.0 ), float3 ( 1.0 ) );\n"
	"\tfloat3 high = pow ( c, float3 ( 1.0 / 2.4 ) ) * 1.055 - float3 ( 0.055 );\n"
	"\treturn lerp ( high, c * 12.92, step ( c, float3 ( 0.0031308 ) ) );\n"
	"}\n"
	"\n"
	"float4 surface_picture ( float2 uv ) {\n"
	"\tfloat4 seen = sample ( mesh_picture, mesh_page_filter, uv );\n"
	"\treturn float4 ( coat_light ( seen.rgb ), seen.a );\n"
	"}\n"
	"\n"
	"float2 coat_wide ( float2 uv ) {\n"
	"\tfloat2 wide = float2 ( length ( float2 ( ddx ( uv.x ), ddy ( uv.x ) ) ), length ( float2 ( ddx ( uv.y ), ddy ( uv.y ) ) ) );\n"
	"\treturn max ( wide, float2 ( 0.000001 ) );\n"
	"}\n"
	"\n"
	"float2 coat_shape ( float2 uv ) {\n"
	"\tfloat2 left = max ( float2 ( 1.0 ) - coat_wide ( uv ) * ( 2.0 / abs ( mesh_coat.rest.w ) ), float2 ( 0.000001 ) );\n"
	"\treturn ( uv - float2 ( 0.5 ) ) / left + float2 ( 0.5 );\n"
	"}\n"
	"\n"
	"float coat_edge ( float2 uv ) {\n"
	"\tfloat2 wide = coat_wide ( uv );\n"
	"\tfloat2 off = uv - float2 ( 0.5 );\n"
	"\tif ( mesh_coat.rest.z < 1.5 ) {\n"
	"\t\tfloat2 past = ( abs ( off ) - float2 ( 0.5 ) ) / wide;\n"
	"\t\treturn saturate ( 0.5 - length ( max ( past, float2 ( 0.0 ) ) ) - min ( max ( past.x, past.y ), 0.0 ) );\n"
	"\t}\n"
	"\tfloat far = max ( length ( off ), 0.000001 );\n"
	"\tfloat slope = length ( off * wide ) / far;\n"
	"\treturn saturate ( ( 0.5 - far ) / max ( slope, 0.000001 ) + 0.5 );\n"
	"}\n"
	"\n"
	"pixel float4 coat_pixel ( coat_to_pixel from ) {\n"
	"\tbool plain = mesh_coat.rest.z > 0.5;\n"
	"\tbool edged = plain && mesh_coat.rest.z < 2.5;\n"
	"\tfloat2 uv = edged ? coat_shape ( from.uv ) : from.uv;\n"
	"\tsurface_place at;\n"
	"\tsurface made;\n"
	"\tat.world = float3 ( mesh_coat.place.z + from.position.x * mesh_coat.place.x, mesh_coat.place.w - from.position.y * mesh_coat.place.y, mesh_coat.rest.y );\n"
	"\tat.normal = float3 ( 0.0, 0.0, 1.0 );\n"
	"\tat.toward_eye = float3 ( 0.0, 0.0, 1.0 );\n"
	"\tat.uv = plain ? uv * mesh_material.tiling.xy + mesh_material.tiling.zw : uv;\n"
	"\tat.time = mesh_coat.rest.x;\n"
	"\tat.own = mesh_coat.own;\n"
	"\tat.below = 0.0;\n"
	"\tfloat4 worn = float4 ( coat_light ( from.tint.rgb ), from.tint.a ) * mesh_material.color;\n"
	"\tmade.color = worn * surface_picture ( at.uv );\n"
	"\tmade.bump = float3 ( 0.0, 0.0, 1.0 );\n"
	"\tmade.metal = mesh_material.surface.x;\n"
	"\tmade.rough = mesh_material.surface.y;\n"
	"\tmade.glow = mesh_material.glow.rgb;\n"
	"\tmade.shade = 1.0;\n"
	"\tmade.coat = mesh_material.coat.x;\n"
	"\tmade.coat_rough = mesh_material.coat.y;\n"
	"\tmade.stretch = mesh_material.coat.z;\n"
	"\tmade.stretch_turn = mesh_material.coat.w;\n"
	"\tmade.cloth = mesh_material.cloth.rgb;\n"
	"\tmade.cloth_rough = mesh_material.cloth.w;\n"
	"\tmade.through = mesh_material.through.rgb;\n"
	"\tmade.soft = mesh_material.soft.rgb;\n"
	"\tmade.soft_depth = mesh_material.soft.w;\n"
	"\tmade.glass = mesh_material.glass.x;\n"
	"\tmade.bend = mesh_material.glass.y;\n"
	"\tmade.thick = mesh_material.glass.z;\n"
	"\tmade.hair = mesh_material.strand.x;\n"
	"\tmade.hair_lift = mesh_material.strand.y;\n"
	"\tmade.strand = float3 ( 0.0 );\n"
	"\tmade = paint ( made, at );\n"
	"\tfloat share = saturate ( made.color.a );\n"
	"\tif ( mesh_material.surface.w > 0.0 )\n"
	"\t\tshare = share < mesh_material.surface.w ? 0.0 : worn.a;\n"
	"\tif ( edged )\n"
	"\t\tshare = share * coat_edge ( uv );\n"
	"\tshare = share * stencil_share ( from.position.xy, mesh_coat.cut );\n"
	"\tfloat3 shown = coat_shown ( made.color.rgb + made.glow );\n"
	"\treturn mesh_coat.rest.w < 0.0 ? float4 ( shown * share, 0.0 ) : float4 ( shown, share );\n"
	"}\n";

bool graphics::coats_begin ( coat_shelf& shelf, gpu::device on ) {

	shelf = coat_shelf ( );
	shelf.on = on;

	gpu::sampler* made [ 5 ] = { &shelf.crisp, &shelf.smooth, &shelf.repeat, &shelf.clamp, &shelf.crisp_repeat };

	for ( int32_t i = 0; i < 5; i++ ) {

		gpu::sampler_desc desc;

		desc.larger = i == 0 || i == 4 ? gpu::filter::NEAREST : gpu::filter::LINEAR;
		desc.smaller = desc.larger;
		desc.between_mips = desc.larger;
		desc.u = i == 2 || i == 4 ? gpu::address::REPEAT : gpu::address::CLAMP;
		desc.v = desc.u;
		desc.name = "coats";
		*made [ i ] = gpu::sampler_make ( on, desc );

		if ( !made [ i ]->value )
			shelf.problem = stock::text ( "the samplers of 2D materials could not be made" );

	}

	return shelf.problem.empty ( );

}

void graphics::coats_end ( coat_shelf& shelf ) {

	const gpu::sampler made [ 5 ] = { shelf.crisp, shelf.smooth, shelf.repeat, shelf.clamp, shelf.crisp_repeat };

	for ( coat_look& one : shelf.looks ) {

		coats_unset ( shelf, one );
		gpu::buffer_destroy ( shelf.on, one.values );
		gpu::buffer_destroy ( shelf.on, one.own_values );

	}

	for ( coat_code& one : shelf.codes )
		coats_code_drop ( shelf, one );

	for ( const coat_picture& one : shelf.pictures )
		gpu::texture_destroy ( shelf.on, one.texture );

	for ( gpu::sampler one : made )
		gpu::sampler_destroy ( shelf.on, one );

	shelf = coat_shelf ( );

}

bool graphics::coats_compile ( const stock::text& root, const stock::text& code, bool cut, paint_program& out ) {

	stock::writer source;
	shade::request asked;

	out = paint_program ( );
	out.root = root;
	out.asked.code = code;
	source.add ( "import \"" PAINTS_SURFACE "\";\n" );

	if ( code.empty ( ) )
		source.add ( paints_plain_source );
	else
		source.add ( "import \"" ).add ( code ).add ( "\";\n" );

	source.add ( cut ? STENCIL_CUT : STENCIL_PLAIN ).add ( coats_source );
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = "coat_pixel";
	asked.reader = paints_read;
	asked.reader_context = &out;

	if ( shade::compile ( asked, out.made ) ) {

		if ( cut || !paints_learn ( out ) )
			return cut;

		for ( const paint_picture& one : out.pictures )
			if ( one.row_bytes > 0 )
				out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( one.name ).add ( " cannot be bound: a 2D material reads pictures, not buffers" ).take ( );

		return out.problem.empty ( );

	}

	const shade::error& first = out.made.errors [ 0 ];

	if ( !out.woven_problem.empty ( ) )
		out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( out.woven_problem ).take ( );
	else if ( first.file == asked.file )
		out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( first.message ).take ( );
	else
		out.problem = stock::writer ( ).add ( first.file ).add ( ", line " ).number ( first.line ).add ( ": " ).add ( first.message ).take ( );

	return false;

}

void graphics::coats_code_fill ( coat_shelf& shelf, coat_code& made ) {

	paint_program plain;
	paint_program cut;
	stock::text code = made.program.asked.code;

	made.problem = stock::text ( );

	if ( !coats_compile ( shelf.root, code, false, plain ) || !coats_compile ( shelf.root, code, true, cut ) ) {

		made.problem = plain.problem.empty ( ) ? cut.problem : plain.problem;
		made.program.files = stock::move ( plain.files );
		shelf.problem = made.problem;

		return;

	}

	const shade::reflection* first [ 1 ] = { &plain.made.reflect };
	const shade::reflection* second [ 1 ] = { &cut.made.reflect };
	gpu::bind_layout layouts [ 2 ] [ 4 ];
	coat_code fresh;
	bool laid = shaders_layouts ( shelf.on, first, 1, layouts [ 0 ] ) && shaders_layouts ( shelf.on, second, 1, layouts [ 1 ] );

	fresh.pixel = shaders_make ( shelf.on, plain.made );
	fresh.cut_pixel = shaders_make ( shelf.on, cut.made );
	fresh.layout = layouts [ 0 ] [ 2 ];
	fresh.cut_layout = layouts [ 1 ] [ 1 ];
	fresh.cut_binding = shaders_binding ( cut.made.reflect, "stencil_picture" );

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i != 2 )
			gpu::bind_layout_destroy ( shelf.on, layouts [ 0 ] [ i ] );

		if ( i != 1 )
			gpu::bind_layout_destroy ( shelf.on, layouts [ 1 ] [ i ] );

	}

	if ( !laid || !fresh.pixel.value || !fresh.cut_pixel.value ) {

		coats_code_drop ( shelf, fresh );
		made.problem = stock::writer ( ).add ( code ).add ( " could not be made on this graphics card" ).take ( );
		shelf.problem = made.problem;

		return;

	}

	coats_code_drop ( shelf, made );
	fresh.program = stock::move ( plain );
	made = stock::move ( fresh );

}

void graphics::coats_code_drop ( coat_shelf& shelf, coat_code& from ) {

	for ( const coat_pipeline& one : from.pipelines )
		gpu::pipeline_destroy ( shelf.on, one.made );

	for ( const stencil_set& one : from.stencils )
		gpu::bind_set_destroy ( shelf.on, one.set );

	from.pipelines.clear ( );
	from.stencils.clear ( );
	gpu::shader_destroy ( shelf.on, from.pixel );
	gpu::shader_destroy ( shelf.on, from.cut_pixel );
	gpu::bind_layout_destroy ( shelf.on, from.layout );
	gpu::bind_layout_destroy ( shelf.on, from.cut_layout );

}

int32_t graphics::coats_code ( coat_shelf& shelf, const stock::text& code ) {

	for ( int32_t i = 0; i < shelf.codes.count ( ); i++ )
		if ( shelf.codes [ i ].program.asked.code == code )
			return i;

	coat_code made;

	made.program.asked.code = code;
	coats_code_fill ( shelf, made );
	shelf.codes.push ( stock::move ( made ) );

	return shelf.codes.count ( ) - 1;

}

int32_t graphics::coats_picture ( coat_shelf& shelf, const stock::text& path, bool shown ) {

	for ( int32_t i = 0; i < shelf.pictures.count ( ); i++ )
		if ( shelf.pictures [ i ].path == path && shelf.pictures [ i ].shown == shown )
			return i;

	coat_picture made;

	made.path = path;
	made.shown = shown;
	coats_picture_fill ( shelf, made );
	shelf.pictures.push ( stock::move ( made ) );

	return shelf.pictures.count ( ) - 1;

}

void graphics::coats_picture_fill ( coat_shelf& shelf, coat_picture& made ) {

	stock::list < uint8_t > pixels;
	stock::list < image::picture > levels;
	image::picture whole;
	gpu::texture_desc desc;
	int32_t width = 1;
	int32_t height = 1;

	made.levels.clear ( );
	made.file = made.path.empty ( ) ? stock::text ( ) : stock::path_normalize ( stock::path_is_absolute ( made.path ) || shelf.root.empty ( ) ? made.path : stock::path_join ( shelf.root, made.path ) );

	bool read = !made.path.empty ( ) && pictures_load ( made.file, COATS_PICTURE_SIDE, width, height, pixels, &shelf.problem ) && whole.create ( width, height, image::layout::RGBA8 ) && whole.bytes ( ) == pixels.count ( );

	if ( read )
		stock::bytes_copy ( whole.pixels, pixels.data ( ), pixels.count ( ) );

	if ( read && image::mip_chain ( whole, image::filter::BOX, levels ) ) {

		for ( const image::picture& one : levels ) {

			made.levels.push ( stock::list < uint8_t > ( ) );
			made.levels.back ( ).add ( one.pixels, static_cast < int32_t > ( one.bytes ( ) ) );

		}

	} else {

		const uint8_t white [ 4 ] = { 255, 255, 255, 255 };

		width = 1;
		height = 1;
		made.levels.push ( stock::list < uint8_t > ( ) );
		made.levels.back ( ).add ( white, 4 );

	}

	made.width = width;
	made.height = height;
	desc.pixels = made.shown ? gpu::format::RGBA8_SRGB : gpu::format::RGBA8_UNORM;
	desc.width = width;
	desc.height = height;
	desc.mips = made.levels.count ( );
	desc.name = "coat picture";
	made.texture = gpu::texture_make ( shelf.on, desc );
	made.waiting = made.texture.value != 0;

}

int32_t graphics::coats_find ( coat_shelf& shelf, const char* path ) {

	for ( int32_t i = 0; i < shelf.looks.count ( ); i++ )
		if ( shelf.looks [ i ].path == path )
			return i;

	coat_look made;

	made.path = stock::text ( path );
	coats_fill ( shelf, made );
	shelf.looks.push ( stock::move ( made ) );

	return shelf.looks.count ( ) - 1;

}

void graphics::coats_fill ( coat_shelf& shelf, coat_look& made ) {

	made.files.clear ( );
	made.look = models::material ( );
	made.failed = !models::material_load ( shelf.root, made.path, made.look, made.files, made.problem );

	if ( made.failed )
		shelf.problem = made.problem;
	else
		coats_wear ( shelf, made );

}

void graphics::coats_wear ( coat_shelf& shelf, coat_look& made ) {

	coats_unset ( shelf, made );
	made.sent = false;
	made.linked = models::material_linked ( made.look );
	made.code = coats_code ( shelf, made.look.code );
	made.pictures.clear ( );

	for ( const paint_picture& one : shelf.codes [ made.code ].program.pictures )
		made.pictures.push ( coats_picture ( shelf, paints_picture ( made.look, one ), one.shown ) );

	gpu::buffer_destroy ( shelf.on, made.own_values );
	made.own_values = gpu::buffer ( );

}

void graphics::coats_unset ( coat_shelf& shelf, coat_look& from ) {

	for ( const coat_set& one : from.sets )
		gpu::bind_set_destroy ( shelf.on, one.set );

	from.sets.clear ( );

}

void graphics::coats_forget ( coat_shelf& shelf, gpu::texture picture ) {

	for ( coat_look& look : shelf.looks ) {

		for ( int32_t i = look.sets.count ( ) - 1; i >= 0; i-- ) {

			if ( look.sets [ i ].page.value != picture.value )
				continue;

			gpu::bind_set_destroy ( shelf.on, look.sets [ i ].set );
			look.sets.remove ( i );

		}

	}

	for ( coat_code& code : shelf.codes ) {

		for ( int32_t i = code.stencils.count ( ) - 1; i >= 0; i-- ) {

			if ( code.stencils [ i ].picture.value != picture.value )
				continue;

			gpu::bind_set_destroy ( shelf.on, code.stencils [ i ].set );
			code.stencils.remove ( i );

		}

	}

}

bool graphics::coats_show ( coat_shelf& shelf, const char* path, const models::material& look ) {

	for ( coat_look& one : shelf.looks ) {

		if ( !( one.path == path ) || one.failed )
			continue;

		if ( models::material_text ( one.look ) == models::material_text ( look ) )
			return false;

		one.look = look;
		coats_wear ( shelf, one );

		return true;

	}

	return false;

}

int32_t graphics::coats_reload ( coat_shelf& shelf, const stock::text& path ) {

	int32_t done = 0;

	for ( coat_code& one : shelf.codes ) {

		if ( one.program.files.find ( path ) < 0 )
			continue;

		coats_code_fill ( shelf, one );
		done++;

	}

	for ( coat_picture& one : shelf.pictures ) {

		if ( !( one.file == path ) )
			continue;

		gpu::texture_destroy ( shelf.on, one.texture );
		coats_picture_fill ( shelf, one );
		done++;

	}

	for ( coat_look& one : shelf.looks ) {

		if ( one.files.find ( path ) >= 0 ) {

			coats_fill ( shelf, one );
			done++;

		} else if ( done > 0 && !one.failed ) {

			coats_wear ( shelf, one );

		}

	}

	return done;

}

int32_t graphics::coats_use ( coat_shelf& shelf, const coat_wish& wish, const float* transform ) {

	if ( !wish.path || !wish.path [ 0 ] || !( wish.scale > 0.0f ) || !( transform [ 0 ] > 0.0f ) )
		return COATS_NONE;

	coat_use made;

	made.look = coats_find ( shelf, wish.path );

	const coat_look& look = shelf.looks [ made.look ];

	if ( look.failed || !shelf.codes [ look.code ].pixel.value )
		return COATS_NONE;

	float unit = 1.0f / ( wish.scale * transform [ 0 ] );

	made.place [ 0 ] = unit;
	made.place [ 1 ] = unit;
	made.place [ 2 ] = wish.across [ 0 ] - transform [ 4 ] * unit;
	made.place [ 3 ] = wish.across [ 1 ] + transform [ 5 ] * unit;
	made.form = look.look.flat_picture == models::material_flat::MATERIAL && !look.look.pictures [ 0 ].empty ( ) ? coat_form::WHOLE : coat_form::PICTURE;
	made.time = wish.time;
	made.depth = wish.depth;
	stock::bytes_copy ( made.own, wish.own, sizeof ( made.own ) );

	if ( wish.shared ) {

		shelf.shared.clear ( );
		shelf.shared.add ( wish.shared, wish.shared_count );

	}

	shelf.uses.push ( made );

	return shelf.uses.count ( ) - 1;

}

bool graphics::coats_send ( coat_shelf& shelf, gpu::commands list, const void* from, int32_t size, gpu::buffer& into ) {

	if ( !into.value ) {

		gpu::buffer_desc desc;

		desc.size = size;
		desc.uses = GPU_BUFFER_UNIFORM | GPU_BUFFER_COPY_TARGET;
		desc.name = "coat values";
		into = gpu::buffer_make ( shelf.on, desc );

	}

	return into.value && gpu::upload_to_buffer ( list, into, 0, from, size );

}

bool graphics::coats_upload ( coat_shelf& shelf, gpu::commands list ) {

	bool fine = true;
	uint64_t key = stock::hash_bytes ( shelf.shared.data ( ), static_cast < int64_t > ( shelf.shared.count ( ) ) * static_cast < int64_t > ( sizeof ( models::material_shared ) ) );

	for ( coat_picture& one : shelf.pictures ) {

		for ( int32_t i = 0; one.waiting && i < one.levels.count ( ); i++ ) {

			gpu::upload_slice room = gpu::upload ( shelf.on, one.levels [ i ].count ( ) );
			gpu::texture_copy region;

			if ( !room.write )
				return false;

			stock::bytes_copy ( room.write, one.levels [ i ].data ( ), one.levels [ i ].count ( ) );
			region.buffer_offset = room.offset;
			region.mip = i;
			region.width = stock::max ( one.width >> i, 1 );
			region.height = stock::max ( one.height >> i, 1 );
			region.row_pixels = region.width;
			region.rows = region.height;
			fine = gpu::copy_to_texture ( list, room.from, one.texture, region ) && fine;

		}

		one.waiting = false;
		one.levels.clear ( );

	}

	for ( coat_look& one : shelf.looks ) {

		if ( one.failed || ( one.sent && ( !one.linked || one.shared_key == key ) ) )
			continue;

		models::material look = one.look;
		material_buffer values;
		const paint_program& program = shelf.codes [ one.code ].program;

		models::material_share ( look, shelf.shared.data ( ), shelf.shared.count ( ) );
		materials_values ( look, values.look );
		one.shared_key = key;
		one.sent = coats_send ( shelf, list, &values, MATERIALS_BUFFER_BYTES, one.values );

		if ( program.value_bytes > 0 ) {

			paints_values ( program, look, shelf.bytes );
			one.sent = coats_send ( shelf, list, shelf.bytes.data ( ), shelf.bytes.count ( ), one.own_values ) && one.sent;

		}

		fine = fine && one.sent;

	}

	return fine;

}

gpu::pipeline graphics::coats_pipeline ( coat_shelf& shelf, coat_code& from, const gpu::pipeline_desc& plain, bool cut, bool adding ) {

	for ( const coat_pipeline& one : from.pipelines )
		if ( one.vertex == plain.vertex.value && one.cut == cut && one.adding == adding )
			return one.made;

	gpu::pipeline_desc desc = plain;
	coat_pipeline made;

	desc.pixel = cut ? from.cut_pixel : from.pixel;
	desc.layouts [ 2 ] = from.layout;
	desc.draw_data_size = COATS_DRAW_DATA;
	desc.name = "coats";

	if ( cut )
		desc.layouts [ 1 ] = from.cut_layout;

	if ( adding )
		desc.blends [ 0 ] = gpu::blend_add ( );

	made.vertex = plain.vertex.value;
	made.cut = cut;
	made.adding = adding;
	made.made = gpu::pipeline_make ( shelf.on, desc );
	from.pipelines.push ( made );

	return made.made;

}

gpu::bind_set graphics::coats_set ( coat_shelf& shelf, coat_look& look, gpu::texture page, gpu::sampler filter ) {

	for ( const coat_set& one : look.sets )
		if ( one.page.value == page.value && one.filter.value == filter.value )
			return one.set;

	const coat_code& code = shelf.codes [ look.code ];
	const shade::reflection& seen = code.program.made.reflect;
	gpu::bind_item items [ PAINTS_PICTURES_MOST + 5 ];
	coat_set made;
	int32_t count = 0;
	int32_t slot = shaders_binding ( seen, "mesh_picture" );

	if ( slot >= 0 ) {

		items [ count ].slot = slot;
		items [ count++ ].picture = gpu::texture_view ( shelf.on, page );

	}

	slot = shaders_binding ( seen, "mesh_page_filter" );

	if ( slot >= 0 ) {

		items [ count ].slot = slot;
		items [ count++ ].filter = filter;

	}

	slot = shaders_binding ( seen, "mesh_picture_filter" );

	if ( slot >= 0 ) {

		items [ count ].slot = slot;
		items [ count++ ].filter = look.look.edges == models::material_edges::CLAMP ? shelf.clamp : shelf.repeat;

	}

	items [ count ].slot = shaders_binding ( seen, "mesh_material" );
	items [ count ].data = look.values;
	items [ count++ ].size = MATERIALS_BUFFER_BYTES;

	if ( code.program.value_bytes > 0 ) {

		items [ count ].slot = code.program.value_binding;
		items [ count ].data = look.own_values;
		items [ count++ ].size = code.program.value_bytes;

	}

	for ( int32_t i = 0; i < look.pictures.count ( ); i++ ) {

		items [ count ].slot = code.program.pictures [ i ].binding;
		items [ count++ ].picture = gpu::texture_view ( shelf.on, shelf.pictures [ look.pictures [ i ] ].texture );

	}

	made.page = page;
	made.filter = filter;
	made.set = gpu::bind_set_make ( shelf.on, code.layout, items, count );

	if ( made.set.value )
		look.sets.push ( made );

	return made.set;

}

bool graphics::coats_stencil ( coat_shelf& shelf, coat_code& from, gpu::commands list, gpu::texture picture ) {

	for ( const stencil_set& one : from.stencils )
		if ( one.picture.value == picture.value )
			return gpu::bind_set_use ( list, 1, one.set );

	gpu::bind_item item;
	stencil_set made;

	item.slot = from.cut_binding;
	item.picture = gpu::texture_view ( shelf.on, picture );
	made.picture = picture;
	made.set = gpu::bind_set_make ( shelf.on, from.cut_layout, &item, 1 );

	if ( !made.set.value )
		return false;

	from.stencils.push ( made );

	return gpu::bind_set_use ( list, 1, made.set );

}

bool graphics::coats_start ( coat_shelf& shelf, gpu::commands list, const gpu::pipeline_desc& plain, const float* camera, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer ) {

	const coat_look& look = shelf.looks [ use.look ];
	coat_code& code = shelf.codes [ look.code ];
	bool adding = look.look.blend == models::material_blend::ADD;
	float step = layer ? layer->step : 1.0f;
	coat_numbers numbers;

	if ( !look.sent || !gpu::pipeline_set ( list, coats_pipeline ( shelf, code, plain, cut != nullptr, adding ) ) || ( cut && !coats_stencil ( shelf, code, list, cut->picture ) ) )
		return false;

	stock::bytes_copy ( numbers.view, camera, 64 );
	stock::bytes_copy ( numbers.place, use.place, 16 );
	stock::bytes_copy ( numbers.own, use.own, 16 );

	if ( cut )
		stock::bytes_copy ( numbers.cut, cut->knobs, 16 );

	if ( layer ) {

		numbers.place [ 2 ] += layer->corner [ 0 ] * use.place [ 0 ];
		numbers.place [ 3 ] -= layer->corner [ 1 ] * use.place [ 1 ];
		numbers.place [ 0 ] *= step;
		numbers.place [ 1 ] *= step;

	}

	numbers.rest [ 0 ] = use.time;
	numbers.rest [ 1 ] = use.depth;
	numbers.rest [ 2 ] = static_cast < float > ( static_cast < int32_t > ( use.form ) );
	numbers.rest [ 3 ] = adding ? -step : step;

	return gpu::draw_data ( list, &numbers, COATS_DRAW_DATA );

}

bool graphics::coats_sprites ( coat_shelf& shelf, sprite_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, bool crisp, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer ) {

	bool fine = coats_start ( shelf, list, drawer.gate.plain, camera, use, cut, layer ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, drawer.offset );

	for ( const sprite_batch& batch : drawer.batches ) {

		int32_t low = stock::max ( batch.first, first );
		int32_t high = stock::min ( batch.first + batch.count, first + count );

		if ( !fine || low >= high )
			continue;

		gpu::bind_set set = coats_set ( shelf, shelf.looks [ use.look ], batch.page, use.form != coat_form::PICTURE ? ( crisp ? shelf.crisp_repeat : shelf.repeat ) : crisp ? shelf.crisp : shelf.smooth );

		fine = set.value && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 4, high - low, 0, low );
		drawer.draws++;

	}

	return fine;

}

bool graphics::coats_fan ( coat_shelf& shelf, fan_drawer& drawer, gpu::commands list, const float* camera, gpu::texture page, int32_t first, int32_t count, bool crisp, const coat_use& use, const stencil_cut* cut, const coarse_layer* layer ) {

	if ( count <= 0 )
		return true;

	coat_use plain = use;

	plain.form = coat_form::PICTURE;

	if ( !coats_start ( shelf, list, drawer.gate.plain, camera, plain, cut, layer ) )
		return false;

	gpu::bind_set set = coats_set ( shelf, shelf.looks [ use.look ], page, crisp ? shelf.crisp : shelf.smooth );

	return set.value && gpu::vertices_set ( list, 0, drawer.memory.buffer, drawer.offset ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, count, 1, first, 0 );

}