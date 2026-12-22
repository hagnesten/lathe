#include "tests/block_packing_tests/block_packing_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "image/blocks/bright/bright.h"
#include "image/blocks/halves/halves.h"
#include "image/blocks/pairs/pairs.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::block_packing_read_source =
	"[pass] texture2d packed;\n"
	"[pass] image2d < rgba32f > plain;\n"
	"\n"
	"compute ( 8, 8, 1 ) void run ( uint3 thread : thread_id ) {\n"
	"\tstore ( plain, int2 ( thread.xy ), load ( packed, int2 ( thread.xy ), 0 ) );\n"
	"}\n";

image::surface_kind tests::block_packing_surface ( image::block_kind kind ) {

	switch ( kind ) {

		case image::block_kind::COLOR_ALPHA: return image::surface_kind::BC3;
		case image::block_kind::ONE: return image::surface_kind::BC4;
		case image::block_kind::TWO: return image::surface_kind::BC5;
		case image::block_kind::BRIGHT: return image::surface_kind::BC6;
		case image::block_kind::BRIGHT_BELOW: return image::surface_kind::BC6_SIGNED;
		case image::block_kind::FINE: return image::surface_kind::BC7;
		case image::block_kind::HALVES: return image::surface_kind::ETC;
		case image::block_kind::HALVES_ALPHA: return image::surface_kind::ETC_ALPHA;
		case image::block_kind::SQUARES: return image::surface_kind::ASTC;
		default: return image::surface_kind::BC1;

	}

}

bool tests::block_packing_shown ( const uint8_t* from, int64_t size, image::block_kind kind, int32_t width, int32_t height, image::picture& into ) {

	image::surface_form form;
	image::picture read;
	bool light = image::packing_is_bright ( kind );

	form.kind = block_packing_surface ( kind );

	if ( image::surface_read ( from, size, form, width, height, read ) != image::status::OK || !into.create ( width, height, light ? image::layout::RGBA32F : image::layout::RGBA8 ) )
		return false;

	for ( int32_t i = 0; i < width * height; i++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			bool there = c < read.channels ( );

			if ( light )
				image::store_float ( into.pixels + ( i * 4 + c ) * 4, there ? image::load_float ( read.pixels + ( i * read.channels ( ) + c ) * 4 ) : 1.0f );
			else
				into.pixels [ i * 4 + c ] = there ? read.pixels [ i * read.channels ( ) + c ] : 255;

		}

	}

	return true;

}

void tests::block_packing_scene ( image::picture& into, bool clear ) {

	stock::random_state random = stock::random_seeded ( 7 );

	into.create ( 128, 128, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 128; y++ ) {

		for ( int32_t x = 0; x < 128; x++ ) {

			uint8_t* pixel = into.row ( y ) + x * 4;
			bool leaf = ( x - 40 ) * ( x - 40 ) + ( y - 60 ) * ( y - 60 ) < 900;
			float wave = stock::sin ( static_cast < float > ( x ) * 0.21f ) * stock::sin ( static_cast < float > ( y ) * 0.17f ) * 30.0f;
			int32_t grain = stock::random_range ( random, -4, 4 );

			pixel [ 0 ] = static_cast < uint8_t > ( leaf ? 60 + y / 4 + grain : 90 + x + grain );
			pixel [ 1 ] = static_cast < uint8_t > ( leaf ? 140 + x / 2 + grain : static_cast < int32_t > ( 120.0f + wave ) + grain );
			pixel [ 2 ] = static_cast < uint8_t > ( leaf ? 40 + grain : 200 - y / 2 + grain );
			pixel [ 3 ] = static_cast < uint8_t > ( clear ? stock::clamp ( ( x + y ) * 2 - 100, 0, 255 ) : 255 );

		}

	}

}

double tests::block_packing_apart ( const image::picture& a, const image::picture& b, int32_t channels ) {

	double sum = 0.0;

	for ( int32_t y = 0; y < a.height; y++ ) {

		for ( int32_t x = 0; x < a.width; x++ ) {

			for ( int32_t c = 0; c < channels; c++ ) {

				double away = a.row ( y ) [ x * 4 + c ] - b.row ( y ) [ x * 4 + c ];

				sum += away * away;

			}

		}

	}

	return sum / ( static_cast < double > ( a.width ) * a.height * channels );

}

double tests::block_packing_packed_apart ( const image::picture& from, image::block_kind kind, image::effort care, int32_t channels ) {

	stock::list < uint8_t > packed;
	image::picture back;

	if ( !image::packing_pack ( from, kind, care, packed ) || !block_packing_shown ( packed.data ( ), packed.count ( ), kind, from.width, from.height, back ) )
		return 65025.0;

	return block_packing_apart ( from, back, channels );

}

void tests::block_packing_random ( image::block_kind kind, stock::list < uint8_t >& out ) {

	stock::random_state random = stock::random_seeded ( 11 );

	out.resize ( static_cast < int32_t > ( image::packing_bytes ( kind, BLOCK_PACKING_SIDE, BLOCK_PACKING_SIDE ) ) );

	for ( uint8_t& each : out )
		each = static_cast < uint8_t > ( stock::random_next ( random ) >> 24 );

	for ( int32_t i = 0; i < out.count ( ) / 16; i++ ) {

		uint8_t& first = out [ i * 16 ];

		if ( kind == image::block_kind::FINE ) {

			int32_t mode = i % 8;

			first = static_cast < uint8_t > ( ( first & ~( ( 2 << mode ) - 1 ) ) | 1 << mode );

		} else if ( image::packing_is_bright ( kind ) ) {

			const image::bright_shape& shape = image::bright_shapes [ i % BRIGHT_MOST ];

			first = static_cast < uint8_t > ( ( first & ~( ( 1 << shape.tag_bits ) - 1 ) ) | shape.tag );

		}

	}

}

void tests::block_packing_flat_colors_stay ( check& report ) {

	stock::random_state random = stock::random_seeded ( 3 );
	int32_t worst_fine = 0;
	int32_t worst_color = 0;
	int32_t worst_one = 0;

	for ( int32_t turn = 0; turn < 300; turn++ ) {

		uint8_t rgba [ 64 ];
		uint8_t out [ 16 ];
		uint16_t back [ 64 ];
		const uint8_t color [ 4 ] = { static_cast < uint8_t > ( stock::random_below ( random, 256 ) ), static_cast < uint8_t > ( stock::random_below ( random, 256 ) ), static_cast < uint8_t > ( stock::random_below ( random, 256 ) ), 255 };

		for ( int32_t i = 0; i < 64; i++ )
			rgba [ i ] = color [ i % 4 ];

		image::modes_encode ( rgba, image::effort::GOOD, out );
		image::packing_unblock ( out, image::block_kind::FINE, back );

		for ( int32_t i = 0; i < 64; i++ )
			worst_fine = stock::max ( worst_fine, stock::abs ( back [ i ] - rgba [ i ] ) );

		image::pairs_color_encode ( rgba, false, out );
		image::packing_unblock ( out, image::block_kind::COLOR, back );

		for ( int32_t i = 0; i < 64; i++ )
			worst_color = stock::max ( worst_color, stock::abs ( back [ i ] - rgba [ i ] ) );

		image::pairs_single_encode ( rgba, 4, out );
		image::packing_unblock ( out, image::block_kind::ONE, back );
		worst_one = stock::max ( worst_one, stock::abs ( back [ 0 ] - rgba [ 0 ] ) );

	}

	report.same ( worst_one, 0, "one channel of one value is exact" );
	report.expect ( worst_fine <= 1, stock::writer ( ).add ( "300 flat colors in fine blocks are off by at most " ).number ( worst_fine ).take ( ).get ( ) );
	report.expect ( worst_color <= 2, stock::writer ( ).add ( "and in the smallest color blocks by at most " ).number ( worst_color ).add ( ", where the nearest stored color is up to 4 off" ).take ( ).get ( ) );

}

void tests::block_packing_more_care_is_never_worse ( check& report ) {

	image::picture solid;
	image::picture clear;

	block_packing_scene ( solid, false );
	block_packing_scene ( clear, true );

	double small = block_packing_packed_apart ( solid, image::block_kind::COLOR, image::effort::GOOD, 3 );
	double fine [ 3 ];
	double through [ 3 ];

	for ( int32_t e = 0; e < 3; e++ ) {

		fine [ e ] = block_packing_packed_apart ( solid, image::block_kind::FINE, static_cast < image::effort > ( e ), 4 );
		through [ e ] = block_packing_packed_apart ( clear, image::block_kind::FINE, static_cast < image::effort > ( e ), 4 );

	}

	double paired = block_packing_packed_apart ( clear, image::block_kind::COLOR_ALPHA, image::effort::GOOD, 4 );

	report.expect ( fine [ 1 ] <= fine [ 0 ] && fine [ 2 ] <= fine [ 1 ] && fine [ 0 ] < small, stock::writer ( ).add ( "squared errors of fine blocks fall with care: " ).fixed ( fine [ 0 ], 2 ).add ( ", " ).fixed ( fine [ 1 ], 2 ).add ( ", " ).fixed ( fine [ 2 ], 2 ).add ( ", under the smallest blocks' " ).fixed ( small, 2 ).take ( ).get ( ) );
	report.expect ( through [ 1 ] <= through [ 0 ] && through [ 2 ] <= through [ 1 ] && through [ 1 ] < paired, stock::writer ( ).add ( "and with a see-through slope: " ).fixed ( through [ 0 ], 2 ).add ( ", " ).fixed ( through [ 1 ], 2 ).add ( ", " ).fixed ( through [ 2 ], 2 ).add ( ", under paired blocks' " ).fixed ( paired, 2 ).take ( ).get ( ) );
	report.expect ( fine [ 1 ] < 6.5, "the middle care keeps 40 decibels, an error of 6.5" );

}

void tests::block_packing_keep_bright_light ( check& report ) {

	image::picture light;
	image::picture back;
	stock::list < uint8_t > packed;
	float worst = 0.0f;

	light.create ( 64, 64, image::layout::RGBA32F );

	for ( int32_t y = 0; y < 64; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			float strength = stock::exp2 ( static_cast < float > ( x ) * 0.25f - 4.0f );
			const float pixel [ 4 ] = { strength, strength * ( 0.5f + static_cast < float > ( y ) / 128.0f ), strength * 0.25f, 1.0f };

			stock::bytes_copy ( light.row ( y ) + x * 16, pixel, 16 );

		}

	}

	report.expect ( image::packing_pack ( light, image::block_kind::BRIGHT, image::effort::GOOD, packed ) && packed.count ( ) == 4096 && block_packing_shown ( packed.data ( ), packed.count ( ), image::block_kind::BRIGHT, 64, 64, back ), "a picture of 16 stops packs to a byte a pixel" );

	for ( int32_t i = 0; i < 64 * 64 && !back.empty ( ); i++ ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			float was = image::load_float ( light.pixels + i * 16 + c * 4 );

			worst = stock::max ( worst, stock::abs ( image::load_float ( back.pixels + i * 16 + c * 4 ) - was ) / was );

		}

	}

	report.expect ( worst < 0.05f, stock::writer ( ).add ( "from a sixteenth to 3500 no channel is off by more than a share of " ).fixed ( worst, 4 ).take ( ).get ( ) );

}

void tests::block_packing_cut_edges_stay_clear ( check& report ) {

	image::picture leaf;
	image::picture back;
	stock::list < uint8_t > packed;
	int32_t wrong = 0;

	leaf.create ( 30, 30, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 900; i++ ) {

		bool inside = ( i % 30 - 15 ) * ( i % 30 - 15 ) + ( i / 30 - 15 ) * ( i / 30 - 15 ) < 121;
		const uint8_t pixel [ 4 ] = { static_cast < uint8_t > ( 60 + i % 30 ), 180, 40, static_cast < uint8_t > ( inside ? 255 : 0 ) };

		stock::bytes_copy ( leaf.pixels + i * 4, pixel, 4 );

	}

	report.expect ( image::packing_pack ( leaf, image::block_kind::COLOR_CUT, image::effort::GOOD, packed ) && packed.count ( ) == 512 && block_packing_shown ( packed.data ( ), packed.count ( ), image::block_kind::COLOR_CUT, 30, 30, back ), "a picture 30 across takes 8 blocks a row" );

	for ( int32_t i = 0; i < 900 && !back.empty ( ); i++ )
		wrong += back.pixels [ i * 4 + 3 ] != leaf.pixels [ i * 4 + 3 ];

	report.same ( wrong, 0, "every clear pixel stays clear and every solid one solid" );

}

void tests::block_packing_halves_write_what_they_measured ( check& report ) {

	stock::random_state random = stock::random_seeded ( 19 );
	int32_t wrong = 0;
	int32_t kept [ 3 ] = { };

	for ( int32_t turn = 0; turn < 800; turn++ ) {

		uint8_t rgba [ 64 ];
		uint8_t ends [ 2 ] [ 3 ];
		uint16_t back [ 64 ];

		for ( uint8_t* end : ends )
			for ( int32_t c = 0; c < 3; c++ )
				end [ c ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		for ( int32_t i = 0; i < 64; i++ ) {

			int32_t share = turn % 4 == 0 ? static_cast < int32_t > ( stock::random_below ( random, 2 ) ) * 6 : i / 4 % 4 + i / 16;

			rgba [ i ] = static_cast < uint8_t > ( i % 4 == 3 ? 255 : turn % 4 == 2 ? stock::random_below ( random, 256 ) : static_cast < uint32_t > ( ( ends [ 0 ] [ i % 4 ] * ( 6 - share ) + ends [ 1 ] [ i % 4 ] * share ) / 6 ) );

		}

		for ( int32_t i = 0; turn % 4 == 3 && i < 16; i++ ) {

			const uint8_t* end = ends [ i % 4 / 2 ];
			int32_t brighter = static_cast < int32_t > ( stock::random_below ( random, 60 ) ) - 30;

			for ( int32_t c = 0; c < 3; c++ )
				rgba [ i * 4 + c ] = static_cast < uint8_t > ( stock::clamp ( end [ c ] + brighter, 0, 255 ) );

		}

		image::half_block tried [ 6 ];

		for ( int32_t k = 0; k < 4; k++ )
			image::halves_split ( rgba, k % 2 == 1, k >= 2, image::effort::GOOD, tried [ k ] );

		image::halves_slope ( rgba, image::effort::GOOD, tried [ 4 ] );
		image::halves_two_tones ( rgba, tried [ 5 ] );

		int32_t best = 0;

		for ( int32_t k = 0; k < 6; k++ ) {

			uint8_t out [ 8 ];
			int32_t error = 0;

			best = tried [ k ].error < tried [ best ].error ? k : best;

			for ( int32_t i = 0; i < 8; i++ )
				out [ i ] = static_cast < uint8_t > ( tried [ k ].bits >> ( 56 - i * 8 ) );

			image::packing_unblock ( out, image::block_kind::HALVES, back );

			for ( int32_t i = 0; i < 64; i++ )
				error += ( back [ i ] - rgba [ i ] ) * ( back [ i ] - rgba [ i ] );

			wrong += tried [ k ].error < HALVES_WORST && error != tried [ k ].error;

		}

		kept [ best < 4 ? 0 : best - 3 ]++;

	}

	report.same ( wrong, 0, "every way of writing 800 blocks reads back with the error it was picked for" );
	report.expect ( kept [ 0 ] > 50 && kept [ 1 ] > 50 && kept [ 2 ] > 50, stock::writer ( ).add ( "halves won " ).number ( kept [ 0 ] ).add ( " times, slopes " ).number ( kept [ 1 ] ).add ( " and two tones " ).number ( kept [ 2 ] ).take ( ).get ( ) );

}

void tests::block_packing_halves_keep_pictures ( check& report ) {

	image::picture solid;
	image::picture clear;
	double errors [ 3 ];

	block_packing_scene ( solid, false );
	block_packing_scene ( clear, true );

	for ( int32_t e = 0; e < 3; e++ )
		errors [ e ] = block_packing_packed_apart ( solid, image::block_kind::HALVES, static_cast < image::effort > ( e ), 3 );

	double small = block_packing_packed_apart ( solid, image::block_kind::COLOR, image::effort::GOOD, 3 );
	double through = block_packing_packed_apart ( clear, image::block_kind::HALVES_ALPHA, image::effort::GOOD, 4 );
	double paired = block_packing_packed_apart ( clear, image::block_kind::COLOR_ALPHA, image::effort::GOOD, 4 );

	report.expect ( errors [ 1 ] <= errors [ 0 ] && errors [ 2 ] <= errors [ 1 ] && errors [ 1 ] < small * 1.5, stock::writer ( ).add ( "squared errors fall with care: " ).fixed ( errors [ 0 ], 2 ).add ( ", " ).fixed ( errors [ 1 ], 2 ).add ( ", " ).fixed ( errors [ 2 ], 2 ).add ( ", where two ends in the same room give " ).fixed ( small, 2 ).take ( ).get ( ) );
	report.expect ( through < paired * 1.5, stock::writer ( ).add ( "and with a see-through slope " ).fixed ( through, 2 ).add ( " against " ).fixed ( paired, 2 ).take ( ).get ( ) );

}

float tests::block_packing_room ( image::block_kind kind, const uint8_t* block, int32_t channel ) {

	if ( image::packing_is_bright ( kind ) )
		return 0.0f;

	if ( kind == image::block_kind::FINE || kind == image::block_kind::HALVES || kind == image::block_kind::HALVES_ALPHA || kind == image::block_kind::SQUARES )
		return 0.01f;

	bool single = kind == image::block_kind::TWO || ( kind == image::block_kind::COLOR_ALPHA && channel == 3 );
	int32_t apart = 0;

	if ( single ) {

		const uint8_t* ends = block + ( kind == image::block_kind::TWO ? channel * 8 : 0 );

		apart = stock::abs ( ends [ 0 ] - ends [ 1 ] );

	} else if ( channel < 3 ) {

		const uint8_t* ends = block + ( kind == image::block_kind::COLOR_ALPHA ? 8 : 0 );
		const int32_t shifts [ 3 ] = { 11, 5, 0 };
		const int32_t mosts [ 3 ] = { 31, 63, 31 };
		int32_t a = ( ends [ 0 ] | ends [ 1 ] << 8 ) >> shifts [ channel ] & mosts [ channel ];
		int32_t b = ( ends [ 2 ] | ends [ 3 ] << 8 ) >> shifts [ channel ] & mosts [ channel ];

		apart = stock::abs ( a - b ) * 255 / mosts [ channel ];

	}

	return 1.0f + static_cast < float > ( apart ) * BLOCK_PACKING_CARD_SHARE;

}

bool tests::block_packing_on_device ( check& report, gpu::device on, gpu::format form, const stock::list < uint8_t >& bytes, stock::list < float >& out ) {

	const int64_t size = static_cast < int64_t > ( BLOCK_PACKING_SIDE ) * BLOCK_PACKING_SIDE * 16;
	shade::result compiled;
	const shade::reflection* stage = &compiled.reflect;
	gpu::bind_layout layouts [ 4 ];
	gpu::texture_desc packed;
	gpu::texture_desc plain;
	gpu::pipeline_desc desc;
	gpu::bind_item items [ 2 ];
	gpu::texture_copy region;
	bool fine = shade_gpu_compile ( block_packing_read_source, "run", nullptr, 0, compiled ) && shade_gpu_layouts ( on, &stage, 1, layouts );

	if ( !report.expect ( fine, "the reading shader compiles" ) )
		return false;

	packed.pixels = form;
	packed.width = BLOCK_PACKING_SIDE;
	packed.height = BLOCK_PACKING_SIDE;
	packed.name = "packed";
	plain = packed;
	plain.pixels = gpu::format::RGBA32_FLOAT;
	plain.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_COPY_SOURCE;
	plain.name = "plain";

	gpu::texture pictures [ 2 ] = { gpu::texture_make ( on, packed ), gpu::texture_make ( on, plain ) };
	gpu::buffer back = gpu_readback_buffer ( on, size );
	gpu::shader program = shade_gpu_shader ( on, compiled );

	for ( int32_t i = 0; i < 2; i++ ) {

		const shade::resource& each = compiled.reflect.resources [ i ];

		items [ i ].slot = each.binding;
		items [ i ].picture = gpu::texture_view ( on, pictures [ each.name == "packed" ? 0 : 1 ] );

	}

	desc.compute = program;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = layouts [ 0 ];
	desc.layouts [ 1 ] = layouts [ 1 ];
	desc.name = "blocks";

	gpu::pipeline pipe = gpu::pipeline_make ( on, desc );
	gpu::bind_set set = gpu::bind_set_make ( on, layouts [ 1 ], items, 2 );

	region.width = BLOCK_PACKING_SIDE;
	region.height = BLOCK_PACKING_SIDE;
	out.resize ( BLOCK_PACKING_SIDE * BLOCK_PACKING_SIDE * 4 );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );

	fine = pipe.value != 0 && set.value != 0 && gpu::upload_to_texture ( list, pictures [ 0 ], 0, 0, bytes.data ( ), 0 );
	fine = fine && gpu::pipeline_set ( list, pipe ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, BLOCK_PACKING_SIDE / 8, BLOCK_PACKING_SIDE / 8, 1 );
	fine = fine && gpu::copy_to_buffer ( list, pictures [ 1 ], back, region );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );
	fine = fine && gpu::read ( on, back, ticket, 0, out.data ( ), size, true );
	report.expect ( fine, "the packed picture is read by a shader" );
	gpu::bind_set_destroy ( on, set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, program );
	gpu::buffer_destroy ( on, back );

	for ( gpu::texture picture : pictures )
		gpu::texture_destroy ( on, picture );

	for ( gpu::bind_layout layout : layouts )
		gpu::bind_layout_destroy ( on, layout );

	return fine;

}

void tests::block_packing_squares_write_what_they_measured ( check& report ) {

	stock::random_state random = stock::random_seeded ( 23 );
	image::square_shapes shapes ( true );
	int32_t wrong = 0;
	int32_t tried = 0;
	int32_t off = 0;

	for ( int32_t f = 0; f < SQUARES_FORMS; f++ ) {

		const image::square_form& form = image::square_forms [ f ];

		for ( int32_t turn = 0; turn < 60; turn++ ) {

			uint8_t rgba [ 64 ];
			uint8_t out [ 16 ];
			uint16_t back [ 64 ];
			image::square_block block;
			int32_t shape = static_cast < int32_t > ( stock::random_below ( random, SQUARES_SHAPES ) );
			float error = 0.0f;

			while ( form.parts == 2 && ( shapes.halves [ shape ] == 0 || shapes.halves [ shape ] == 0xffff ) )
				shape = static_cast < int32_t > ( stock::random_below ( random, SQUARES_SHAPES ) );

			for ( int32_t i = 0; i < 64; i++ )
				rgba [ i ] = static_cast < uint8_t > ( i % 4 == 3 && form.channels == 3 ? 255 : stock::random_below ( random, 256 ) );

			block.error = stock::float_infinity;
			image::squares_try ( rgba, shapes, form, shape, turn % form.channels, block );

			float measured = block.error;

			image::squares_write ( block, out );
			image::packing_unblock ( out, image::block_kind::SQUARES, back );

			for ( int32_t i = 0; i < 64; i++ )
				error += static_cast < float > ( ( back [ i ] - rgba [ i ] ) * ( back [ i ] - rgba [ i ] ) );

			tried++;
			wrong += stock::abs ( error - measured ) > measured * 0.0001f;

		}

	}

	report.expect ( tried == SQUARES_FORMS * 60 && wrong == 0, stock::writer ( ).number ( wrong ).add ( " of " ).number ( tried ).add ( " random blocks in 16 forms are read back with another error than was measured" ).take ( ).get ( ) );

	for ( int32_t turn = 0; turn < 300; turn++ ) {

		uint8_t rgba [ 64 ];
		uint8_t out [ 16 ];
		uint16_t back [ 64 ];

		for ( int32_t i = 0; i < 64; i++ )
			rgba [ i ] = i < 4 ? static_cast < uint8_t > ( stock::random_below ( random, 256 ) ) : rgba [ i - 4 ];

		image::squares_encode ( rgba, shapes, image::effort::QUICK, out );
		image::packing_unblock ( out, image::block_kind::SQUARES, back );

		for ( int32_t i = 0; i < 64; i++ )
			off += back [ i ] != rgba [ i ];

	}

	report.same ( off, 0, "300 flat colors, see-through or not, are exact" );

}

void tests::block_packing_squares_keep_pictures ( check& report ) {

	image::picture solid;
	image::picture clear;
	double errors [ 3 ];

	block_packing_scene ( solid, false );
	block_packing_scene ( clear, true );

	for ( int32_t e = 0; e < 3; e++ )
		errors [ e ] = block_packing_packed_apart ( solid, image::block_kind::SQUARES, static_cast < image::effort > ( e ), 4 );

	double fine = block_packing_packed_apart ( solid, image::block_kind::FINE, image::effort::GOOD, 4 );
	double through = block_packing_packed_apart ( clear, image::block_kind::SQUARES, image::effort::GOOD, 4 );
	double paired = block_packing_packed_apart ( clear, image::block_kind::COLOR_ALPHA, image::effort::GOOD, 4 );

	report.expect ( errors [ 1 ] <= errors [ 0 ] && errors [ 2 ] <= errors [ 1 ] && errors [ 1 ] < fine * 2.0, stock::writer ( ).add ( "squared errors fall with care: " ).fixed ( errors [ 0 ], 2 ).add ( ", " ).fixed ( errors [ 1 ], 2 ).add ( ", " ).fixed ( errors [ 2 ], 2 ).add ( ", where BC7 in the same room gives " ).fixed ( fine, 2 ).take ( ).get ( ) );
	report.expect ( through < paired, stock::writer ( ).add ( "and with a see-through slope " ).fixed ( through, 2 ).add ( ", under paired blocks' " ).fixed ( paired, 2 ).take ( ).get ( ) );

}
void tests::block_packing_match_on_the_graphics_card ( check& report ) {

	const image::block_kind kinds [ BLOCK_PACKING_CARD_KINDS ] = { image::block_kind::COLOR, image::block_kind::COLOR_ALPHA, image::block_kind::TWO, image::block_kind::BRIGHT, image::block_kind::BRIGHT_BELOW, image::block_kind::FINE, image::block_kind::HALVES, image::block_kind::HALVES_ALPHA, image::block_kind::SQUARES };
	const gpu::format formats [ BLOCK_PACKING_CARD_KINDS ] = { gpu::format::BC1_UNORM, gpu::format::BC3_UNORM, gpu::format::BC5_UNORM, gpu::format::BC6H_UFLOAT, gpu::format::BC6H_SFLOAT, gpu::format::BC7_UNORM, gpu::format::ETC2_UNORM, gpu::format::ETC2_ALPHA_UNORM, gpu::format::ASTC_4X4_UNORM };
	gpu_session session;

	if ( !gpu_begin ( "block_packing_match_on_the_graphics_card", report, session ) )
		return;

	for ( int32_t k = 0; k < BLOCK_PACKING_CARD_KINDS; k++ ) {

		if ( !gpu::format_usable ( session.device, formats [ k ], GPU_TEXTURE_SAMPLED ) )
			continue;

		stock::list < uint8_t > bytes;
		stock::list < float > seen;
		image::picture mine;
		int32_t wrong = 0;
		int32_t first = -1;
		float worst = 0.0f;
		bool light = image::packing_is_bright ( kinds [ k ] );

		block_packing_random ( kinds [ k ], bytes );

		if ( !block_packing_shown ( bytes.data ( ), bytes.count ( ), kinds [ k ], BLOCK_PACKING_SIDE, BLOCK_PACKING_SIDE, mine ) || !block_packing_on_device ( report, session.device, formats [ k ], bytes, seen ) )
			continue;

		for ( int32_t i = 0; i < BLOCK_PACKING_SIDE * BLOCK_PACKING_SIDE * 4; i++ ) {

			if ( kinds [ k ] == image::block_kind::TWO && i % 4 > 1 )
				continue;

			float own = light ? image::load_float ( mine.pixels + i * 4 ) : mine.pixels [ i ];
			float away = stock::abs ( ( light ? seen [ i ] : seen [ i ] * 255.0f ) - own );

			worst = stock::max ( worst, away );

			int32_t block = i / 4 % BLOCK_PACKING_SIDE / 4 + i / 4 / BLOCK_PACKING_SIDE / 4 * ( BLOCK_PACKING_SIDE / 4 );

			if ( away > block_packing_room ( kinds [ k ], bytes.data ( ) + block * image::packing_bytes ( kinds [ k ], 4, 4 ), i % 4 ) && wrong++ == 0 )
				first = block;

		}

		report.same ( wrong, 0, stock::writer ( ).add ( "4096 random " ).add ( gpu::format_name ( formats [ k ] ) ).add ( " blocks are read as the card reads them, at most " ).fixed ( worst, 3 ).add ( " apart; first wrong block " ).number ( first ).take ( ).get ( ) );

	}

	gpu_end ( session );

}

void tests::block_packing_tests ( suite& into ) {

	into.add ( "block_packing_flat_colors_stay", block_packing_flat_colors_stay );
	into.add ( "block_packing_more_care_is_never_worse", block_packing_more_care_is_never_worse );
	into.add ( "block_packing_keep_bright_light", block_packing_keep_bright_light );
	into.add ( "block_packing_cut_edges_stay_clear", block_packing_cut_edges_stay_clear );
	into.add ( "block_packing_halves_write_what_they_measured", block_packing_halves_write_what_they_measured );
	into.add ( "block_packing_halves_keep_pictures", block_packing_halves_keep_pictures );
	into.add ( "block_packing_squares_write_what_they_measured", block_packing_squares_write_what_they_measured );
	into.add ( "block_packing_squares_keep_pictures", block_packing_squares_keep_pictures );
	into.add ( "block_packing_match_on_the_graphics_card", block_packing_match_on_the_graphics_card );

}