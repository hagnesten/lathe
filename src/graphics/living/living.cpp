#include "graphics/living/living.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::living_shader_head =
	"struct live_place {\n"
	"\tint2 cell;\n"
	"\tint2 size;\n"
	"\tfloat2 uv;\n"
	"\tfloat time;\n"
	"\tfloat step;\n"
	"\tuint count;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"[draw] uniform live_knobs {\n"
	"\tfloat4 own;\n"
	"\tfloat time;\n"
	"\tfloat step;\n"
	"\tuint count;\n"
	"\tuint spare;\n"
	"}\n"
	"\n"
	"[pass] texture2d live_before;\n"
	"[pass] image2d < rgba16f > live_after;\n"
	"\n"
	"float4 before_at ( int2 cell ) {\n"
	"\tif ( live_knobs.count == 0u )\n"
	"\t\treturn float4 ( 0, 0, 0, 0 );\n"
	"\tint2 sides = int2 ( size ( live_before ) );\n"
	"\treturn load ( live_before, ( cell % sides + sides ) % sides, 0 );\n"
	"}\n";

constinit const char* const graphics::living_shader_source =
	"compute ( 8, 8, 1 ) void live_run ( uint3 thread : thread_id ) {\n"
	"\tlive_place at;\n"
	"\tat.cell = int2 ( thread.xy );\n"
	"\tat.size = int2 ( size ( live_before ) );\n"
	"\tif ( at.cell.x < at.size.x && at.cell.y < at.size.y ) {\n"
	"\t\tat.uv = ( float2 ( at.cell ) + 0.5 ) / float2 ( at.size );\n"
	"\t\tat.time = live_knobs.time;\n"
	"\t\tat.step = live_knobs.step;\n"
	"\t\tat.count = live_knobs.count;\n"
	"\t\tat.own = live_knobs.own;\n"
	"\t\tstore ( live_after, at.cell, live ( before_at ( at.cell ), at ) );\n"
	"\t}\n"
	"}\n";

bool graphics::living_live ( stock::name path ) {

	return stock::starts ( path.get ( ), LIVING_PREFIX );

}

bool graphics::living_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	path = stock::text ( name );

	if ( !( path == LIVING_BUILT_IN ) )
		return paints_file_read ( *static_cast < paint_program* > ( context ), path, source );

	source = stock::text ( living_shader_head );

	return true;

}

bool graphics::living_compile ( const stock::text& root, const stock::text& code, paint_program& out ) {

	shade::request asked;
	stock::writer source;

	out = paint_program ( );
	out.root = root;
	out.asked.code = code;
	source.add ( "import \"" LIVING_BUILT_IN "\";\n" );

	if ( code.empty ( ) )
		source.add ( "float4 live ( float4 before, live_place at ) {\n\treturn before;\n}\n" );
	else
		source.add ( "import \"" ).add ( code ).add ( "\";\n" );

	source.add ( living_shader_source );
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = "live_run";
	asked.reader = living_read;
	asked.reader_context = &out;

	if ( !shade::compile ( asked, out.made ) ) {

		paints_say ( out, code, asked.file );

		return false;

	}

	for ( const shade::resource& one : out.made.reflect.resources )
		if ( !one.name.starts ( "live_" ) )
			out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( one.name ).add ( " cannot be bound: a live picture has its four own numbers and what it was before" ).take ( );

	return out.problem.empty ( );

}

bool graphics::living_begin ( mesh_drawer& drawer ) {

	living_state& state = drawer.living;

	if ( state.tried )
		return state.keep_pipeline.value != 0;

	paint_program plain;

	state.tried = true;

	if ( !living_compile ( drawer.content_root, stock::text ( ), plain ) ) {

		notes_say ( drawer.said, plain.problem );

		return false;

	}

	const shade::reflection* stage = &plain.made.reflect;

	state.before_binding = shaders_binding ( plain.made.reflect, "live_before" );
	state.after_binding = shaders_binding ( plain.made.reflect, "live_after" );
	state.keep = shaders_make ( drawer.on, plain.made );

	if ( state.keep.value && shaders_layouts ( drawer.on, &stage, 1, state.layouts ) )
		state.keep_pipeline = living_pipeline ( drawer, state.keep, "keep a live picture" );

	return state.keep_pipeline.value != 0;

}

gpu::pipeline graphics::living_pipeline ( const mesh_drawer& drawer, gpu::shader code, const char* name ) {

	gpu::pipeline_desc desc;

	desc.compute = code;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.living.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.living.layouts [ 1 ];
	desc.draw_data_size = LIVING_KNOBS;
	desc.name = name;

	return gpu::pipeline_make ( drawer.on, desc );

}

void graphics::living_fill ( mesh_drawer& drawer, living_slot& into ) {

	paint_program read;
	bool fine = living_compile ( drawer.content_root, stock::text ( into.asked.file.get ( ) ), read );
	gpu::shader code = fine ? shaders_make ( drawer.on, read.made ) : gpu::shader ( );
	gpu::pipeline pipeline = code.value ? living_pipeline ( drawer, code, "live picture" ) : gpu::pipeline ( );

	if ( pipeline.value ) {

		gpu::pipeline_destroy ( drawer.on, into.pipeline );
		gpu::shader_destroy ( drawer.on, into.code );
		into.code = code;
		into.pipeline = pipeline;

	} else {

		gpu::shader_destroy ( drawer.on, code );

		if ( read.problem.empty ( ) )
			read.problem = stock::writer ( ).add ( read.asked.code ).add ( ": the graphics card refused it" ).take ( );

	}

	into.program = stock::move ( read );
	notes_say ( drawer.said, into.program.problem );

}

bool graphics::living_make ( mesh_drawer& drawer, living_slot& into ) {

	gpu::texture_desc desc;

	desc.width = into.asked.width;
	desc.height = into.asked.height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_STORAGE;
	desc.name = "live picture";

	for ( gpu::texture& one : into.pictures )
		one = gpu::texture_make ( drawer.on, desc );

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::bind_item items [ 2 ];

		items [ 0 ].slot = drawer.living.before_binding;
		items [ 0 ].picture = gpu::texture_view ( drawer.on, into.pictures [ i ] );
		items [ 1 ].slot = drawer.living.after_binding;
		items [ 1 ].picture = gpu::texture_view ( drawer.on, into.pictures [ 1 - i ] );
		into.sets [ i ] = gpu::bind_set_make ( drawer.on, drawer.living.layouts [ 1 ], items, 2 );

	}

	drawer.loads++;

	return into.sets [ 0 ].value && into.sets [ 1 ].value;

}

void graphics::living_drop ( mesh_drawer& drawer, living_slot& which ) {

	for ( gpu::bind_set& one : which.sets ) {

		gpu::bind_set_destroy ( drawer.on, one );
		one = gpu::bind_set ( );

	}

	for ( gpu::texture& one : which.pictures )
		meshes_picture_drop ( drawer, one );

	which.steps = 0;
	drawer.loads++;

}

void graphics::living_take ( mesh_drawer& drawer, const living_item& item, double time ) {

	if ( item.name.empty ( ) || item.file.empty ( ) || !living_begin ( drawer ) )
		return;

	living_slot* at = nullptr;
	living_item asked = item;

	asked.width = stock::clamp ( item.width, LIVING_SIDE_LEAST, LIVING_SIDE_MOST );
	asked.height = stock::clamp ( item.height, LIVING_SIDE_LEAST, LIVING_SIDE_MOST );

	for ( living_slot& one : drawer.living.slots )
		if ( one.asked.name == item.name )
			at = &one;

	if ( !at ) {

		if ( drawer.living.slots.count ( ) >= LIVING_MOST ) {

			notes_limit ( drawer.said, LIVING_MOST, "live pictures" );

			return;

		}

		drawer.living.slots.push ( living_slot ( ) );
		at = &drawer.living.slots.back ( );
		at->idle = 1;

	}

	bool fresh = !( at->asked.file == asked.file );
	bool resized = at->asked.width != asked.width || at->asked.height != asked.height;

	at->time = at->idle > 0 ? time : stock::max ( at->time, time );
	at->idle = 0;
	at->asked = asked;

	if ( fresh )
		living_fill ( drawer, *at );

	if ( fresh || resized )
		living_drop ( drawer, *at );

}

int64_t graphics::living_due ( const living_slot& of ) {

	return 1 + static_cast < int64_t > ( stock::floor ( stock::max ( of.time, 0.0 ) * static_cast < double > ( stock::clamp ( of.asked.rate, 0.0f, 1000.0f ) ) + 0.0001 ) );

}

bool graphics::living_step ( mesh_drawer& drawer, gpu::commands list, living_slot& at, gpu::pipeline pipeline, int32_t from ) {

	living_knobs knobs;

	stock::bytes_copy ( knobs.own, at.asked.own, sizeof ( knobs.own ) );
	knobs.step = at.asked.rate > 0.0f ? 1.0f / at.asked.rate : 0.0f;
	knobs.time = static_cast < float > ( at.steps ) * knobs.step;
	knobs.count = static_cast < uint32_t > ( at.steps );

	return gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, &knobs, LIVING_KNOBS ) && gpu::bind_set_use ( list, 1, at.sets [ from ] ) && gpu::dispatch ( list, ( at.asked.width + 7 ) / 8, ( at.asked.height + 7 ) / 8, 1 );

}

bool graphics::living_run ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( int32_t i = drawer.living.slots.count ( ) - 1; fine && i >= 0; i-- ) {

		living_slot& one = drawer.living.slots [ i ];

		if ( one.idle++ > LIVING_KEPT_FRAMES ) {

			living_drop ( drawer, one );
			gpu::pipeline_destroy ( drawer.on, one.pipeline );
			gpu::shader_destroy ( drawer.on, one.code );
			drawer.living.slots.remove ( i );

			continue;

		}

		int64_t due = living_due ( one );
		int32_t from = 0;

		if ( one.idle > 1 || !one.pipeline.value || due == one.steps )
			continue;

		if ( due < one.steps )
			one.steps = 0;

		if ( !one.pictures [ 0 ].value && !living_make ( drawer, one ) )
			return false;

		int32_t wanted = static_cast < int32_t > ( stock::min ( due - one.steps, static_cast < int64_t > ( LIVING_STEPS_MOST ) ) );

		for ( int32_t s = 0; fine && s < wanted; s++ ) {

			fine = living_step ( drawer, list, one, one.pipeline, from );
			from = 1 - from;
			one.steps++;

		}

		one.steps = due;
		fine = fine && ( from == 0 || living_step ( drawer, list, one, drawer.living.keep_pipeline, 1 ) );

	}

	return fine;

}

gpu::texture graphics::living_found ( const mesh_drawer& drawer, const stock::text& path ) {

	stock::text name = path.part ( stock::length ( LIVING_PREFIX ), path.size ( ) );

	for ( const living_slot& one : drawer.living.slots )
		if ( name == one.asked.name.get ( ) )
			return one.pictures [ 0 ];

	return gpu::texture ( );

}

int32_t graphics::living_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( living_slot& one : drawer.living.slots ) {

		if ( one.program.files.find ( path ) < 0 )
			continue;

		living_fill ( drawer, one );
		done++;

	}

	return done;

}

void graphics::living_end ( mesh_drawer& drawer ) {

	living_state& state = drawer.living;

	for ( living_slot& one : state.slots ) {

		living_drop ( drawer, one );
		gpu::pipeline_destroy ( drawer.on, one.pipeline );
		gpu::shader_destroy ( drawer.on, one.code );

	}

	gpu::pipeline_destroy ( drawer.on, state.keep_pipeline );
	gpu::shader_destroy ( drawer.on, state.keep );

	for ( gpu::bind_layout one : state.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	state = living_state ( );

}