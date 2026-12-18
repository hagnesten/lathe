#include "program/triangle/triangle.h"
#include "shade/spirv/words/words.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void program::triangle_vertex_words ( stock::list < uint32_t >& out ) {

	shade::spirv_words made;
	uint32_t type_void = made.id ( );
	uint32_t type_function = made.id ( );
	uint32_t type_float = made.id ( );
	uint32_t type_vector = made.id ( );
	uint32_t type_int = made.id ( );
	uint32_t type_uint = made.id ( );
	uint32_t three = made.id ( );
	uint32_t type_array = made.id ( );
	uint32_t type_block = made.id ( );
	uint32_t pointer_block = made.id ( );
	uint32_t corners = made.id ( );
	uint32_t pointer_corner = made.id ( );
	uint32_t pointer_index = made.id ( );
	uint32_t index = made.id ( );
	uint32_t type_vertex = made.id ( );
	uint32_t pointer_vertex = made.id ( );
	uint32_t vertex = made.id ( );
	uint32_t pointer_output = made.id ( );
	uint32_t color = made.id ( );
	uint32_t zero = made.id ( );
	uint32_t one = made.id ( );
	uint32_t main = made.id ( );
	uint32_t label = made.id ( );

	made.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_SHADER );
	made.op ( SPIRV_OP_MEMORY_MODEL, SPIRV_ADDRESSING_LOGICAL, SPIRV_MEMORY_GLSL450 );
	made.begin ( SPIRV_OP_ENTRY_POINT );
	made.put ( SPIRV_MODEL_VERTEX );
	made.put ( main );
	made.put_text ( "main" );
	made.put ( index );
	made.put ( vertex );
	made.put ( color );
	made.put ( corners );
	made.end ( );
	made.op ( SPIRV_OP_DECORATE, index, SPIRV_DECORATION_BUILT_IN, SPIRV_BUILT_IN_VERTEX_INDEX );
	made.op ( SPIRV_OP_DECORATE, type_array, SPIRV_DECORATION_ARRAY_STRIDE, 16 );
	made.op ( SPIRV_OP_DECORATE, type_block, SPIRV_DECORATION_BLOCK );
	made.op ( SPIRV_OP_MEMBER_DECORATE, type_block, 0, SPIRV_DECORATION_OFFSET, 0 );
	made.op ( SPIRV_OP_MEMBER_DECORATE, type_block, 1, SPIRV_DECORATION_OFFSET, 48 );
	made.op ( SPIRV_OP_DECORATE, type_vertex, SPIRV_DECORATION_BLOCK );
	made.op ( SPIRV_OP_MEMBER_DECORATE, type_vertex, 0, SPIRV_DECORATION_BUILT_IN, SPIRV_BUILT_IN_POSITION );
	made.op ( SPIRV_OP_DECORATE, color, SPIRV_DECORATION_LOCATION, 0 );
	made.op ( SPIRV_OP_TYPE_VOID, type_void );
	made.op ( SPIRV_OP_TYPE_FUNCTION, type_function, type_void );
	made.op ( SPIRV_OP_TYPE_FLOAT, type_float, 32 );
	made.op ( SPIRV_OP_TYPE_VECTOR, type_vector, type_float, 4 );
	made.op ( SPIRV_OP_TYPE_INT, type_int, 32, 1 );
	made.op ( SPIRV_OP_TYPE_INT, type_uint, 32, 0 );
	made.op ( SPIRV_OP_CONSTANT, type_uint, three, 3 );
	made.op ( SPIRV_OP_TYPE_ARRAY, type_array, type_vector, three );
	made.op ( SPIRV_OP_TYPE_STRUCT, type_block, type_array, type_array );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_block, SPIRV_STORAGE_PUSH_CONSTANT, type_block );
	made.op ( SPIRV_OP_VARIABLE, pointer_block, corners, SPIRV_STORAGE_PUSH_CONSTANT );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_corner, SPIRV_STORAGE_PUSH_CONSTANT, type_vector );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_index, SPIRV_STORAGE_INPUT, type_int );
	made.op ( SPIRV_OP_VARIABLE, pointer_index, index, SPIRV_STORAGE_INPUT );
	made.op ( SPIRV_OP_TYPE_STRUCT, type_vertex, type_vector );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_vertex, SPIRV_STORAGE_OUTPUT, type_vertex );
	made.op ( SPIRV_OP_VARIABLE, pointer_vertex, vertex, SPIRV_STORAGE_OUTPUT );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_output, SPIRV_STORAGE_OUTPUT, type_vector );
	made.op ( SPIRV_OP_VARIABLE, pointer_output, color, SPIRV_STORAGE_OUTPUT );
	made.op ( SPIRV_OP_CONSTANT, type_int, zero, 0 );
	made.op ( SPIRV_OP_CONSTANT, type_int, one, 1 );
	made.op ( SPIRV_OP_FUNCTION, type_void, main, SPIRV_FUNCTION_NONE, type_function );
	made.op ( SPIRV_OP_LABEL, label );

	uint32_t which = made.id ( );
	uint32_t place = made.id ( );
	uint32_t position = made.id ( );
	uint32_t written = made.id ( );
	uint32_t tint_place = made.id ( );
	uint32_t tint = made.id ( );

	made.op ( SPIRV_OP_LOAD, type_int, which, index );
	made.op ( SPIRV_OP_ACCESS_CHAIN, pointer_corner, place, corners, zero, which );
	made.op ( SPIRV_OP_LOAD, type_vector, position, place );
	made.op ( SPIRV_OP_ACCESS_CHAIN, pointer_output, written, vertex, zero );
	made.op ( SPIRV_OP_STORE, written, position );
	made.op ( SPIRV_OP_ACCESS_CHAIN, pointer_corner, tint_place, corners, one, which );
	made.op ( SPIRV_OP_LOAD, type_vector, tint, tint_place );
	made.op ( SPIRV_OP_STORE, color, tint );
	made.op ( SPIRV_OP_RETURN );
	made.op ( SPIRV_OP_FUNCTION_END );
	made.module ( out );

}

void program::triangle_pixel_words ( stock::list < uint32_t >& out ) {

	shade::spirv_words made;
	uint32_t type_void = made.id ( );
	uint32_t type_function = made.id ( );
	uint32_t type_float = made.id ( );
	uint32_t type_vector = made.id ( );
	uint32_t pointer_input = made.id ( );
	uint32_t color = made.id ( );
	uint32_t pointer_output = made.id ( );
	uint32_t target = made.id ( );
	uint32_t main = made.id ( );
	uint32_t label = made.id ( );
	uint32_t value = made.id ( );

	made.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_SHADER );
	made.op ( SPIRV_OP_MEMORY_MODEL, SPIRV_ADDRESSING_LOGICAL, SPIRV_MEMORY_GLSL450 );
	made.begin ( SPIRV_OP_ENTRY_POINT );
	made.put ( SPIRV_MODEL_FRAGMENT );
	made.put ( main );
	made.put_text ( "main" );
	made.put ( color );
	made.put ( target );
	made.end ( );
	made.op ( SPIRV_OP_EXECUTION_MODE, main, SPIRV_MODE_ORIGIN_UPPER_LEFT );
	made.op ( SPIRV_OP_DECORATE, color, SPIRV_DECORATION_LOCATION, 0 );
	made.op ( SPIRV_OP_DECORATE, target, SPIRV_DECORATION_LOCATION, 0 );
	made.op ( SPIRV_OP_TYPE_VOID, type_void );
	made.op ( SPIRV_OP_TYPE_FUNCTION, type_function, type_void );
	made.op ( SPIRV_OP_TYPE_FLOAT, type_float, 32 );
	made.op ( SPIRV_OP_TYPE_VECTOR, type_vector, type_float, 4 );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_input, SPIRV_STORAGE_INPUT, type_vector );
	made.op ( SPIRV_OP_VARIABLE, pointer_input, color, SPIRV_STORAGE_INPUT );
	made.op ( SPIRV_OP_TYPE_POINTER, pointer_output, SPIRV_STORAGE_OUTPUT, type_vector );
	made.op ( SPIRV_OP_VARIABLE, pointer_output, target, SPIRV_STORAGE_OUTPUT );
	made.op ( SPIRV_OP_FUNCTION, type_void, main, SPIRV_FUNCTION_NONE, type_function );
	made.op ( SPIRV_OP_LABEL, label );
	made.op ( SPIRV_OP_LOAD, type_vector, value, color );
	made.op ( SPIRV_OP_STORE, target, value );
	made.op ( SPIRV_OP_RETURN );
	made.op ( SPIRV_OP_FUNCTION_END );
	made.module ( out );

}

program::triangle_corners program::triangle_turned ( double angle ) {

	triangle_corners made;
	const float tints [ 3 ] [ 3 ] = { { 0.92f, 0.30f, 0.22f }, { 0.20f, 0.72f, 0.38f }, { 0.22f, 0.45f, 0.95f } };

	for ( int32_t i = 0; i < 3; i++ ) {

		double turn = angle + stock::tau * i / 3.0 + stock::half_pi;

		made.positions [ i ] [ 0 ] = static_cast < float > ( 0.7 * stock::cos ( turn ) );
		made.positions [ i ] [ 1 ] = static_cast < float > ( 0.7 * stock::sin ( turn ) );
		made.positions [ i ] [ 2 ] = 0.0f;
		made.positions [ i ] [ 3 ] = 1.0f;
		made.colors [ i ] [ 0 ] = tints [ i ] [ 0 ];
		made.colors [ i ] [ 1 ] = tints [ i ] [ 1 ];
		made.colors [ i ] [ 2 ] = tints [ i ] [ 2 ];
		made.colors [ i ] [ 3 ] = 1.0f;

	}

	return made;

}

int32_t program::triangle_save_shaders ( const char* folder ) {

	if ( !folder )
		return 1;

	stock::list < uint32_t > vertex_words;
	stock::list < uint32_t > pixel_words;
	stock::writer vertex_path;
	stock::writer pixel_path;

	triangle_vertex_words ( vertex_words );
	triangle_pixel_words ( pixel_words );
	vertex_path.add ( folder ).add ( "/triangle_vertex.spv" );
	pixel_path.add ( folder ).add ( "/triangle_pixel.spv" );

	bool saved = os::file_save ( stock::text ( vertex_path.get ( ) ), vertex_words.data ( ), vertex_words.count ( ) * 4 ) == os::file_error::NONE;

	saved = saved && os::file_save ( stock::text ( pixel_path.get ( ) ), pixel_words.data ( ), pixel_words.count ( ) * 4 ) == os::file_error::NONE;

	return saved ? 0 : 1;

}

int32_t program::triangle_run ( int32_t frame_limit ) {

	stock::text reason;
	gpu::device_options options;
	gpu::device on = gpu::device_open ( options, reason );

	if ( !gpu::device_valid ( on ) ) {

		stock::writer line;

		line.add ( "no GPU device: " ).add ( reason ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );

		return 1;

	}

	os::window_options shape;

	shape.title = "Lathe triangle";
	shape.width = 960;
	shape.height = 600;
	shape.activate = frame_limit <= 0;
	shape.focusable = frame_limit <= 0;
	shape.behind = frame_limit > 0;

	os::window* shown = os::window_open ( shape );
	os::window_native native = os::window_native_handle ( shown );
	gpu::surface_desc wanted;

	wanted.module = native.module;
	wanted.window = native.handle;
	wanted.mode = gpu::present_mode::MAILBOX;

	gpu::surface screen = gpu::surface_make ( on, wanted );
	stock::list < uint32_t > vertex_words;
	stock::list < uint32_t > pixel_words;

	triangle_vertex_words ( vertex_words );
	triangle_pixel_words ( pixel_words );

	gpu::shader_desc vertex_desc;
	gpu::shader_desc pixel_desc;

	vertex_desc.stage = gpu::shader_stage::VERTEX;
	vertex_desc.words = vertex_words.data ( );
	vertex_desc.word_count = vertex_words.count ( );
	pixel_desc.stage = gpu::shader_stage::PIXEL;
	pixel_desc.words = pixel_words.data ( );
	pixel_desc.word_count = pixel_words.count ( );

	gpu::pipeline_desc drawn;

	drawn.vertex = gpu::shader_make ( on, vertex_desc );
	drawn.pixel = gpu::shader_make ( on, pixel_desc );
	drawn.draw_data_size = TRIANGLE_DRAW_DATA;
	drawn.colors [ 0 ] = gpu::surface_format ( on, screen );
	drawn.color_count = 1;
	drawn.name = "triangle";

	gpu::pipeline triangle = gpu::pipeline_make ( on, drawn );

	if ( screen.value == 0 || triangle.value == 0 ) {

		os::console_write ( "the window or the pipeline could not be made\n", 46 );
		os::window_close ( shown );
		gpu::device_close ( on );

		return 1;

	}

	int64_t began = os::clock_now ( );
	int64_t last_title = began;
	int64_t frames = 0;
	int64_t total = 0;
	int64_t slowest = 0;
	int64_t previous = began;
	bool running = true;

	while ( running ) {

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) )
			if ( got.kind == os::event_kind::CLOSE_REQUESTED || ( got.kind == os::event_kind::KEY_DOWN && got.pressed == os::key::ESCAPE ) )
				running = false;

		if ( !running )
			break;

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			gpu::commands list = gpu::commands_begin ( on );
			gpu::pass_desc pass;
			double seconds = static_cast < double > ( os::clock_now ( ) - began ) / 1e9;
			triangle_corners corners = triangle_turned ( seconds );

			pass.colors [ 0 ].target = gpu::texture_view ( on, image );
			pass.colors [ 0 ].clear.real [ 0 ] = 0.02f;
			pass.colors [ 0 ].clear.real [ 1 ] = 0.025f;
			pass.colors [ 0 ].clear.real [ 2 ] = 0.03f;
			pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
			pass.color_count = 1;
			pass.width = gpu::surface_width ( on, screen );
			pass.height = gpu::surface_height ( on, screen );
			gpu::pass_begin ( list, pass );
			gpu::pipeline_set ( list, triangle );
			gpu::draw_data ( list, &corners, TRIANGLE_DRAW_DATA );
			gpu::draw ( list, 3 );
			gpu::pass_end ( list );
			gpu::commands_submit ( on, list );

		}

		gpu::frame_end ( on );
		frames++;
		total++;

		int64_t now = os::clock_now ( );

		if ( total > 10 && now - previous > slowest )
			slowest = now - previous;

		previous = now;

		if ( frame_limit > 0 && total >= frame_limit )
			running = false;

		if ( now - last_title > 500000000ll ) {

			stock::writer title;

			title.add ( "Lathe triangle  " ).fixed ( static_cast < double > ( now - last_title ) / 1e6 / static_cast < double > ( frames ), 3 ).add ( " ms per frame  " ).add ( gpu::present_mode_name ( gpu::surface_mode ( on, screen ) ) );
			os::window_set_title ( shown, title.get ( ) );
			last_title = now;
			frames = 0;

		}

	}

	if ( frame_limit > 0 ) {

		stock::writer line;

		line.number ( total ).add ( " frames, " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1e6 / static_cast < double > ( total ), 3 ).add ( " ms average, " ).fixed ( static_cast < double > ( slowest ) / 1e6, 3 ).add ( " ms slowest, " ).add ( gpu::present_mode_name ( gpu::surface_mode ( on, screen ) ) ).add ( ", " ).add ( gpu::device_adapter ( on ).name ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );

	}

	gpu::wait_idle ( on );
	gpu::surface_destroy ( on, screen );
	os::window_close ( shown );
	gpu::device_close ( on );

	return 0;

}