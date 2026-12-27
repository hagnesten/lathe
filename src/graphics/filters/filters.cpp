#include "graphics/filters/filters.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "graphics/picturing/picturing.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::filters_shader_head =
	"struct filter_place {\n"
	"\tfloat2 uv;\n"
	"\tfloat2 size;\n"
	"\tfloat time;\n"
	"\tfloat4 own;\n"
	"\tfloat quality;\n"
	"}\n"
	"\n"
	"float3 color_at ( float2 uv ) {\n"
	"\treturn sample_level ( post_source, post_filter, uv, 0.0 ).rgb;\n"
	"}\n"
	"\n"
	"float4 picture_at ( float2 uv ) {\n"
	"\treturn sample_level ( post_dirt, post_filter, uv, 0.0 );\n"
	"}\n"
	"\n"
	"int2 filter_pixel_at ( float2 uv ) {\n"
	"\treturn clamp ( int2 ( uv * post_knobs.d.xy ), int2 ( 0, 0 ), int2 ( post_knobs.d.xy ) - 1 );\n"
	"}\n"
	"\n"
	"float filter_away ( float depth ) {\n"
	"\tfloat4 by = post_knobs.c;\n"
	"\treturn min ( ( by.x * depth + by.y ) / max ( by.z * depth + by.w, 0.000001 ), 1000000.0 );\n"
	"}\n"
	"\n"
	"float distance_at ( float2 uv ) {\n"
	"\treturn filter_away ( load ( post_glow, filter_pixel_at ( uv ), 0 ).r );\n"
	"}\n"
	"\n"
	"uint mark_at ( float2 uv ) {\n"
	"\treturn post_knobs.d.z > 0.5 ? uint ( load ( post_eye, filter_pixel_at ( uv ), 0 ).r + 0.5 ) : 0u;\n"
	"}\n"
	"\n"
	"float mark_distance_at ( float2 uv ) {\n"
	"\treturn post_knobs.d.z > 0.5 ? filter_away ( load ( post_around, filter_pixel_at ( uv ), 0 ).r ) : 1000000.0;\n"
	"}\n"
	"\n";

constinit const char* const graphics::filters_shader_source =
	"pixel float4 filter_pixel ( post_to_pixel from ) {\n"
	"\tfloat4 under = load ( post_source, int2 ( from.position.xy ), 0 );\n"
	"\tfilter_place at;\n"
	"\tat.uv = from.uv;\n"
	"\tat.size = post_knobs.a.xy;\n"
	"\tat.time = post_knobs.a.z;\n"
	"\tat.own = post_knobs.b;\n"
	"\tat.quality = post_knobs.d.w;\n"
	"\treturn float4 ( lerp ( under.rgb, filter ( under.rgb, at ), post_knobs.a.w ), under.a );\n"
	"}";

bool graphics::filters_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	paint_program& into = *static_cast < paint_program* > ( context );

	path = stock::text ( name );

	if ( path == FILTERS_BUILT_IN ) {

		source = stock::writer ( ).add ( post_shader_head ).add ( filters_shader_head ).take ( );

		return true;

	}

	return paints_file_read ( into, path, source ) && ( !models::wires_is ( path ) || paints_weave ( into, models::wire_use::FILTER, source ) );

}

bool graphics::filters_compile ( const stock::text& root, const stock::text& code, paint_program& out ) {

	stock::text source = stock::writer ( ).add ( "import \"" FILTERS_BUILT_IN "\";\nimport \"" ).add ( code ).add ( "\";\n" ).add ( filters_shader_source ).take ( );

	return filters_build ( root, code, "filter_pixel", source, filters_read, "a filter has its four own numbers and one picture", out );

}

bool graphics::filters_build ( const stock::text& root, const stock::text& code, const char* entry, const stock::text& source, bool ( *reader ) ( void*, const char*, const char*, stock::text&, stock::text& ), const char* refused, paint_program& out ) {

	shade::request asked;

	out = paint_program ( );
	out.root = root;
	out.asked.code = code;
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = entry;
	asked.reader = reader;
	asked.reader_context = &out;

	if ( !shade::compile ( asked, out.made ) ) {

		paints_say ( out, code, asked.file );

		return false;

	}

	for ( const shade::resource& one : out.made.reflect.resources )
		if ( !one.name.starts ( "post_" ) )
			out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( one.name ).add ( " cannot be bound: " ).add ( refused ).take ( );

	return out.problem.empty ( );

}

void graphics::filters_fill ( post_drawer& post, filter_slot& into, paint_program& read ) {

	gpu::shader pixel = read.problem.empty ( ) ? shaders_make ( post.on, read.made ) : gpu::shader ( );
	gpu::pipeline over_light = pixel.value ? post_pipeline ( post, pixel, post.light, gpu::blend_desc ( ), "filter into light" ) : gpu::pipeline ( );
	gpu::pipeline over_picture = pixel.value ? post_pipeline ( post, pixel, gpu::format::RGBA8_UNORM, gpu::blend_desc ( ), "filter into the picture" ) : gpu::pipeline ( );

	if ( !over_light.value || !over_picture.value ) {

		if ( read.problem.empty ( ) )
			read.problem = stock::writer ( ).add ( read.asked.code ).add ( ": the graphics card refused it" ).take ( );

		gpu::pipeline_destroy ( post.on, over_light );
		gpu::pipeline_destroy ( post.on, over_picture );
		gpu::shader_destroy ( post.on, pixel );
		into.program.files = read.files;
		into.program.names = read.names;
		into.program.asked.code = read.asked.code;
		into.program.problem = read.problem;

		return;

	}

	gpu::pipeline_destroy ( post.on, into.over_light );
	gpu::pipeline_destroy ( post.on, into.over_picture );
	gpu::shader_destroy ( post.on, into.pixel );
	into.pixel = pixel;
	into.over_light = over_light;
	into.over_picture = over_picture;
	into.deep = false;
	into.marks = false;

	for ( const shade::resource& one : read.made.reflect.resources ) {

		into.deep = into.deep || ( one.used && one.name == "post_glow" );
		into.marks = into.marks || ( one.used && ( one.name == "post_eye" || one.name == "post_around" ) );

	}

	into.program = stock::move ( read );

}

int32_t graphics::filters_find ( const stock::list < filter_slot >& slots, stock::name file ) {

	for ( int32_t i = 0; i < slots.count ( ); i++ )
		if ( slots [ i ].program.asked.code == file.get ( ) )
			return i;

	return -1;

}

int32_t graphics::filters_file ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, stock::name file, filter_compile compile ) {

	int32_t at = filters_find ( slots, file );

	if ( at >= 0 )
		return at;

	paint_program read;

	compile ( meshes.content_root, stock::text ( file.get ( ) ), read );
	slots.push ( filter_slot ( ) );
	filters_fill ( post, slots.back ( ), read );
	notes_say ( meshes.said, slots.back ( ).program.problem );

	return slots.count ( ) - 1;

}

int32_t graphics::filters_reload ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, const stock::text& path, filter_compile compile ) {

	int32_t done = 0;

	for ( filter_slot& one : slots ) {

		if ( one.program.files.find ( path ) < 0 )
			continue;

		paint_program read;

		compile ( meshes.content_root, one.program.asked.code, read );
		filters_fill ( post, one, read );
		notes_say ( meshes.said, one.program.problem );
		done++;

	}

	return done;

}

bool graphics::filters_ready ( mesh_drawer& meshes, post_drawer& post, stock::list < filter_slot >& slots, stock::list < filter_item >& items, bool& marks ) {

	bool deep = false;

	marks = false;

	for ( int32_t i = 0; i < items.count ( ); ) {

		const filter_slot& slot = slots [ filters_file ( meshes, post, slots, items [ i ].file ) ];

		if ( !slot.over_light.value ) {

			items.remove ( i );

			continue;

		}

		deep = deep || slot.deep;
		marks = marks || slot.marks;
		picturing_file ( meshes, items [ i ].picture, false );
		i++;

	}

	return deep;

}

int32_t graphics::filters_count ( const stock::list < filter_item >& items, bool light ) {

	int32_t count = 0;

	for ( const filter_item& one : items )
		count += one.light == light ? 1 : 0;

	return count;

}

void graphics::filters_knobs ( const filter_run& run, float* knobs ) {

	crease_lens lens;

	knobs [ 0 ] = static_cast < float > ( run.width );
	knobs [ 1 ] = static_cast < float > ( run.height );
	knobs [ 2 ] = static_cast < float > ( run.time );
	knobs [ 15 ] = run.quality;

	if ( run.surfaces || run.marks ) {

		creases_lens ( run.view_projection, run.eye, lens );
		knobs [ 12 ] = static_cast < float > ( run.surfaces ? run.surfaces->width : run.marks->width );
		knobs [ 13 ] = static_cast < float > ( run.surfaces ? run.surfaces->height : run.marks->height );
		knobs [ 14 ] = run.marks ? 1.0f : 0.0f;

		for ( int32_t i = 0; i < 4; i++ )
			knobs [ 8 + i ] = lens.deep_by [ i ];

	}

}

bool graphics::filters_draw ( const mesh_drawer& meshes, post_drawer& post, const stock::list < filter_slot >& slots, gpu::commands list, const filter_run& run, bool light, gpu::texture from, gpu::texture last, gpu::texture* kept, gpu::texture& out ) {

	tools::mark_scope marked ( "filters", tools::mark_group::PASS );
	int32_t left = filters_count ( *run.items, light );
	float knobs [ POST_KNOBS ] = { };

	out = from;
	filters_knobs ( run, knobs );

	for ( const filter_item& one : *run.items ) {

		if ( one.light != light )
			continue;

		const filter_slot& slot = slots [ filters_find ( slots, one.file ) ];
		gpu::texture into = --left == 0 && last.value ? last : filters_between ( post.on, run.width, run.height, light, kept [ out.value == kept [ 0 ].value ? 1 : 0 ] );
		const gpu::texture pictures [ POST_PICTURES ] = { out, run.surfaces ? run.surfaces->deep : gpu::texture ( ), run.marks ? run.marks->numbers : gpu::texture ( ), run.marks ? run.marks->deep : gpu::texture ( ), { }, { }, picturing_found ( meshes, one.picture, false ) };

		knobs [ 3 ] = one.share;

		for ( int32_t i = 0; i < 4; i++ )
			knobs [ 4 + i ] = one.own [ i ];

		if ( !into.value || !post_pass ( post, list, light ? slot.over_light : slot.over_picture, into, run.width, run.height, false, pictures, knobs, "filter" ) )
			return false;

		out = into;

	}

	return true;

}

gpu::texture graphics::filters_between ( gpu::device on, int32_t width, int32_t height, bool light, gpu::texture& kept ) {

	if ( kept.value )
		return kept;

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = light ? gpu::format::RGBA16_FLOAT : gpu::format::RGBA8_UNORM;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.name = "between filters";
	kept = gpu::texture_make ( on, desc );

	return kept;

}

void graphics::filters_drop ( gpu::device on, gpu::texture* kept ) {

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::texture_destroy ( on, kept [ i ] );
		kept [ i ] = gpu::texture ( );

	}

}

void graphics::filters_end ( post_drawer& post, stock::list < filter_slot >& slots ) {

	for ( const filter_slot& one : slots ) {

		gpu::pipeline_destroy ( post.on, one.over_light );
		gpu::pipeline_destroy ( post.on, one.over_picture );
		gpu::shader_destroy ( post.on, one.pixel );

	}

	slots.clear ( );

}