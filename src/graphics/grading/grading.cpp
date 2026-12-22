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

	y += stock::clamp ( tint, -1.0f, 1.0f ) * 0.05f;

	return { x / y, 1.0f, ( 1.0f - x - y ) / y };

}

void graphics::grading_matrix ( const grading_settings& settings, float* out ) {

	const float cones [ 3 ] [ 3 ] = { { 0.8951f, 0.2664f, -0.1614f }, { -0.7502f, 1.7135f, 0.0367f }, { 0.0389f, -0.0685f, 1.0296f } };
	const float into [ 3 ] [ 3 ] = { { 0.4227253f, 0.4913453f, 0.0273579f }, { 0.0556998f, 0.9615341f, 0.0231838f }, { 0.0213826f, 0.0876419f, 0.9805081f } };
	const float back [ 3 ] [ 3 ] = { { 2.5380445f, -1.2932769f, -0.0402368f }, { -0.1460041f, 1.1166483f, -0.0223290f }, { -0.0422984f, -0.0716073f, 1.0227527f } };
	stock::vector3 from = grading_white ( settings.temperature, settings.tint );
	stock::vector3 to = grading_white ( GRADING_WHITE, 0.0f );
	float balanced [ 3 ] [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		float share = ( cones [ k ] [ 0 ] * to.x + cones [ k ] [ 1 ] * to.y + cones [ k ] [ 2 ] * to.z ) / ( cones [ k ] [ 0 ] * from.x + cones [ k ] [ 1 ] * from.y + cones [ k ] [ 2 ] * from.z );

		for ( int32_t i = 0; i < 3; i++ )
			for ( int32_t j = 0; j < 3; j++ )
				balanced [ i ] [ j ] += back [ i ] [ k ] * share * into [ k ] [ j ];

	}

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

	if ( content::mounting_load ( file, bytes ) != os::file_error::NONE ) {

		table.problem = stock::text ( stock::writer ( ).add ( "the color table " ).add ( table.path.get ( ) ).add ( " cannot be read" ).get ( ) );

		return;

	}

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