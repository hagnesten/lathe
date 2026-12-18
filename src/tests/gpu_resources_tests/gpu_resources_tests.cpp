#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

uint8_t tests::gpu_pattern ( int64_t at, uint32_t seed ) {

	uint64_t mixed = ( static_cast < uint64_t > ( at ) + seed ) * 0x9E3779B97F4A7C15ull;

	return static_cast < uint8_t > ( mixed >> 56 );

}

gpu::buffer tests::gpu_readback_buffer ( gpu::device on, int64_t size ) {

	gpu::buffer_desc desc;

	desc.size = size;
	desc.uses = GPU_BUFFER_COPY_TARGET;
	desc.memory = gpu::memory_kind::READBACK;
	desc.name = "readback";

	return gpu::buffer_make ( on, desc );

}

void tests::half_floats_convert_exactly ( check& report ) {

	report.same ( stock::half_from_float ( 1.0f ), 0x3C00, "one" );
	report.same ( stock::half_from_float ( -2.0f ), 0xC000, "minus two" );
	report.same ( stock::half_from_float ( 1.5f ), 0x3E00, "one and a half" );
	report.same ( stock::half_from_float ( 65504.0f ), 0x7BFF, "the largest half" );
	report.same ( stock::half_from_float ( 65520.0f ), 0x7C00, "past the largest rounds to infinity" );
	report.same ( stock::half_from_float ( 5.9604645e-8f ), 0x0001, "the smallest subnormal" );
	report.same ( stock::half_from_float ( 2.9802322e-8f ), 0x0000, "half the smallest subnormal ties to zero" );
	report.same ( stock::half_from_float ( 1.0009765625f ), 0x3C01, "one step above one" );
	report.same ( stock::half_from_float ( 1.00048828125f ), 0x3C00, "a tie rounds to even" );
	report.same ( stock::half_from_float ( 1.00146484375f ), 0x3C02, "and the other tie to even" );
	report.expect ( ( stock::half_from_float ( stock::float_nan ) & 0x7C00 ) == 0x7C00 && ( stock::half_from_float ( stock::float_nan ) & 0x3FF ) != 0, "NaN stays NaN" );

	int32_t wrong = 0;

	for ( uint32_t bits = 0; bits < 65536; bits++ ) {

		if ( ( bits & 0x7C00 ) == 0x7C00 && ( bits & 0x3FF ) != 0 )
			continue;

		if ( stock::half_from_float ( stock::half_to_float ( static_cast < uint16_t > ( bits ) ) ) != bits )
			wrong++;

	}

	report.same ( wrong, 0, "every half survives a trip through float" );
	report.same ( stock::small_float_from_float ( 1.0f, 6 ), 15 << 6, "eleven-bit one" );
	report.close ( stock::small_float_to_float ( stock::small_float_from_float ( 0.375f, 5 ), 5 ), 0.375, 0.0, "ten-bit floats round trip" );
	report.same ( stock::small_float_from_float ( -3.0f, 6 ), 0, "unsigned small floats clamp below zero" );

}

void tests::gpu_handles_catch_stale_values ( check& report ) {

	gpu::slots < int32_t > table;
	uint32_t first = table.add ( 10 );
	uint32_t second = table.add ( 20 );

	report.expect ( first != 0 && second != 0 && first != second, "handles are never zero and never equal" );
	report.expect ( table.find ( first ) && *table.find ( first ) == 10, "a handle finds its record" );
	report.expect ( table.remove ( first ) && !table.find ( first ), "a removed handle finds nothing" );

	uint32_t third = table.add ( 30 );

	report.expect ( ( third & HANDLES_INDEX_MASK ) == ( first & HANDLES_INDEX_MASK ) && third != first, "a reused slot gets a new generation" );
	report.expect ( !table.find ( first ) && *table.find ( third ) == 30, "so the stale handle still finds nothing" );
	report.expect ( !table.find ( 0 ) && !table.find ( 0xFFFFFFFFu ), "zero and garbage find nothing" );
	report.expect ( !table.remove ( first ), "removing twice does nothing" );
	report.same ( table.live, 2, "two records are alive" );

	int32_t seen = 0;

	table.each ( [ & ] ( uint32_t, int32_t& value ) { seen += value; } );
	report.same ( seen, 50, "each visits only the live records" );

}

void tests::gpu_formats_know_their_sizes_and_encode_known_values ( check& report ) {

	uint8_t bytes [ 16 ] = { };
	gpu::clear_value color;

	report.same ( gpu::format_about ( gpu::format::RGBA16_FLOAT ).block_bytes, 8, "four halves are eight bytes" );
	report.same ( gpu::format_row_bytes ( gpu::format::BC1_UNORM, 5 ), 16, "five pixels of BC1 are two blocks" );
	report.same ( gpu::format_area_bytes ( gpu::format::BC7_UNORM, 8, 9 ), 96, "an eight by nine BC7 area is six blocks" );
	report.same ( gpu::format_area_bytes ( gpu::format::ASTC_6X6_UNORM, 12, 12 ), 64, "ASTC 6x6 blocks" );
	report.expect ( gpu::format_srgb_pair ( gpu::format::RGBA8_UNORM ) == gpu::format::RGBA8_SRGB && gpu::format_srgb_pair ( gpu::format::R32_FLOAT ) == gpu::format::R32_FLOAT, "sRGB pairs" );
	report.expect ( gpu::format_is_depth ( gpu::format::D24_UNORM_S8_UINT ) && gpu::format_about ( gpu::format::D24_UNORM_S8_UINT ).stencil, "depth and stencil" );

	int32_t named = 0;

	for ( int32_t i = 1; i < static_cast < int32_t > ( gpu::format::COUNT ); i++ )
		named += gpu::format_name ( static_cast < gpu::format > ( i ) ) [ 0 ] != 0 && gpu::format_about ( static_cast < gpu::format > ( i ) ).block_bytes > 0 ? 1 : 0;

	report.same ( named, static_cast < int32_t > ( gpu::format::COUNT ) - 1, "every format has a name and a size" );
	color.real [ 0 ] = 0.2f;
	color.real [ 1 ] = 0.4f;
	color.real [ 2 ] = 0.6f;
	color.real [ 3 ] = 1.0f;
	gpu::format_encode ( gpu::format::RGBA8_UNORM, color, bytes );
	report.expect ( bytes [ 0 ] == 51 && bytes [ 1 ] == 102 && bytes [ 2 ] == 153 && bytes [ 3 ] == 255, "unorm bytes" );
	gpu::format_encode ( gpu::format::BGRA8_UNORM, color, bytes );
	report.expect ( bytes [ 0 ] == 153 && bytes [ 1 ] == 102 && bytes [ 2 ] == 51 && bytes [ 3 ] == 255, "blue first" );
	color.real [ 0 ] = 0.5f;
	gpu::format_encode ( gpu::format::RGBA8_SRGB, color, bytes );
	report.same ( bytes [ 0 ], 188, "half linear is 188 in sRGB" );
	color.real [ 0 ] = 1.5f;
	gpu::format_encode ( gpu::format::R16_FLOAT, color, bytes );
	report.expect ( bytes [ 0 ] == 0x00 && bytes [ 1 ] == 0x3E, "a half float" );
	color.real [ 0 ] = 1.0f;
	color.real [ 1 ] = 0.5f;
	color.real [ 2 ] = 0.25f;
	gpu::format_encode ( gpu::format::RGB9E5_FLOAT, color, bytes );

	uint32_t shared = static_cast < uint32_t > ( bytes [ 0 ] ) | static_cast < uint32_t > ( bytes [ 1 ] ) << 8 | static_cast < uint32_t > ( bytes [ 2 ] ) << 16 | static_cast < uint32_t > ( bytes [ 3 ] ) << 24;

	report.same ( shared, ( 256u ) | ( 128u << 9 ) | ( 64u << 18 ) | ( 16u << 27 ), "a shared exponent" );
	color.real [ 0 ] = 1.0f;
	color.real [ 3 ] = 1.0f;
	gpu::format_encode ( gpu::format::RGB10A2_UNORM, color, bytes );
	report.same ( bytes [ 3 ] >> 6, 3, "two-bit alpha" );

}

void tests::gpu_buffers_round_trip_through_upload_and_readback ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_buffers_round_trip_through_upload_and_readback", report, session ) )
		return;

	gpu::device on = session.device;
	int64_t size = 3 * 1024 * 1024 + 20;
	gpu::buffer_desc desc;
	stock::list < uint8_t > data;
	stock::list < uint8_t > back;

	desc.size = size;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_COPY_TARGET;
	desc.name = "round trip";
	data.resize ( static_cast < int32_t > ( size ) );
	back.resize ( static_cast < int32_t > ( size ) );

	for ( int32_t i = 0; i < data.count ( ); i++ )
		data [ i ] = gpu_pattern ( i, 7 );

	gpu::buffer kept = gpu::buffer_make ( on, desc );
	gpu::buffer second = gpu::buffer_make ( on, desc );
	gpu::buffer readback = gpu_readback_buffer ( on, size );

	report.expect ( kept.value != 0 && second.value != 0 && readback.value != 0, "buffers are made" );
	report.expect ( gpu::buffer_mapped ( on, readback ) != nullptr && gpu::buffer_mapped ( on, kept ) == nullptr, "only host buffers are mapped" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	report.expect ( gpu::upload_to_buffer ( list, kept, 0, data.data ( ), size ), "an upload is recorded" );
	report.expect ( gpu::copy_buffer ( list, kept, 0, second, 0, size ), "a copy on the GPU" );
	report.expect ( gpu::fill_buffer ( list, second, 1024, 4096, 0xA5A5A5A5u ), "a fill" );
	report.expect ( gpu::copy_buffer ( list, second, 0, readback, 0, size ), "a copy back" );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );
	report.expect ( gpu::read ( on, readback, ticket, 0, back.data ( ), size, true ), "the bytes are read once the GPU is done" );

	int32_t wrong = 0;

	for ( int32_t i = 0; i < back.count ( ); i++ )
		if ( back [ i ] != ( i >= 1024 && i < 1024 + 4096 ? 0xA5 : data [ i ] ) )
			wrong++;

	report.same ( wrong, 0, "every byte made the trip, and the fill landed where it was put" );
	gpu::buffer_destroy ( on, kept );
	gpu::buffer_destroy ( on, second );
	gpu::buffer_destroy ( on, readback );
	gpu_end ( session );

}

void tests::gpu_textures_round_trip_every_mip_and_layer ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_textures_round_trip_every_mip_and_layer", report, session ) )
		return;

	gpu::device on = session.device;
	gpu::texture_desc arrays;
	gpu::texture_desc cube;

	arrays.kind = gpu::texture_kind::FLAT_ARRAY;
	arrays.width = 64;
	arrays.height = 40;
	arrays.mips = 4;
	arrays.layers = 3;
	arrays.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
	arrays.name = "array";
	cube = arrays;
	cube.kind = gpu::texture_kind::CUBE;
	cube.width = 16;
	cube.height = 16;
	cube.mips = 2;
	cube.layers = 6;
	cube.name = "cube";

	gpu::texture made [ 2 ] = { gpu::texture_make ( on, arrays ), gpu::texture_make ( on, cube ) };
	const gpu::texture_desc* descs [ 2 ] = { &arrays, &cube };
	gpu::buffer readback = gpu_readback_buffer ( on, 1 << 20 );
	stock::list < int64_t > offsets;
	int64_t at = 0;

	report.expect ( made [ 0 ].value != 0 && made [ 1 ].value != 0, "an array texture with mips and a cube are made" );
	report.expect ( gpu::texture_view ( on, made [ 1 ] ).value != 0, "each has a whole view" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	for ( int32_t t = 0; t < 2; t++ ) {

		for ( int32_t mip = 0; mip < descs [ t ]->mips; mip++ ) {

			for ( int32_t layer = 0; layer < descs [ t ]->layers; layer++ ) {

				int32_t width = gpu::texture_mip_size ( descs [ t ]->width, mip );
				int32_t height = gpu::texture_mip_size ( descs [ t ]->height, mip );
				stock::list < uint8_t > pixels;

				pixels.resize ( width * height * 4 );

				for ( int32_t i = 0; i < pixels.count ( ); i++ )
					pixels [ i ] = gpu_pattern ( i, static_cast < uint32_t > ( t * 1000 + mip * 100 + layer ) );

				gpu::upload_to_texture ( list, made [ t ], mip, layer, pixels.data ( ), 0 );

				gpu::texture_copy region;

				region.buffer_offset = at;
				region.mip = mip;
				region.first_layer = layer;
				region.width = width;
				region.height = height;
				offsets.push ( at );
				gpu::copy_to_buffer ( list, made [ t ], readback, region );
				at += ( width * height * 4 + 15 ) & ~15;

			}

		}

	}

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );

	int32_t wrong = 0;
	int32_t place = 0;
	stock::list < uint8_t > back;

	back.resize ( static_cast < int32_t > ( at ) );
	report.expect ( gpu::read ( on, readback, ticket, 0, back.data ( ), at, true ), "the copies are read back" );

	for ( int32_t t = 0; t < 2; t++ ) {

		for ( int32_t mip = 0; mip < descs [ t ]->mips; mip++ ) {

			for ( int32_t layer = 0; layer < descs [ t ]->layers; layer++ ) {

				int32_t count = gpu::texture_mip_size ( descs [ t ]->width, mip ) * gpu::texture_mip_size ( descs [ t ]->height, mip ) * 4;
				int64_t from = offsets [ place++ ];

				for ( int32_t i = 0; i < count; i++ )
					if ( back [ static_cast < int32_t > ( from + i ) ] != gpu_pattern ( i, static_cast < uint32_t > ( t * 1000 + mip * 100 + layer ) ) )
						wrong++;

			}

		}

	}

	report.same ( wrong, 0, "every mip of every layer and every cube face holds what was uploaded" );
	gpu::texture_destroy ( on, made [ 0 ] );
	gpu::texture_destroy ( on, made [ 1 ] );
	gpu::buffer_destroy ( on, readback );
	gpu_end ( session );

}

void tests::gpu_every_color_format_clears_and_reads_back ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_every_color_format_clears_and_reads_back", report, session ) )
		return;

	gpu::device on = session.device;
	gpu::buffer readback = gpu_readback_buffer ( on, 1 << 16 );
	gpu::clear_value value;

	value.real [ 0 ] = 0.2f;
	value.real [ 1 ] = 0.4f;
	value.real [ 2 ] = 0.6f;
	value.real [ 3 ] = 1.0f;
	value.natural [ 0 ] = 7;
	value.natural [ 1 ] = 200;
	value.natural [ 2 ] = 3;
	value.natural [ 3 ] = 1;
	value.whole [ 0 ] = -7;
	value.whole [ 1 ] = 100;
	value.whole [ 2 ] = -3;
	value.whole [ 3 ] = 1;

	gpu::clear_value signed_value = value;

	signed_value.real [ 0 ] = -0.6f;

	gpu::clear_value float_value = value;

	float_value.real [ 0 ] = 0.25f;
	float_value.real [ 1 ] = -2.0f;
	float_value.real [ 2 ] = 1.5f;
	float_value.real [ 3 ] = 1.0f;

	gpu::clear_value small_float = value;

	small_float.real [ 0 ] = 0.25f;
	small_float.real [ 1 ] = 2.0f;
	small_float.real [ 2 ] = 1.5f;

	int32_t wrong = 0;
	int32_t usable = 0;
	stock::writer wrong_names;

	for ( int32_t f = 1; f < static_cast < int32_t > ( gpu::format::COUNT ); f++ ) {

		gpu::format which = static_cast < gpu::format > ( f );
		const gpu::format_facts& facts = gpu::format_about ( which );

		if ( facts.depth || gpu::format_compressed ( which ) || !gpu::format_usable ( on, which, GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET ) )
			continue;

		usable++;

		gpu::texture_desc desc;

		desc.pixels = which;
		desc.width = 4;
		desc.height = 4;
		desc.uses = GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;

		gpu::texture made = gpu::texture_make ( on, desc );
		const gpu::clear_value& used = facts.number == gpu::format_number::SNORM ? signed_value : facts.number == gpu::format_number::FLOAT ? float_value : facts.number == gpu::format_number::UFLOAT ? small_float : value;

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::texture_copy region;

		region.width = 4;
		region.height = 4;
		gpu::clear_texture ( list, made, used );
		gpu::copy_to_buffer ( list, made, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );

		uint8_t got [ 256 ] = { };
		uint8_t wanted [ 16 ] = { };

		gpu::read ( on, readback, ticket, 0, got, facts.block_bytes * 16, true );
		gpu::format_encode ( which, used, wanted );

		bool same = true;

		for ( int32_t p = 0; p < 16; p++ ) {

			for ( int32_t b = 0; b < facts.block_bytes; b++ ) {

				int32_t difference = static_cast < int32_t > ( got [ p * facts.block_bytes + b ] ) - wanted [ b ];
				bool loose = ( facts.number == gpu::format_number::UNORM || facts.number == gpu::format_number::SNORM || facts.number == gpu::format_number::SRGB ) && facts.channel_bits == 8 && facts.packing == gpu::format_packing::CHANNELS;

				if ( difference != 0 && !( loose && ( difference == 1 || difference == -1 ) ) )
					same = false;

			}

		}

		if ( !same ) {

			wrong++;
			wrong_names.add ( " " ).add ( facts.name );

		}

		gpu::texture_destroy ( on, made );

	}

	stock::writer line;

	line.add ( "every usable color format clears to the encoded value; wrong:" ).add ( wrong_names.get ( ) );
	report.expect ( usable > 30, "most color formats are usable" );
	report.same ( wrong, 0, line.get ( ) );
	gpu::buffer_destroy ( on, readback );
	gpu_end ( session );

}

void tests::gpu_depth_formats_clear_and_read_back ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_depth_formats_clear_and_read_back", report, session ) )
		return;

	gpu::device on = session.device;
	gpu::buffer readback = gpu_readback_buffer ( on, 4096 );
	gpu::format depths [ 4 ] = { gpu::format::D16_UNORM, gpu::format::D32_FLOAT, gpu::format::D24_UNORM_S8_UINT, gpu::format::D32_FLOAT_S8_UINT };
	int32_t tried = 0;

	for ( gpu::format which : depths ) {

		if ( !gpu::format_usable ( on, which, GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET ) )
			continue;

		tried++;

		gpu::texture_desc desc;
		gpu::clear_value value;

		desc.pixels = which;
		desc.width = 4;
		desc.height = 4;
		desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
		value.depth = 0.25f;
		value.stencil = 0x5A;

		gpu::texture made = gpu::texture_make ( on, desc );

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::texture_copy region;

		region.width = 4;
		region.height = 4;
		region.part = gpu::texture_part::DEPTH;
		gpu::clear_texture ( list, made, value );
		gpu::copy_to_buffer ( list, made, readback, region );

		bool stencil = gpu::format_about ( which ).stencil;

		if ( stencil ) {

			region.part = gpu::texture_part::STENCIL;
			region.buffer_offset = 1024;
			gpu::copy_to_buffer ( list, made, readback, region );

		}

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );

		uint8_t got [ 2048 ] = { };
		uint8_t wanted [ 4 ] = { };
		int32_t size = which == gpu::format::D16_UNORM ? 2 : 4;

		gpu::read ( on, readback, ticket, 0, got, 2048, true );
		gpu::format_encode_depth ( which, 0.25f, wanted );

		bool same = true;

		for ( int32_t p = 0; p < 16; p++ )
			for ( int32_t b = 0; b < ( which == gpu::format::D24_UNORM_S8_UINT ? 3 : size ); b++ )
				same = same && got [ p * size + b ] == wanted [ b ];

		stock::writer line;

		line.add ( gpu::format_name ( which ) ).add ( " clears its depth" );
		report.expect ( same, line.get ( ) );

		if ( stencil ) {

			bool stencils = true;

			for ( int32_t p = 0; p < 16; p++ )
				stencils = stencils && got [ 1024 + p ] == 0x5A;

			stock::writer second;

			second.add ( gpu::format_name ( which ) ).add ( " clears its stencil" );
			report.expect ( stencils, second.get ( ) );

		}

		gpu::texture_destroy ( on, made );

	}

	report.expect ( tried >= 2, "at least two depth formats are usable" );
	gpu::buffer_destroy ( on, readback );
	gpu_end ( session );

}

void tests::gpu_destroyed_objects_wait_for_the_gpu ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_destroyed_objects_wait_for_the_gpu", report, session ) )
		return;

	gpu::device on = session.device;
	int32_t before = gpu::objects_alive ( on );
	int64_t memory_before = gpu::memory_used ( on ).bytes [ 0 ];
	gpu::buffer_desc desc;
	gpu::texture_desc picture;

	desc.size = 8 << 20;
	desc.uses = GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_COPY_TARGET;
	picture.width = 256;
	picture.height = 256;
	picture.mips = 9;

	gpu::buffer big = gpu::buffer_make ( on, desc );
	gpu::texture image = gpu::texture_make ( on, picture );
	gpu::sampler_desc smooth;
	gpu::sampler blend = gpu::sampler_make ( on, smooth );
	gpu::view_desc top;

	top.of = image;
	top.first_mip = 1;
	top.mips = 2;

	gpu::view part = gpu::view_make ( on, top );

	report.same ( gpu::objects_alive ( on ) - before, 4, "a buffer, a texture, a sampler and a view are alive" );
	report.expect ( gpu::memory_used ( on ).bytes [ 0 ] - memory_before >= ( 8 << 20 ) + 256 * 256 * 4, "and use GPU memory" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	gpu::fill_buffer ( list, big, 0, 8 << 20, 7 );
	gpu::buffer_destroy ( on, big );
	gpu::view_destroy ( on, part );
	gpu::texture_destroy ( on, image );
	gpu::sampler_destroy ( on, blend );
	report.expect ( !gpu::buffer_about ( on, big ) && !gpu::texture_about ( on, image ), "destroyed handles find nothing at once" );
	report.expect ( !gpu::fill_buffer ( list, big, 0, 4, 0 ), "and cannot be used" );
	gpu::commands_submit ( on, list );
	gpu::frame_end ( on );
	report.same ( gpu::objects_alive ( on ), before, "nothing is counted alive" );

	for ( int32_t i = 0; i < GPU_FRAMES_IN_FLIGHT + 1; i++ ) {

		gpu::frame_begin ( on );
		gpu::frame_end ( on );

	}

	gpu::wait_idle ( on );
	report.expect ( gpu::memory_used ( on ).bytes [ 0 ] <= memory_before, "once the GPU is past their frame, their memory is back" );
	gpu_end ( session );

}

void tests::gpu_bad_resources_and_copies_are_refused ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_bad_resources_and_copies_are_refused", report, session ) )
		return;

	gpu::device on = session.device;
	gpu::texture_desc desc;
	gpu::buffer_desc small;
	stock::text why;

	desc.width = 0;
	report.expect ( gpu::texture_make ( on, desc ).value == 0, "a texture without a size" );
	desc.width = 16;
	desc.height = 16;
	desc.mips = 6;
	report.expect ( gpu::texture_make ( on, desc ).value == 0, "too many mips" );
	desc.mips = 1;
	desc.kind = gpu::texture_kind::CUBE;
	report.expect ( !gpu::texture_desc_valid ( desc, why ) && !why.empty ( ), "a cube with one layer, and the reason is given" );
	desc.kind = gpu::texture_kind::FLAT;
	desc.pixels = gpu::format::BC1_UNORM;
	desc.uses = GPU_TEXTURE_COLOR_TARGET;
	report.expect ( gpu::texture_make ( on, desc ).value == 0, "a compressed color target" );
	small.size = 0;
	report.expect ( gpu::buffer_make ( on, small ).value == 0, "an empty buffer" );
	small.size = 256;

	gpu::buffer one = gpu::buffer_make ( on, small );

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	report.expect ( !gpu::copy_buffer ( list, one, 0, one, 64, 128 ), "a copy onto itself that overlaps" );
	report.expect ( !gpu::copy_buffer ( list, one, 200, one, 0, 100 ), "a copy past the end" );
	report.expect ( !gpu::fill_buffer ( list, one, 2, 8, 0 ), "an unaligned fill" );
	report.expect ( gpu::copy_buffer ( list, one, 0, one, 128, 128 ), "but a copy between halves is fine" );
	gpu::commands_submit ( on, list );
	report.expect ( !gpu::fill_buffer ( list, one, 0, 4, 0 ), "a submitted list takes no more commands" );
	report.same ( gpu::commands_submit ( on, list ), 0, "and cannot be submitted twice" );
	gpu::frame_end ( on );
	report.expect ( gpu::commands_begin ( on ).value == 0, "no list is begun outside a frame" );
	gpu::buffer_destroy ( on, one );
	gpu_end ( session );

}

void tests::gpu_resources_tests ( suite& into ) {

	into.add ( "half_floats_convert_exactly", half_floats_convert_exactly );
	into.add ( "gpu_handles_catch_stale_values", gpu_handles_catch_stale_values );
	into.add ( "gpu_formats_know_their_sizes_and_encode_known_values", gpu_formats_know_their_sizes_and_encode_known_values );
	into.add ( "gpu_buffers_round_trip_through_upload_and_readback", gpu_buffers_round_trip_through_upload_and_readback );
	into.add ( "gpu_textures_round_trip_every_mip_and_layer", gpu_textures_round_trip_every_mip_and_layer );
	into.add ( "gpu_every_color_format_clears_and_reads_back", gpu_every_color_format_clears_and_reads_back );
	into.add ( "gpu_depth_formats_clear_and_read_back", gpu_depth_formats_clear_and_read_back );
	into.add ( "gpu_destroyed_objects_wait_for_the_gpu", gpu_destroyed_objects_wait_for_the_gpu );
	into.add ( "gpu_bad_resources_and_copies_are_refused", gpu_bad_resources_and_copies_are_refused );

}