#include "graphics/grading/grading.h"
#include "gpu/frames/frames.h"
#include "image/cube/cube.h"
#include "content/packs/mounting/mounting.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

stock::vector3 graphics::grading_white ( float temperature, float tint ) {

	float t = stock::clamp ( temperature, 1700.0f, 25000.0f );
	float one = 1000.0f / t;
	float x = t < 4000.0f ? ( ( -0.2661239f * one - 0.2343589f ) * one + 0.8776956f ) * one + 0.179910f : ( ( -3.0258469f * one + 2.1070379f ) * one + 0.2226347f ) * one + 0.240390f;
	float y = t < 2222.0f ? ( ( -1.1063814f * x - 1.34811020f ) * x + 2.18555832f ) * x - 0.20219683f : t < 4000.0f ? ( ( -0.9549476f * x - 1.37418593f ) * x + 2.09137015f ) * x - 0.16748867f : ( ( 3.0817580f * x - 5.87338670f ) * x + 3.75112997f ) * x - 0.37001483f;

	y += stock::clamp ( tint, -1.0f, 1.0f ) * GRADING_TINT;

	return { x / y, 1.0f, ( 1.0f - x - y ) / y };

}

void graphics::grading_seen ( stock::vector3 white, float* cones ) {

	for ( int32_t i = 0; i < 3; i++ )
		cones [ i ] = grading_cones [ i ] [ 0 ] * white.x + grading_cones [ i ] [ 1 ] * white.y + grading_cones [ i ] [ 2 ] * white.z;

}

bool graphics::grading_white_find ( const float* light, float& temperature, float& tint ) {

	const float back [ 3 ] [ 3 ] = { { 0.9869929f, -0.1470543f, 0.1599627f }, { 0.4323053f, 0.5183603f, 0.0492912f }, { -0.0085287f, 0.0400428f, 0.9684867f } };
	float to [ 3 ] = { };
	float white [ 3 ] = { };

	grading_seen ( grading_white ( GRADING_WHITE, 0.0f ), to );

	for ( int32_t k = 0; k < 3; k++ ) {

		const float* row = grading_lit_cones [ k ];
		float seen = ( row [ 0 ] * light [ 0 ] + row [ 1 ] * light [ 1 ] + row [ 2 ] * light [ 2 ] ) * to [ k ] / ( row [ 0 ] + row [ 1 ] + row [ 2 ] );

		for ( int32_t i = 0; i < 3; i++ )
			white [ i ] += back [ i ] [ k ] * seen;

	}

	float sum = white [ 0 ] + white [ 1 ] + white [ 2 ];
	float x = white [ 0 ] / sum;
	float low = 1700.0f;
	float high = 25000.0f;

	for ( int32_t i = 0; i < 32; i++ ) {

		float middle = ( low + high ) * 0.5f;
		stock::vector3 now = grading_white ( middle, 0.0f );

		if ( now.x / ( now.x + now.y + now.z ) > x )
			low = middle;
		else
			high = middle;

	}

	stock::vector3 found = grading_white ( low, 0.0f );
	float off = ( white [ 1 ] / sum - 1.0f / ( found.x + found.y + found.z ) ) / GRADING_TINT;

	temperature = low;
	tint = stock::clamp ( off, -1.0f, 1.0f );

	return stock::abs ( off ) <= 1.0f && stock::abs ( found.x / ( found.x + found.y + found.z ) - x ) < 0.001f;

}

void graphics::grading_matrix ( const grading_settings& settings, float* out ) {

	const float back [ 3 ] [ 3 ] = { { 2.5380445f, -1.2932769f, -0.0402368f }, { -0.1460041f, 1.1166483f, -0.0223290f }, { -0.0422984f, -0.0716073f, 1.0227527f } };
	float from [ 3 ] = { };
	float to [ 3 ] = { };
	float balanced [ 3 ] [ 3 ] = { };

	grading_seen ( grading_white ( settings.temperature, settings.tint ), from );
	grading_seen ( grading_white ( GRADING_WHITE, 0.0f ), to );

	for ( int32_t k = 0; k < 3; k++ )
		for ( int32_t i = 0; i < 3; i++ )
			for ( int32_t j = 0; j < 3; j++ )
				balanced [ i ] [ j ] += back [ i ] [ k ] * to [ k ] / from [ k ] * grading_lit_cones [ k ] [ j ];

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t j = 0; j < 3; j++ )
			out [ i * 3 + j ] = settings.mix [ i ] [ 0 ] * balanced [ 0 ] [ j ] + settings.mix [ i ] [ 1 ] * balanced [ 1 ] [ j ] + settings.mix [ i ] [ 2 ] * balanced [ 2 ] [ j ];

}

void graphics::grading_rows_write ( const grading_settings& settings, const grading_table* table, float* out ) {

	float matrix [ 9 ] = { };
	bool shown = table && table->strip.value;

	grading_matrix ( settings, matrix );

	for ( int32_t i = 0; i < 3; i++ ) {

		for ( int32_t j = 0; j < 3; j++ )
			out [ i * 4 + j ] = matrix [ i * 3 + j ];

		out [ i * 4 + 3 ] = shown ? table->least [ i ] : 0.0f;
		out [ 12 + i ] = settings.lift [ i ];
		out [ 16 + i ] = 1.0f / stock::max ( settings.gamma [ i ], 0.01f );
		out [ 20 + i ] = settings.gain [ i ];
		out [ 15 + i * 4 ] = shown ? table->scale [ i ] : 1.0f;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		out [ 24 + i ] = stock::clamp ( settings.dark [ i ], 0.0f, 1.0f );
		out [ 28 + i ] = stock::clamp ( settings.bright [ i ], 0.0f, 1.0f );

	}

	out [ 32 ] = stock::clamp ( settings.balance, -1.0f, 1.0f );
	out [ 33 ] = shown ? stock::clamp ( settings.table_share, 0.0f, 1.0f ) : 0.0f;
	out [ 34 ] = shown ? static_cast < float > ( table->size ) : 2.0f;
	out [ 35 ] = 0.0f;

	for ( int32_t i = 0; i < GRADING_HUES; i++ ) {

		const float* hue = settings.hues [ i ];

		out [ 36 + i * 4 ] = stock::clamp ( hue [ 0 ], -180.0f, 180.0f ) / 60.0f;
		out [ 37 + i * 4 ] = stock::clamp ( hue [ 1 ], 0.0f, 4.0f );
		out [ 38 + i * 4 ] = stock::clamp ( hue [ 2 ], 0.0f, 4.0f );
		out [ 39 + i * 4 ] = 0.0f;
		out [ 35 ] = hue [ 0 ] != 0.0f || hue [ 1 ] != 1.0f || hue [ 2 ] != 1.0f ? 1.0f : out [ 35 ];

	}

}

bool graphics::grading_rows_send ( post_drawer& drawer, gpu::commands list, const grading_settings& settings, const grading_table* table, grading_rows& rows ) {

	float wanted [ GRADING_ROWS * 4 ] = { };

	if ( !rows.rows.value ) {

		gpu::texture_desc desc;

		desc.width = GRADING_ROWS;
		desc.height = 1;
		desc.pixels = gpu::format::RGBA32_FLOAT;
		desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
		desc.name = "grading";
		rows.rows = gpu::texture_make ( drawer.on, desc );

		if ( !rows.rows.value )
			return false;

	}

	grading_rows_write ( settings, table, wanted );

	if ( rows.filled && stock::bytes_equal ( wanted, rows.sent, sizeof ( wanted ) ) )
		return true;

	rows.filled = gpu::upload_to_texture ( list, rows.rows, 0, 0, wanted, sizeof ( wanted ) );
	stock::bytes_copy ( rows.sent, wanted, sizeof ( wanted ) );

	return rows.filled;

}

void graphics::grading_rows_drop ( post_drawer& drawer, grading_rows& rows ) {

	gpu::texture_destroy ( drawer.on, rows.rows );
	rows = grading_rows ( );

}

void graphics::grading_table_load ( post_drawer& drawer, gpu::commands list, const stock::text& file, grading_table& table ) {

	tools::mark_scope loading ( table.path.get ( ), tools::mark_group::LOAD );
	stock::list < uint8_t > bytes;
	image::cube_table read;

	if ( !content::mounting_fetch ( file, "a color table", GRADING_TABLE_BYTES_MOST, bytes, table.problem, table.path.get ( ) ) )
		return;

	if ( !image::cube_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read ) ) {

		table.problem = stock::text ( stock::writer ( ).add ( "the color table " ).add ( table.path.get ( ) ).add ( " does not read: " ).add ( read.problem ).get ( ) );

		return;

	}

	gpu::texture_desc desc;
	stock::list < uint16_t > halves;
	int32_t side = read.size;

	desc.width = side * side;
	desc.height = side;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "color table";
	halves.reserve ( side * side * side * 4 );

	for ( int32_t i = 0; i < side * side * side; i++ ) {

		int32_t from = ( i / side % side * side + i / side / side ) * side + i % side;

		for ( int32_t c = 0; c < 3; c++ )
			halves.push ( stock::half_from_float ( read.colors [ from * 3 + c ] ) );

		halves.push ( stock::half_from_float ( 1.0f ) );

	}

	table.strip = gpu::texture_make ( drawer.on, desc );
	table.size = side;

	for ( int32_t c = 0; c < 3; c++ ) {

		table.least [ c ] = read.least [ c ];
		table.scale [ c ] = 1.0f / ( read.most [ c ] - read.least [ c ] );

	}

	if ( table.strip.value && gpu::upload_to_texture ( list, table.strip, 0, 0, halves.data ( ), static_cast < int64_t > ( desc.width ) * 8 ) )
		return;

	gpu::texture_destroy ( drawer.on, table.strip );
	table.strip = gpu::texture ( );
	table.problem = stock::text ( "the color table could not be sent to the graphics card" );

}