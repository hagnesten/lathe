#include "tests/hdr_tests/hdr_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/window_tests/window_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "graphics/encoding/encoding.h"
#include "os/window/monitors/monitors.h"
#include "os/window/monitor_hdr/monitor_hdr.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "workshop/display/display.h"
#include "workshop/views/settings/settings.h"
#include "gui/widgets/floating/floating.h"
#include "program/preferring/preferring.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::hdr_surface_formats_follow_the_wanted_range ( check& report ) {

	const gpu::surface_offer offered [ 6 ] = { { gpu::format::BGRA8_UNORM, gpu::color_space::SRGB }, { gpu::format::BGRA8_SRGB, gpu::color_space::SRGB }, { gpu::format::RGB10A2_UNORM, gpu::color_space::SRGB }, { gpu::format::RGBA16_FLOAT, gpu::color_space::EXTENDED_LINEAR }, { gpu::format::RGB10A2_UNORM, gpu::color_space::HDR10 }, { gpu::format::RGBA8_UNORM, gpu::color_space::OTHER } };
	const gpu::surface_offer plain [ 3 ] = { { gpu::format::RGBA8_SRGB, gpu::color_space::SRGB }, { gpu::format::BGRA8_SRGB, gpu::color_space::SRGB }, { gpu::format::RGBA8_UNORM, gpu::color_space::SRGB } };
	const gpu::surface_offer linear [ 2 ] = { { gpu::format::BGRA8_UNORM, gpu::color_space::SRGB }, { gpu::format::RGBA16_FLOAT, gpu::color_space::EXTENDED_LINEAR } };
	const gpu::surface_offer pq [ 2 ] = { { gpu::format::BGRA8_UNORM, gpu::color_space::SRGB }, { gpu::format::RGB10A2_UNORM, gpu::color_space::HDR10 } };
	const gpu::surface_offer strange [ 2 ] = { { gpu::format::RGBA16_FLOAT, gpu::color_space::SRGB }, { gpu::format::RGB10A2_UNORM, gpu::color_space::OTHER } };
	gpu::color_range got = gpu::color_range::HDR10;
	gpu::color_range parsed = gpu::color_range::STANDARD;

	report.expect ( gpu::surface_pick ( offered, 6, gpu::color_range::STANDARD, got ) == 0 && got == gpu::color_range::STANDARD, "plain output takes 8-bit BGRA in sRGB, never a 10-bit or HDR format" );
	report.expect ( gpu::surface_pick ( offered, 6, gpu::color_range::HDR10, got ) == 4 && got == gpu::color_range::HDR10, "HDR10 takes 10-bit RGB in the ST 2084 color space" );
	report.expect ( gpu::surface_pick ( offered, 6, gpu::color_range::EXTENDED, got ) == 3 && got == gpu::color_range::EXTENDED, "scRGB takes 16-bit floating point in extended linear sRGB" );
	report.expect ( gpu::surface_pick ( plain, 3, gpu::color_range::HDR10, got ) == 1 && got == gpu::color_range::STANDARD, "a surface without HDR formats falls back to plain output, and says so" );
	report.expect ( gpu::surface_pick ( linear, 2, gpu::color_range::HDR10, got ) == 1 && got == gpu::color_range::EXTENDED, "HDR10 wanted where only scRGB is offered takes scRGB" );
	report.expect ( gpu::surface_pick ( pq, 2, gpu::color_range::EXTENDED, got ) == 1 && got == gpu::color_range::HDR10, "and scRGB wanted where only HDR10 is offered takes HDR10" );
	report.expect ( gpu::surface_pick ( strange, 2, gpu::color_range::STANDARD, got ) < 0 && gpu::surface_pick ( strange, 2, gpu::color_range::HDR10, got ) < 0, "a format in a color space it does not belong to is never taken" );
	report.expect ( gpu::surface_pick ( nullptr, 0, gpu::color_range::HDR10, got ) < 0 && got == gpu::color_range::STANDARD, "no formats pick nothing" );
	report.expect ( gpu::color_range_parse ( "hdr10", parsed ) && parsed == gpu::color_range::HDR10 && gpu::color_range_parse ( "scrgb", parsed ) && parsed == gpu::color_range::EXTENDED && gpu::color_range_parse ( "off", parsed ) && parsed == gpu::color_range::STANDARD, "ranges read back by their names" );
	report.expect ( !gpu::color_range_parse ( "hdr", parsed ) && !gpu::color_range_parse ( nullptr, parsed ), "and anything else is refused" );

}

void tests::hdr_metadata_follows_the_display ( check& report ) {

	os::monitor_hdr unknown;
	os::monitor_hdr panel;
	gpu::hdr_metadata made = gpu::hdr_metadata_for ( unknown );

	report.expect ( made.red [ 0 ] == 0.708f && made.green [ 1 ] == 0.797f && made.blue [ 0 ] == 0.131f && made.white [ 0 ] == 0.3127f, "a display that measured nothing gets BT.2020 primaries and the D65 white point" );
	report.expect ( made.luminance_most == GPU_HDR_PEAK_GUESS && made.luminance_least == GPU_HDR_LEAST_GUESS && made.content_light_most == GPU_HDR_PEAK_GUESS && made.frame_light_most == GPU_HDR_FRAME_GUESS, "with 1000 nits at the peak and 400 for a whole frame" );

	const float red [ 2 ] = { 0.680f, 0.320f };
	const float green [ 2 ] = { 0.265f, 0.690f };
	const float blue [ 2 ] = { 0.150f, 0.060f };
	const float white [ 2 ] = { 0.3127f, 0.3290f };

	panel.measured = true;
	panel.most = 603.5f;
	panel.least = 0.05f;
	panel.full_frame = 380.0f;

	for ( int32_t c = 0; c < 2; c++ ) {

		panel.red [ c ] = red [ c ];
		panel.green [ c ] = green [ c ];
		panel.blue [ c ] = blue [ c ];
		panel.white_point [ c ] = white [ c ];

	}

	made = gpu::hdr_metadata_for ( panel );
	report.expect ( made.red [ 0 ] == 0.680f && made.green [ 1 ] == 0.690f && made.blue [ 1 ] == 0.060f, "a measured display gives its own primaries" );
	report.expect ( made.luminance_most == 603.5f && made.luminance_least == 0.05f && made.content_light_most == 603.5f && made.frame_light_most == 380.0f, "and its own luminance, so the content never asks it to tone map" );
	panel.full_frame = 900.0f;
	report.same ( static_cast < int64_t > ( gpu::hdr_metadata_for ( panel ).frame_light_most * 10.0f ), 6035, "a whole-frame light above the peak is held at the peak" );
	panel.red [ 0 ] = 1.5f;
	report.expect ( gpu::hdr_metadata_for ( panel ).red [ 0 ] == 0.708f, "primaries outside the chromaticity diagram are not trusted" );

}

void tests::hdr_encoding_math_matches_the_standards ( check& report ) {

	const float white [ 3 ] = { 1.0f, 1.0f, 1.0f };
	const float red [ 3 ] = { 1.0f, 0.0f, 0.0f };
	float wide [ 3 ] = { };
	float out [ 4 ] = { };

	report.close ( graphics::encoding_pq ( 10000.0f ), 1.0, 0.00001, "PQ puts 10000 nits at one" );
	report.close ( graphics::encoding_pq ( 100.0f ), 0.5081, 0.001, "100 nits at about 0.508, as ST 2084 has it" );
	report.close ( graphics::encoding_pq ( 0.0f ), 0.0000007, 0.000001, "and black next to zero" );
	report.close ( graphics::encoding_linear ( 0.5f ), 0.2140411, 0.00001, "sRGB 0.5 is 0.214 linear" );
	report.close ( graphics::encoding_linear ( 0.02f ), 0.02 / 12.92, 0.0000001, "below the knee the sRGB curve is a straight line" );
	graphics::encoding_wide_gamut ( white, wide );
	report.expect ( stock::abs ( wide [ 0 ] - 1.0f ) < 0.0001f && stock::abs ( wide [ 1 ] - 1.0f ) < 0.0001f && stock::abs ( wide [ 2 ] - 1.0f ) < 0.0001f, "BT.709 white stays white in BT.2020" );
	graphics::encoding_wide_gamut ( red, wide );
	report.expect ( stock::abs ( wide [ 0 ] - 0.627404f ) < 0.00001f && stock::abs ( wide [ 1 ] - 0.069097f ) < 0.00001f && stock::abs ( wide [ 2 ] - 0.016392f ) < 0.00001f, "and pure BT.709 red sits inside BT.2020" );
	graphics::encoding_reference ( gpu::color_range::EXTENDED, 240.0f, white, out );
	report.close ( out [ 0 ], 3.0, 0.0001, "scRGB white with SDR white at 240 nits is 3.0, 80 nits each" );
	graphics::encoding_reference ( gpu::color_range::HDR10, 203.0f, white, out );
	report.close ( out [ 1 ], 0.5807, 0.001, "HDR10 white at 203 nits is PQ 0.58, BT.2408's reference white" );
	report.close ( out [ 3 ], 1.0, 0.0, "and both are opaque" );

}

bool tests::hdr_encode_on_card ( check& report, gpu::device on, gpu::color_range range, gpu::format into, const uint8_t* picture, float white, stock::list < float >& out ) {

	graphics::encoding_drawer drawer;
	gpu::texture_desc source_desc;
	gpu::texture_desc target_desc;
	int64_t bytes = gpu::format_row_bytes ( into, HDR_TESTS_WIDTH );
	stock::list < uint8_t > raw;

	source_desc.pixels = gpu::format::BGRA8_UNORM;
	source_desc.width = HDR_TESTS_WIDTH;
	source_desc.height = 1;
	source_desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	source_desc.name = "hdr picture";
	target_desc.pixels = into;
	target_desc.width = HDR_TESTS_WIDTH;
	target_desc.height = 1;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	target_desc.name = "hdr encoded";

	gpu::texture source = gpu::texture_make ( on, source_desc );
	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer back = gpu_readback_buffer ( on, bytes );
	bool fine = graphics::encoding_begin ( drawer, on, into ) && source.value && target.value && back.value;

	out.clear ( );

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::texture_copy region;

		region.width = HDR_TESTS_WIDTH;
		region.height = 1;
		fine = gpu::upload_to_texture ( list, source, 0, 0, picture, HDR_TESTS_WIDTH * 4 ) && graphics::encoding_draw ( drawer, list, source, target, HDR_TESTS_WIDTH, 1, range, white ) && gpu::copy_to_buffer ( list, target, back, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		raw.resize ( static_cast < int32_t > ( bytes ) );
		fine = fine && gpu::read ( on, back, ticket, 0, raw.data ( ), bytes, true );

	}

	for ( int32_t x = 0; fine && x < HDR_TESTS_WIDTH; x++ ) {

		gpu::clear_value seen;

		gpu::format_decode ( into, raw.data ( ) + x * ( bytes / HDR_TESTS_WIDTH ), seen );

		for ( int32_t c = 0; c < 4; c++ )
			out.push ( seen.real [ c ] );

	}

	report.expect ( fine, drawer.problem.empty ( ) ? "the picture is encoded on the graphics card and read back" : drawer.problem.get ( ) );
	graphics::encoding_end ( drawer );
	gpu::texture_destroy ( on, source );
	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, back );

	return fine;

}

void tests::hdr_encoding_look ( check& report, gpu::device on ) {

	const uint8_t picture [ HDR_TESTS_WIDTH * 4 ] = { 0, 0, 0, 255, 128, 128, 128, 255, 255, 255, 255, 255, 0, 64, 255, 255 };
	const gpu::color_range ranges [ 2 ] = { gpu::color_range::HDR10, gpu::color_range::EXTENDED };
	const gpu::format formats [ 2 ] = { gpu::format::RGB10A2_UNORM, gpu::format::RGBA16_FLOAT };
	const char* said [ 2 ] = { "black, gray, white and orange come out as PQ in BT.2020, matching the processor's copy to a 10-bit step", "and as linear light in half floats for scRGB, white at 203 nits being 2.54" };

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::list < float > got;
		bool near = true;

		if ( !hdr_encode_on_card ( report, on, ranges [ i ], formats [ i ], picture, 203.0f, got ) )
			break;

		for ( int32_t x = 0; x < HDR_TESTS_WIDTH; x++ ) {

			float stored [ 3 ] = { picture [ x * 4 + 2 ] / 255.0f, picture [ x * 4 + 1 ] / 255.0f, picture [ x * 4 ] / 255.0f };
			float wanted [ 4 ] = { };

			graphics::encoding_reference ( ranges [ i ], 203.0f, stored, wanted );

			for ( int32_t c = 0; c < 4; c++ ) {

				float slack = i == 0 ? 1.5f / 1023.0f : stock::max ( 0.002f, wanted [ c ] * 0.002f );

				near = near && stock::abs ( got [ x * 4 + c ] - wanted [ c ] ) <= slack;

			}

		}

		report.expect ( near, said [ i ] );

	}

}

void tests::hdr_encoding_turns_sdr_pictures_into_hdr10_and_scrgb ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	hdr_encoding_look ( report, on );
	gpu::device_close ( on );

}

void tests::hdr_encoding_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "hdr_encoding_matches_on_the_graphics_card", report, session ) )
		return;

	hdr_encoding_look ( report, session.device );
	gpu_end ( session );

}

void tests::hdr_monitors_report_support_and_luminance ( check& report ) {

#if defined ( _WIN32 )

	stock::list < os::monitor > all;
	os::monitor_hdr facts;
	stock::text why;
	int32_t described = 0;
	int32_t measured = 0;
	int32_t sane = 0;
	int32_t agreeing = 0;
	int32_t lit = 0;

	os::monitors_list ( all );

	for ( const os::monitor& one : all ) {

		if ( !os::monitor_hdr_read ( one.id, facts, why ) )
			continue;

		described++;
		lit += facts.white >= MONITOR_HDR_SDR_WHITE - 0.5f ? 1 : 0;

		if ( !facts.measured )
			continue;

		bool inside = true;
		const float* corners [ 4 ] = { facts.red, facts.green, facts.blue, facts.white_point };

		for ( int32_t i = 0; i < 4; i++ )
			inside = inside && corners [ i ] [ 0 ] > 0.0f && corners [ i ] [ 0 ] < 1.0f && corners [ i ] [ 1 ] > 0.0f && corners [ i ] [ 1 ] < 1.0f;

		measured++;
		sane += inside && facts.most > 0.0f && facts.least >= 0.0f && facts.least < facts.most && facts.full_frame > 0.0f && facts.full_frame <= facts.most + 0.5f && facts.bits >= 6 ? 1 : 0;
		agreeing += ( facts.space == os::monitor_space::HDR10 ) == facts.enabled ? 1 : 0;

	}

	report.expect ( !all.empty ( ), "there are monitors to ask" );
	report.same ( described, all.count ( ), "every monitor is described by Windows' display configuration or DXGI" );
	report.same ( lit, described, "and none has its SDR white below 80 nits" );
	report.expect ( !os::monitor_hdr_read ( 0, facts, why ) && !why.empty ( ), "a monitor that is not there is refused with the reason" );

	if ( measured == 0 ) {

		report.skip ( "DXGI measures no output here, as on a remote desktop, so luminance and primaries are not checked" );

		return;

	}

	report.same ( sane, measured, "DXGI gives each output a peak, a least and a whole-frame luminance in order, and primaries inside the chromaticity diagram" );
	report.same ( agreeing, measured, "and its color space is HDR10 exactly where Windows has HDR on" );

#else

	report.skip ( "Linux windows show frames copied through X11 or wl_shm in 8-bit sRGB, so monitors report no HDR there" );

#endif

}

void tests::hdr_monitors_with_hdr_on_use_the_hdr10_space ( check& report ) {

#if defined ( _WIN32 )

	stock::list < os::monitor > all;
	int32_t able = 0;
	int32_t on = 0;
	int32_t right = 0;

	os::monitors_list ( all );

	for ( const os::monitor& one : all ) {

		os::monitor_hdr facts;
		stock::text why;

		if ( !os::monitor_hdr_read ( one.id, facts, why ) )
			continue;

		able += facts.supported ? 1 : 0;

		if ( !facts.enabled )
			continue;

		on++;
		right += ( !facts.measured || facts.space == os::monitor_space::HDR10 ) && facts.bits >= 8 && facts.white >= MONITOR_HDR_SDR_WHITE - 0.5f ? 1 : 0;

	}

	if ( on == 0 ) {

		report.skip ( stock::text ( stock::writer ( ).add ( "no monitor has HDR turned on in Windows' display settings, which is the user's own setting; " ).number ( able ).add ( " of " ).number ( all.count ( ) ).add ( " could" ).get ( ) ).get ( ) );

		return;

	}

	report.same ( right, on, "each monitor with HDR on shows the HDR10 color space, with its SDR white at 80 nits or more" );

#else

	report.skip ( "Linux windows show frames copied through X11 or wl_shm in 8-bit sRGB, so monitors report no HDR there" );

#endif

}

bool tests::hdr_chain_frame ( gpu::device on, gpu::surface screen, const float* clear, const uint8_t* picture, float white, float* read ) {

	gpu::format pixels = gpu::surface_format ( on, screen );
	gpu::buffer back = gpu_readback_buffer ( on, 8 );
	graphics::encoding_drawer drawer;
	gpu::texture_desc source_desc;
	gpu::texture source;
	uint64_t ticket = 0;
	uint8_t bytes [ 8 ] = { };
	gpu::clear_value seen;
	bool fine = back.value != 0;

	source_desc.pixels = gpu::format::BGRA8_UNORM;
	source_desc.width = 1;
	source_desc.height = 1;
	source_desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	source_desc.name = "hdr picture";

	if ( picture ) {

		source = gpu::texture_make ( on, source_desc );
		fine = fine && source.value && graphics::encoding_begin ( drawer, on, pixels );

	}

	gpu::frame_begin ( on );

	gpu::texture image = fine ? gpu::surface_acquire ( on, screen ) : gpu::texture ( );

	fine = fine && image.value != 0;

	if ( fine ) {

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		pass.colors [ 0 ].target = gpu::texture_view ( on, image );

		for ( int32_t c = 0; c < 4; c++ )
			pass.colors [ 0 ].clear.real [ c ] = clear [ c ];

		pass.color_count = 1;
		pass.width = gpu::surface_width ( on, screen );
		pass.height = gpu::surface_height ( on, screen );
		region.width = 1;
		region.height = 1;

		if ( picture ) {

			fine = gpu::upload_to_texture ( list, source, 0, 0, picture, 4 ) && graphics::encoding_draw ( drawer, list, source, image, pass.width, pass.height, gpu::surface_range ( on, screen ), white );

		} else {

			fine = gpu::pass_begin ( list, pass );
			gpu::pass_end ( list );

		}

		fine = fine && gpu::copy_to_buffer ( list, image, back, region );
		ticket = gpu::commands_submit ( on, list );

	}

	gpu::frame_end ( on );
	fine = fine && gpu::read ( on, back, ticket, 0, bytes, gpu::format_row_bytes ( pixels, 1 ), true );

	if ( fine )
		gpu::format_decode ( pixels, bytes, seen );

	for ( int32_t c = 0; c < 4; c++ )
		read [ c ] = seen.real [ c ];

	if ( picture ) {

		gpu::wait_idle ( on );
		graphics::encoding_end ( drawer );
		gpu::texture_destroy ( on, source );

	}

	gpu::buffer_destroy ( on, back );

	return fine;

}

void tests::hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window", report, session ) )
		return;

	gpu::device on = session.device;

	if ( !gpu::device_features ( on ).hdr ) {

		gpu_skipped ( "hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window", "this device lacks VK_EXT_swapchain_colorspace or VK_EXT_hdr_metadata, or shows windows by copies" );
		gpu_end ( session );

		return;

	}

	if ( !window_able ( report ) ) {

		gpu_end ( session );

		return;

	}

	os::window* shown = os::window_open ( window_quiet ( HDR_TESTS_SURFACE_WIDTH, HDR_TESTS_SURFACE_HEIGHT ) );
	os::window_native native = os::window_native_handle ( shown );
	os::monitor_hdr facts;
	stock::text why;
	const gpu::color_range ranges [ 3 ] = { gpu::color_range::STANDARD, gpu::color_range::HDR10, gpu::color_range::EXTENDED };
	const gpu::format formats [ 3 ] = { gpu::format::BGRA8_UNORM, gpu::format::RGB10A2_UNORM, gpu::format::RGBA16_FLOAT };
	const float clears [ 3 ] [ 4 ] = { { 0.25f, 0.5f, 0.75f, 1.0f }, { 0.58f, 0.25f, 1.0f, 1.0f }, { 2.0f, 1.0f, 0.25f, 1.0f } };
	const float slack [ 3 ] = { 1.0f / 255.0f, 1.0f / 1023.0f, 0.001f };
	const char* kept [ 3 ] = { "a plain frame is read back from the swap chain as it was cleared", "an HDR10 frame keeps its PQ values to a 10-bit step, read back before it is shown", "an scRGB frame keeps light past 1.0 in half floats" };
	int32_t offered = 0;

	os::monitor_hdr_read ( shown->monitor_id, facts, why );

	for ( int32_t i = 0; i < 3; i++ ) {

		gpu::surface_desc desc;
		float read [ 4 ] = { };

		desc.module = native.module;
		desc.window = native.handle;
		desc.range = ranges [ i ];

		gpu::surface screen = gpu::surface_make ( on, desc );

		if ( !report.expect ( screen.value != 0, "a surface is made for the window for each range" ) )
			continue;

		gpu::color_range got = gpu::surface_range ( on, screen );

		if ( i > 0 && got != ranges [ i ] ) {

			gpu::surface_destroy ( on, screen );

			continue;

		}

		offered += i > 0 ? 1 : 0;
		report.expect ( gpu::surface_format ( on, screen ) == formats [ i ] || ( i == 0 && gpu::format_about ( gpu::surface_format ( on, screen ) ).number == gpu::format_number::SRGB ), i == 0 ? "plain output is 8-bit" : i == 1 ? "HDR10 is 10-bit RGB in ST 2084" : "scRGB is 16-bit floating point" );
		report.expect ( i == 0 ? !gpu::surface_metadata ( on, screen, gpu::hdr_metadata_for ( facts ) ) : gpu::surface_metadata ( on, screen, gpu::hdr_metadata_for ( facts ) ), i == 0 ? "a plain swap chain takes no HDR metadata" : "the monitor's HDR metadata is set on the swap chain with vkSetHdrMetadataEXT" );

		bool near = hdr_chain_frame ( on, screen, clears [ i ], nullptr, facts.white, read );

		for ( int32_t c = 0; c < 4; c++ )
			near = near && stock::abs ( read [ c ] - clears [ i ] [ c ] ) <= slack [ i ];

		report.expect ( near, kept [ i ] );

		if ( i > 0 ) {

			const uint8_t orange [ 4 ] = { 0, 64, 255, 255 };
			const float stored [ 3 ] = { 1.0f, 64.0f / 255.0f, 0.0f };
			float wanted [ 4 ] = { };

			graphics::encoding_reference ( ranges [ i ], facts.white, stored, wanted );
			near = hdr_chain_frame ( on, screen, clears [ i ], orange, facts.white, read );

			for ( int32_t c = 0; c < 4; c++ )
				near = near && stock::abs ( read [ c ] - wanted [ c ] ) <= stock::max ( slack [ i ] * 1.5f, wanted [ c ] * 0.002f );

			report.expect ( near, i == 1 ? "the editor's encoding pass writes the swap chain the PQ values the processor's copy of it gives" : "and the scRGB light it gives" );

		}

		gpu::surface_destroy ( on, screen );

	}

	os::window_close ( shown );
	gpu_end ( session );

	if ( offered == 0 && report.failures.empty ( ) )
		report.skip ( "the window's surface offers no HDR10 or scRGB format, as a driver may while HDR is off on its monitor" );

}

void tests::hdr_setting_is_an_action_kept_with_the_appearance ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	workshop::action_context bare;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	report.expect ( !workshop::actions_command ( registry, at, "display_hdr range=hdr11" ).fine && made.hdr_range == 0, "a range that is not offered is refused" );
	report.expect ( workshop::actions_command ( registry, at, "display_hdr range=hdr10" ).fine && made.hdr_range == 1, "display_hdr picks HDR10" );
	report.expect ( workshop::actions_command ( registry, at, "display_hdr range=scrgb" ).fine && made.hdr_range == 2, "or scRGB" );
	report.expect ( !workshop::actions_command ( registry, bare, "display_hdr range=off" ).fine, "it needs the editor's window" );
	report.expect ( workshop::display_hdr_said ( made.hdr_facts, false, 0, 0 ) == "For a display with HDR on in Windows", "without monitor facts the setting says what it needs" );

	made.hdr_known = true;
	made.hdr_facts.supported = true;
	made.hdr_facts.measured = true;
	made.hdr_facts.most = 400.0f;
	report.expect ( workshop::actions_command ( registry, at, "settings_show" ).fine, "the Settings view opens" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "scRGB" ) != nullptr, "the Settings view's HDR choice shows scRGB" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, gui::floating_wrap ( made.ui, stock::text ( "Off in Windows for this monitor, up to 400 nits" ), workshop::views_settings_label_width ( made ) ).get ( ) ) != nullptr, "and says the monitor's HDR is off in Windows and how bright it gets" );
	report.expect ( workshop::actions_command ( registry, at, "display_hdr range=off" ).fine && made.hdr_range == 0, "display_hdr turns HDR off" );

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-hdr", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "appearance.lines" );
	program::preference_values kept;
	program::preference_values read;
	stock::list < uint8_t > written;

	kept.theme = ARRANGING_THEME_LIGHT;
	kept.stats = true;
	kept.frame_cap = 60;
	kept.check_off = true;
	kept.hdr = 2;
	kept.code_editor = 2;
	kept.tile_size = 2;
	report.expect ( program::preferring_keep ( file, kept ), "the appearance file is written with HDR in it" );
	os::file_load ( file, written );
	report.expect ( stock::text ( reinterpret_cast < const char* > ( written.data ( ) ), written.count ( ) ) == "lathe appearance 1\ntheme \"light\"\nstats \"on\"\nframes 60\nchecking \"off\"\nhdr \"scrgb\"\neditor \"vscode\"\ntiles \"large\"\ncode_size 13\ncode_colors \"lathe\"\n", "one setting to a line, HDR as the name of its range" );
	program::preferring_read ( file, read );
	report.expect ( read == kept, "and every setting reads back" );
	kept.hdr = 1;
	program::preferring_keep ( file, kept );
	program::preferring_read ( file, read );
	report.same ( read.hdr, 1, "HDR10 reads back too" );
	os::file_remove ( file );
	os::folder_remove ( root );

}

void tests::hdr_tests ( suite& into ) {

	into.add ( "hdr_surface_formats_follow_the_wanted_range", hdr_surface_formats_follow_the_wanted_range );
	into.add ( "hdr_metadata_follows_the_display", hdr_metadata_follows_the_display );
	into.add ( "hdr_encoding_math_matches_the_standards", hdr_encoding_math_matches_the_standards );
	into.add ( "hdr_encoding_turns_sdr_pictures_into_hdr10_and_scrgb", hdr_encoding_turns_sdr_pictures_into_hdr10_and_scrgb );
	into.add ( "hdr_encoding_matches_on_the_graphics_card", hdr_encoding_matches_on_the_graphics_card );
	into.add ( "hdr_monitors_report_support_and_luminance", hdr_monitors_report_support_and_luminance );
	into.add ( "hdr_monitors_with_hdr_on_use_the_hdr10_space", hdr_monitors_with_hdr_on_use_the_hdr10_space );
	into.add ( "hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window", hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window );
	into.add ( "hdr_setting_is_an_action_kept_with_the_appearance", hdr_setting_is_an_action_kept_with_the_appearance );

}