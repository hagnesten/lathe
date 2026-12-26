#include "graphics/herding/herding.h"
#include "graphics/living/living.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::herding_shader_head =
	"struct row_place {\n"
	"\tuint row;\n"
	"\tuint rows;\n"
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
	"\tuint rows;\n"
	"\tuint given;\n"
	"\tuint spare_a;\n"
	"\tuint spare_b;\n"
	"\tuint spare_c;\n"
	"}\n"
	"\n"
	"[pass] buffer < float4 > live_given;\n"
	"\n"
	"uint given_count ( ) {\n"
	"\treturn live_knobs.given;\n"
	"}\n"
	"\n"
	"float4 given_at ( uint row ) {\n"
	"\tif ( row >= live_knobs.given )\n"
	"\t\treturn float4 ( 0, 0, 0, 0 );\n"
	"\treturn live_given [ row ];\n"
	"}\n";

constinit const char* const graphics::herding_shader_source =
	"[pass] buffer < live_row > live_before;\n"
	"[pass] rw_buffer < live_row > live_after;\n"
	"\n"
	"live_row row_at ( uint row ) {\n"
	"\treturn live_before [ min ( row, live_knobs.rows - 1u ) ];\n"
	"}\n"
	"\n"
	"compute ( 64, 1, 1 ) void live_run ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= live_knobs.rows )\n"
	"\t\treturn;\n"
	"\trow_place at;\n"
	"\tat.row = thread.x;\n"
	"\tat.rows = live_knobs.rows;\n"
	"\tat.time = live_knobs.time;\n"
	"\tat.step = live_knobs.step;\n"
	"\tat.count = live_knobs.count;\n"
	"\tat.own = live_knobs.own;\n"
	"\tlive_after [ thread.x ] = live ( live_before [ thread.x ], at );\n"
	"}\n";

constinit const char* const graphics::herding_clear_source =
	"[draw] uniform clear_knobs {\n"
	"\tfloat4 own;\n"
	"\tfloat time;\n"
	"\tfloat step;\n"
	"\tuint count;\n"
	"\tuint rows;\n"
	"\tfloat4 spare;\n"
	"}\n"
	"\n"
	"[pass] rw_buffer < uint > clear_rows;\n"
	"\n"
	"compute ( 64, 1, 1 ) void clear_run ( uint3 thread : thread_id ) {\n"
	"\tfor ( uint i = 0u; i < 16u; i++ ) {\n"
	"\t\tuint at = thread.x * 16u + i;\n"
	"\t\tif ( at < clear_knobs.rows )\n"
	"\t\t\tclear_rows [ at ] = 0u;\n"
	"\t}\n"
	"}\n";

bool graphics::herding_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	paint_program& into = *static_cast < paint_program* > ( context );

	path = stock::text ( name );

	if ( !( path == HERDING_BUILT_IN ) )
		return paints_file_read ( into, path, source );

	source = stock::text ( herding_shader_head );

	return true;

}

bool graphics::herding_compile ( const stock::text& root, const stock::text& code, paint_program& out ) {

	shade::request asked;
	stock::text source = stock::writer ( ).add ( "import \"" HERDING_BUILT_IN "\";\nimport \"" ).add ( code ).add ( "\";\n" ).add ( herding_shader_source ).take ( );

	out = paint_program ( );
	out.root = root;
	out.asked.code = code;

	if ( models::wires_is ( code ) ) {

		out.problem = stock::writer ( ).add ( code ).add ( ": a live buffer is made by a .shade file, not by a graph" ).take ( );

		return false;

	}

	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = "live_run";
	asked.reader = herding_read;
	asked.reader_context = &out;
	asked.guarded = true;

	if ( !shade::compile ( asked, out.made ) ) {

		paints_say ( out, code, asked.file );

		return false;

	}

	for ( const shade::resource& one : out.made.reflect.resources )
		if ( !one.name.starts ( "live_" ) )
			out.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( one.name ).add ( " cannot be bound: a live buffer has its four own numbers, what it was given and what it was before" ).take ( );

	if ( out.problem.empty ( ) && herding_row_bytes ( out ) > HERDING_ROW_BYTES_MOST )
		out.problem = stock::writer ( ).add ( code ).add ( ": a live_row is " ).number ( herding_row_bytes ( out ) ).add ( " bytes, and " ).number ( HERDING_ROW_BYTES_MOST ).add ( " is the most" ).take ( );

	return out.problem.empty ( );

}

int32_t graphics::herding_row_bytes ( const paint_program& of ) {

	for ( const shade::resource& one : of.made.reflect.resources )
		if ( one.name == "live_after" )
			return one.size;

	return 0;

}

bool graphics::herding_begin ( mesh_drawer& drawer ) {

	herd_state& state = drawer.herding;
	shade::result made;

	if ( state.tried )
		return state.clear_pipeline.value != 0;

	state.tried = true;

	if ( !shaders_compile ( herding_clear_source, "clear_run", made, drawer.problem ) )
		return false;

	const shade::reflection* stage = &made.reflect;

	state.clear_binding = shaders_binding ( made.reflect, "clear_rows" );
	state.clear = shaders_make ( drawer.on, made );

	if ( state.clear.value && shaders_layouts ( drawer.on, &stage, 1, state.layouts ) )
		state.clear_pipeline = herding_pipeline ( drawer, state.clear, state.layouts, "empty a live buffer" );

	return state.clear_pipeline.value != 0;

}

gpu::pipeline graphics::herding_pipeline ( const mesh_drawer& drawer, gpu::shader code, const gpu::bind_layout* layouts, const char* name ) {

	gpu::pipeline_desc desc;

	desc.compute = code;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = layouts [ 0 ];
	desc.layouts [ 1 ] = layouts [ 1 ];
	desc.draw_data_size = HERDING_KNOBS;
	desc.name = name;

	return gpu::pipeline_make ( drawer.on, desc );

}

void graphics::herding_fill ( mesh_drawer& drawer, herd_slot& into ) {

	herd_slot made;

	if ( herding_compile ( drawer.content_root, stock::text ( into.asked.file.get ( ) ), made.program ) ) {

		const shade::reflection* stage = &made.program.made.reflect;

		made.code = shaders_make ( drawer.on, made.program.made );

		if ( made.code.value && shaders_layouts ( drawer.on, &stage, 1, made.layouts ) )
			made.pipeline = herding_pipeline ( drawer, made.code, made.layouts, "live buffer" );

		if ( !made.pipeline.value )
			made.program.problem = stock::writer ( ).add ( made.program.asked.code ).add ( ": the graphics card refused it" ).take ( );

	}

	notes_say ( drawer.said, made.program.problem );

	if ( !made.pipeline.value ) {

		herding_code_drop ( drawer, made );
		into.program.files = stock::move ( made.program.files );
		into.program.problem = stock::move ( made.program.problem );

		return;

	}

	int32_t row_bytes = herding_row_bytes ( made.program );

	if ( row_bytes != into.row_bytes )
		herding_drop ( drawer, into );

	gpu::bind_set_destroy ( drawer.on, into.set );
	into.set = gpu::bind_set ( );
	herding_code_drop ( drawer, into );
	into.row_bytes = row_bytes;
	into.code = made.code;
	into.pipeline = made.pipeline;
	into.program = stock::move ( made.program );

	for ( int32_t i = 0; i < 4; i++ )
		into.layouts [ i ] = made.layouts [ i ];

}

void graphics::herding_code_drop ( const mesh_drawer& drawer, herd_slot& which ) {

	gpu::pipeline_destroy ( drawer.on, which.pipeline );
	gpu::shader_destroy ( drawer.on, which.code );
	which.pipeline = gpu::pipeline ( );
	which.code = gpu::shader ( );

	for ( gpu::bind_layout& one : which.layouts ) {

		gpu::bind_layout_destroy ( drawer.on, one );
		one = gpu::bind_layout ( );

	}

}

void graphics::herding_drop ( mesh_drawer& drawer, herd_slot& which ) {

	gpu::bind_set_destroy ( drawer.on, which.set );
	which.set = gpu::bind_set ( );

	for ( gpu::buffer& one : which.rows ) {

		gpu::buffer_destroy ( drawer.on, one );
		one = gpu::buffer ( );

	}

	which.steps = 0;
	drawer.loads++;

}

void graphics::herding_forget ( mesh_drawer& drawer, herd_slot& which ) {

	herding_drop ( drawer, which );
	herding_code_drop ( drawer, which );
	gpu::buffer_destroy ( drawer.on, which.given );
	which = herd_slot ( );
	which.idle = 1;

}

graphics::herd_slot* graphics::herding_place ( mesh_drawer& drawer, const herd_item& asked ) {

	if ( asked.name.empty ( ) || asked.file.empty ( ) || !herding_begin ( drawer ) )
		return nullptr;

	for ( herd_slot& one : drawer.herding.slots ) {

		if ( !( one.asked.name == asked.name ) )
			continue;

		if ( !( one.asked.file == asked.file ) )
			herding_forget ( drawer, one );
		else if ( one.asked.rows != asked.rows )
			herding_drop ( drawer, one );

		one.asked = asked;

		return &one;

	}

	if ( drawer.herding.slots.count ( ) >= HERDING_MOST ) {

		notes_limit ( drawer.said, HERDING_MOST, "live buffers" );

		return nullptr;

	}

	herd_slot made;

	made.asked = asked;
	made.idle = 1;
	drawer.herding.slots.push ( stock::move ( made ) );

	return &drawer.herding.slots.back ( );

}

void graphics::herding_take ( mesh_drawer& drawer, const herd_item& item, double time ) {

	herd_item asked = item;

	asked.rows = stock::clamp ( item.rows, 1, HERDING_ROWS_MOST );

	if ( asked.given.count ( ) > HERDING_GIVEN_MOST * 4 )
		asked.given.resize ( HERDING_GIVEN_MOST * 4 );

	herd_slot* at = herding_place ( drawer, asked );

	if ( !at )
		return;

	at->time = at->idle > 0 ? time : stock::max ( at->time, time );
	at->idle = 0;

	if ( !at->pipeline.value && at->program.problem.empty ( ) )
		herding_fill ( drawer, *at );

}

bool graphics::herding_clear ( mesh_drawer& drawer, gpu::commands list, gpu::buffer which ) {

	herd_state& state = drawer.herding;
	herd_knobs knobs;
	gpu::bind_item item;

	item.slot = state.clear_binding;
	item.data = which;
	item.size = gpu::buffer_about ( drawer.on, which )->size;
	knobs.rows = static_cast < uint32_t > ( item.size / 4 );

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, state.layouts [ 1 ], &item, 1 );
	int32_t groups = static_cast < int32_t > ( ( knobs.rows + HERDING_GROUP * 16 - 1 ) / ( HERDING_GROUP * 16 ) );
	bool fine = set.value && gpu::pipeline_set ( list, state.clear_pipeline ) && gpu::draw_data ( list, &knobs, HERDING_KNOBS ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, groups, 1, 1 );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::herding_make ( mesh_drawer& drawer, gpu::commands list, herd_slot& into ) {

	gpu::buffer_desc desc;
	int32_t rows = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( into.asked.rows ), static_cast < int64_t > ( HERDING_BYTES_MOST / into.row_bytes ) ) );

	if ( rows < into.asked.rows )
		notes_say ( drawer.said, stock::writer ( ).add ( "the live buffer " ).add ( into.asked.name.get ( ) ).add ( " has room for " ).number ( rows ).add ( " rows of " ).number ( into.row_bytes ).add ( " bytes" ).take ( ) );

	desc.size = static_cast < int64_t > ( rows ) * into.row_bytes;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_COPY_TARGET;
	desc.name = "live buffer";

	for ( gpu::buffer& one : into.rows )
		one = gpu::buffer_make ( drawer.on, desc );

	drawer.loads++;

	return into.rows [ 0 ].value && into.rows [ 1 ].value && herding_clear ( drawer, list, into.rows [ 0 ] );

}

bool graphics::herding_give ( mesh_drawer& drawer, gpu::commands list, herd_slot& into ) {

	int32_t count = into.asked.given.count ( ) / 4;
	int32_t room = stock::max ( into.given_room, 16 );
	uint64_t key = stock::hash_bytes ( into.asked.given.data ( ), static_cast < int64_t > ( count ) * 16, 14695981039346656037ull );
	gpu::bind_item items [ 3 ];

	while ( room < count )
		room *= 2;

	if ( room != into.given_room ) {

		gpu::buffer_desc desc;

		desc.size = static_cast < int64_t > ( room ) * 16;
		desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
		desc.name = "what a live buffer is given";
		gpu::buffer_destroy ( drawer.on, into.given );
		gpu::bind_set_destroy ( drawer.on, into.set );
		into.set = gpu::bind_set ( );
		into.given = gpu::buffer_make ( drawer.on, desc );
		into.given_room = into.given.value ? room : 0;
		into.given_key = 0;

	}

	if ( !into.given.value )
		return false;

	if ( count > 0 && into.given_key != key && !gpu::upload_to_buffer ( list, into.given, 0, into.asked.given.data ( ), static_cast < int64_t > ( count ) * 16 ) )
		return false;

	into.given_key = key;

	if ( into.set.value )
		return true;

	const char* const names [ 3 ] = { "live_given", "live_before", "live_after" };
	const gpu::buffer bound [ 3 ] = { into.given, into.rows [ 0 ], into.rows [ 1 ] };

	for ( int32_t i = 0; i < 3; i++ ) {

		items [ i ].slot = shaders_binding ( into.program.made.reflect, names [ i ] );
		items [ i ].data = bound [ i ];
		items [ i ].size = gpu::buffer_about ( drawer.on, bound [ i ] )->size;

	}

	into.set = gpu::bind_set_make ( drawer.on, into.layouts [ 1 ], items, 3 );

	return into.set.value != 0;

}

bool graphics::herding_step ( gpu::commands list, herd_slot& at ) {

	herd_knobs knobs;

	stock::bytes_copy ( knobs.own, at.asked.own, sizeof ( knobs.own ) );
	knobs.step = at.asked.rate > 0.0f ? 1.0f / at.asked.rate : 0.0f;
	knobs.time = static_cast < float > ( at.steps ) * knobs.step;
	knobs.count = static_cast < uint32_t > ( at.steps );
	knobs.rows = static_cast < uint32_t > ( stock::min ( at.asked.rows, HERDING_BYTES_MOST / at.row_bytes ) );
	knobs.given = static_cast < uint32_t > ( at.asked.given.count ( ) / 4 );

	int64_t bytes = static_cast < int64_t > ( knobs.rows ) * at.row_bytes;

	return gpu::pipeline_set ( list, at.pipeline ) && gpu::draw_data ( list, &knobs, HERDING_KNOBS ) && gpu::bind_set_use ( list, 1, at.set ) && gpu::dispatch ( list, static_cast < int32_t > ( ( knobs.rows + HERDING_GROUP - 1 ) / HERDING_GROUP ), 1, 1 ) && gpu::copy_buffer ( list, at.rows [ 1 ], 0, at.rows [ 0 ], 0, bytes );

}

bool graphics::herding_run ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( int32_t i = drawer.herding.slots.count ( ) - 1; fine && i >= 0; i-- ) {

		herd_slot& one = drawer.herding.slots [ i ];

		if ( one.idle++ > LIVING_KEPT_FRAMES ) {

			herding_forget ( drawer, one );
			drawer.herding.slots.remove ( i );

			continue;

		}

		int64_t due = 1 + static_cast < int64_t > ( stock::floor ( stock::max ( one.time, 0.0 ) * static_cast < double > ( stock::clamp ( one.asked.rate, 0.0f, 1000.0f ) ) + 0.0001 ) );

		if ( one.idle > 1 || !one.pipeline.value || due == one.steps )
			continue;

		if ( due < one.steps ) {

			one.steps = 0;
			fine = !one.rows [ 0 ].value || herding_clear ( drawer, list, one.rows [ 0 ] );

		}

		fine = fine && ( one.rows [ 0 ].value || herding_make ( drawer, list, one ) ) && herding_give ( drawer, list, one );

		int32_t wanted = static_cast < int32_t > ( stock::min ( due - one.steps, static_cast < int64_t > ( LIVING_STEPS_MOST ) ) );

		for ( int32_t s = 0; fine && s < wanted; s++ ) {

			fine = herding_step ( list, one );
			one.steps++;

		}

		one.steps = due;

	}

	return fine;

}

gpu::buffer graphics::herding_found ( mesh_drawer& drawer, const stock::text& path, int32_t row_bytes ) {

	herd_state& state = drawer.herding;
	stock::text name = path.starts ( LIVING_PREFIX ) ? path.part ( stock::length ( LIVING_PREFIX ), path.size ( ) ) : stock::text ( );

	for ( const herd_slot& one : state.slots ) {

		if ( !one.rows [ 0 ].value || !( name == one.asked.name.get ( ) ) )
			continue;

		if ( one.row_bytes == row_bytes )
			return one.rows [ 0 ];

		notes_say ( drawer.said, stock::writer ( ).add ( path ).add ( " has rows of " ).number ( one.row_bytes ).add ( " bytes, and the code that reads it expects " ).number ( row_bytes ).take ( ) );

	}

	if ( !state.blank.value ) {

		gpu::buffer_desc desc;

		desc.size = PAINTS_VALUE_BYTES_MOST;
		desc.uses = GPU_BUFFER_STORAGE;
		desc.memory = gpu::memory_kind::UPLOAD;
		desc.name = "no live buffer";
		state.blank = gpu::buffer_make ( drawer.on, desc );

		if ( state.blank.value )
			stock::bytes_zero ( gpu::buffer_mapped ( drawer.on, state.blank ), desc.size );

	}

	return state.blank;

}

int64_t graphics::herding_bytes ( const mesh_drawer& drawer, gpu::buffer which, int32_t row_bytes ) {

	const gpu::buffer_desc* about = gpu::buffer_about ( drawer.on, which );

	return about ? about->size / row_bytes * row_bytes : 0;

}

int32_t graphics::herding_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( herd_slot& one : drawer.herding.slots ) {

		if ( one.program.files.find ( path ) < 0 )
			continue;

		herding_fill ( drawer, one );
		done++;

	}

	return done;

}

void graphics::herding_end ( mesh_drawer& drawer ) {

	herd_state& state = drawer.herding;

	for ( herd_slot& one : state.slots )
		herding_forget ( drawer, one );

	gpu::pipeline_destroy ( drawer.on, state.clear_pipeline );
	gpu::shader_destroy ( drawer.on, state.clear );
	gpu::buffer_destroy ( drawer.on, state.blank );

	for ( gpu::bind_layout one : state.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	state = herd_state ( );

}