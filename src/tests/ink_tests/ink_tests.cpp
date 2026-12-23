#include "tests/ink_tests/ink_tests.h"
#include "image/decoding/decoding.h"
#include "ink/painting/painting.h"
#include "ink/svg/svg.h"
#include "ink/words/words.h"
#include "jobs/pool/pool.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

bool tests::ink_draw ( check& report, const char* file, int32_t side, image::picture& out ) {

	stock::text why;
	bool fine = ink::svg_picture ( reinterpret_cast < const uint8_t* > ( file ), stock::length ( file ), side, out, why );

	return report.expect ( fine, fine ? "the drawing is read" : why.get ( ) );

}

bool tests::ink_is ( const image::picture& of, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue, int32_t alpha, int32_t slack ) {

	const uint8_t* at = of.row ( y ) + x * 4;
	const int32_t wanted [ 4 ] = { red, green, blue, alpha };

	for ( int32_t i = 0; i < 4; i++ )
		if ( ( alpha > 0 || i == 3 ) && stock::abs ( at [ i ] - wanted [ i ] ) > slack )
			return false;

	return true;

}

double tests::ink_area ( const image::picture& of ) {

	double total = 0.0;

	for ( int32_t y = 0; y < of.height; y++ )
		for ( int32_t x = 0; x < of.width; x++ )
			total += of.row ( y ) [ x * 4 + 3 ];

	return total / 255.0;

}

void tests::ink_reads_colors_every_way ( check& report ) {

	const char* words [ 10 ] = { "#f80", "#FF8800", "#ff8800ff", "rgb(255, 136, 0)", "rgb(100% 53.33% 0%)", "rgba(255,136,0,1)", "hsl(32, 100%, 50%)", "hsla(32deg 100% 50% / 100%)", " #F80 ", "rgb(255 136 0 / 1)" };

	for ( const char* each : words ) {

		ink::word_reader reader = ink::words_begin ( each );
		float out [ 4 ] = { };
		bool fine = ink::words_color ( reader, out );

		report.expect ( fine && stock::abs ( out [ 0 ] - 1.0f ) < 0.003f && stock::abs ( out [ 1 ] - 0.5333f ) < 0.003f && out [ 2 ] < 0.003f && out [ 3 ] == 1.0f, each );

	}

	ink::word_reader named = ink::words_begin ( "RebeccaPurple" );
	ink::word_reader wrong = ink::words_begin ( "mudge" );
	ink::word_reader clear = ink::words_begin ( "transparent" );
	float out [ 4 ] = { };

	report.expect ( ink::words_color ( named, out ) && stock::round_to_int32 ( out [ 0 ] * 255.0f ) == 0x66 && stock::round_to_int32 ( out [ 2 ] * 255.0f ) == 0x99, "colors are known by name in any case" );
	report.expect ( !ink::words_color ( wrong, out ), "a name that is no color is refused" );
	report.expect ( ink::words_color ( clear, out ) && out [ 3 ] == 0.0f, "transparent is clear" );

}

void tests::ink_reads_paths_every_way ( check& report ) {

	const char* same [ 5 ] = { "M10 10H50V50H10Z", "m10,10 h40 v40 h-40 z", "M10 10 50 10 50 50 10 50z", "m10 10 40 0 0 40-40 0Z", "M1e1,10L5e1.1e2L50 50L10 50Z" };

	for ( const char* each : same ) {

		ink::path line;
		bool read = ink::words_path ( each, line );
		double area = stock::abs ( fonts::outline_area ( line.shape ) );

		report.expect ( read && stock::abs ( area - 1600.0 ) < 1.0, stock::writer ( ).add ( each ).add ( " covers " ).number ( stock::round_to_int32 ( area ) ).get ( ) );

	}

	ink::path bent;
	ink::path arc;
	ink::path packed;

	ink::words_path ( "M10 30A20 20 0 1 1 50 30A20 20 0 1 1 10 30Z", arc );
	ink::words_path ( "M10 30a20 20 0 1140 0a20 20 0 11-40 0z", packed );
	ink::words_path ( "M10 10C20 10 40 10 50 10S50 40 50 50Q30 50 10 50T10 10", bent );
	report.expect ( stock::abs ( stock::abs ( fonts::outline_area ( bent.shape ) ) - 1971.667 ) < 1.0, "smooth curves turn on from the one before them" );
	report.expect ( stock::abs ( stock::abs ( fonts::outline_area ( arc.shape ) ) - 1256.637 ) < 1.0, "two arcs make a circle" );
	report.expect ( stock::abs ( stock::abs ( fonts::outline_area ( packed.shape ) ) - 1256.637 ) < 1.0, "an arc's flags may stand without spaces" );

	ink::path broken;

	report.expect ( !ink::words_path ( "M10 10H50V50X9", broken ) && broken.shape.steps.count ( ) == 3, "a path with a mistake keeps what comes before it" );

}

void tests::ink_fills_by_both_rules ( check& report ) {

	image::picture around;
	image::picture odd;

	if ( !ink_draw ( report, "<svg width='64' height='64'><path fill='red' d='M4 4H60V60H4ZM20 20H44V44H20Z'/></svg>", 0, around ) || !ink_draw ( report, "<svg width='64' height='64'><path fill='red' fill-rule='evenodd' d='M4 4H60V60H4ZM20 20H44V44H20Z'/></svg>", 0, odd ) )
		return;

	report.expect ( ink_is ( around, 32, 32, 255, 0, 0, 255 ) && ink_is ( around, 8, 8, 255, 0, 0, 255 ) && ink_is ( around, 1, 1, 0, 0, 0, 0 ), "drawn the same way around, the inner box is filled" );
	report.expect ( ink_is ( odd, 32, 32, 0, 0, 0, 0 ) && ink_is ( odd, 8, 8, 255, 0, 0, 255 ), "with evenodd it is a hole" );

}

void tests::ink_covers_exact_areas ( check& report ) {

	image::picture half;
	image::picture disk;
	image::picture large;

	if ( !ink_draw ( report, "<svg width='64' height='64'><rect x='10.5' y='10.25' width='20' height='20'/></svg>", 0, half ) || !ink_draw ( report, "<svg width='64' height='64'><circle cx='32' cy='32' r='20'/></svg>", 0, disk ) || !ink_draw ( report, "<svg viewBox='0 0 64 64'><circle cx='32' cy='32' r='20'/></svg>", 256, large ) )
		return;

	report.expect ( ink_is ( half, 10, 20, 0, 0, 0, 128, 1 ) && ink_is ( half, 20, 10, 0, 0, 0, 191, 1 ), "an edge halfway through a pixel covers half of it" );
	report.expect ( stock::abs ( ink_area ( disk ) - 1256.637 ) < 4.0, "a disk covers its area" );
	report.expect ( large.width == 256 && stock::abs ( ink_area ( large ) - 1256.637 * 16.0 ) < 40.0, "and drawn four times as large, sixteen times that" );

}

void tests::ink_strokes_join_and_end_as_asked ( check& report ) {

	const char* joins [ 3 ] = { "miter", "round", "bevel" };
	const double areas [ 3 ] = { 700.0, 694.63, 687.5 };
	const char* caps [ 3 ] = { "butt", "round", "square" };
	const double ends [ 3 ] = { 400.0, 478.54, 500.0 };

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::text joined = stock::writer ( ).add ( "<svg width='64' height='64'><path fill='none' stroke='black' stroke-width='10' stroke-linejoin='" ).add ( joins [ i ] ).add ( "' d='M10 50V15H45'/></svg>" ).take ( );
		stock::text ended = stock::writer ( ).add ( "<svg width='64' height='64'><path fill='none' stroke='black' stroke-width='10' stroke-linecap='" ).add ( caps [ i ] ).add ( "' d='M12 30H52'/></svg>" ).take ( );
		image::picture one;
		image::picture two;

		if ( !ink_draw ( report, joined.get ( ), 0, one ) || !ink_draw ( report, ended.get ( ), 0, two ) )
			return;

		double area = ink_area ( one );
		double end = ink_area ( two );

		report.expect ( stock::abs ( area - areas [ i ] ) < 2.0, stock::writer ( ).add ( joins [ i ] ).add ( " joins cover " ).number ( stock::round_to_int32 ( area ) ).get ( ) );
		report.expect ( stock::abs ( end - ends [ i ] ) < 2.0, stock::writer ( ).add ( caps [ i ] ).add ( " ends cover " ).number ( stock::round_to_int32 ( end ) ).get ( ) );

	}

	image::picture ring;
	image::picture sharp;

	if ( !ink_draw ( report, "<svg width='64' height='64'><rect x='12' y='12' width='40' height='40' fill='none' stroke='blue' stroke-width='8'/></svg>", 0, ring ) || !ink_draw ( report, "<svg width='64' height='64'><path d='M10 40L50 38L10 36' fill='none' stroke='black' stroke-width='4'/></svg>", 0, sharp ) )
		return;

	report.expect ( ink_is ( ring, 9, 9, 0, 0, 255, 255 ) && ink_is ( ring, 32, 32, 0, 0, 0, 0 ) && stock::abs ( ink_area ( ring ) - 1280.0 ) < 1.0, "a closed line has corners all around" );
	report.expect ( ink_is ( sharp, 58, 38, 0, 0, 0, 0 ), "a corner sharper than the miter limit is cut off" );

}

void tests::ink_dashes_follow_the_line ( check& report ) {

	image::picture dashed;
	image::picture moved;

	if ( !ink_draw ( report, "<svg width='64' height='64'><path fill='none' stroke='black' stroke-width='4' stroke-dasharray='8' d='M0 32H64'/></svg>", 0, dashed ) || !ink_draw ( report, "<svg width='64' height='64'><path fill='none' stroke='black' stroke-width='4' stroke-dasharray='8 8' stroke-dashoffset='8' d='M0 32H64'/></svg>", 0, moved ) )
		return;

	report.expect ( ink_is ( dashed, 4, 32, 0, 0, 0, 255 ) && ink_is ( dashed, 12, 32, 0, 0, 0, 0 ) && ink_is ( dashed, 20, 32, 0, 0, 0, 255 ) && stock::abs ( ink_area ( dashed ) - 128.0 ) < 1.0, "one number is both the dash and the gap" );
	report.expect ( ink_is ( moved, 4, 32, 0, 0, 0, 0 ) && ink_is ( moved, 12, 32, 0, 0, 0, 255 ), "and the offset moves them" );

}

void tests::ink_gradients_run_and_repeat ( check& report ) {

	image::picture across;
	image::picture round;
	image::picture again;

	if ( !ink_draw ( report, "<svg width='64' height='64'><defs><linearGradient id='a'><stop offset='0' stop-color='#000'/><stop offset='1' stop-color='#fff'/></linearGradient></defs><rect width='64' height='64' fill='url(#a)'/></svg>", 0, across ) )
		return;

	if ( !ink_draw ( report, "<svg width='64' height='64' xmlns:xlink='x'><linearGradient id='s'><stop offset='0' stop-color='red'/><stop offset='100%' stop-color='blue' stop-opacity='0'/></linearGradient><radialGradient id='a' xlink:href='#s' gradientUnits='userSpaceOnUse' cx='32' cy='32' r='32'/><rect width='64' height='64' fill='url(#a)'/></svg>", 0, round ) )
		return;

	if ( !ink_draw ( report, "<svg width='64' height='64'><linearGradient id='a' spreadMethod='reflect' gradientUnits='userSpaceOnUse' x1='0' x2='16'><stop offset='0' stop-color='#000'/><stop offset='1' stop-color='#fff'/></linearGradient><rect width='64' height='64' fill='url(#a)'/></svg>", 0, again ) )
		return;

	report.expect ( ink_is ( across, 0, 5, 2, 2, 2, 255 ) && ink_is ( across, 32, 40, 129, 129, 129, 255 ) && ink_is ( across, 63, 5, 253, 253, 253, 255 ), "a gradient runs across what it fills" );
	report.expect ( ink_is ( round, 32, 32, 249, 0, 6, 249, 4 ) && ink_is ( round, 0, 0, 0, 0, 0, 0 ), "a round one runs out from its middle, with stops from another" );
	report.expect ( ink_is ( again, 15, 0, 247, 247, 247, 255 ) && ink_is ( again, 16, 0, 247, 247, 247, 255 ) && ink_is ( again, 31, 0, 8, 8, 8, 255 ), "reflect runs back and forth" );

}

void tests::ink_groups_fade_as_one ( check& report ) {

	image::picture one;

	if ( !ink_draw ( report, "<svg width='64' height='64'><g opacity='.5'><rect width='40' height='40' fill='red'/><rect x='20' y='20' width='40' height='40' fill='blue'/></g><rect y='50' width='10' height='10' fill='lime' opacity='50%'/></svg>", 0, one ) )
		return;

	report.expect ( ink_is ( one, 10, 10, 255, 0, 0, 128 ) && ink_is ( one, 30, 30, 0, 0, 255, 128 ), "where two shapes of a faded group overlap only the upper one shows" );
	report.expect ( ink_is ( one, 5, 55, 0, 255, 0, 128 ), "a single shape fades too" );

}

void tests::ink_clips_and_copies ( check& report ) {

	image::picture one;
	image::picture two;

	if ( !ink_draw ( report, "<svg width='64' height='64'><clipPath id='c'><circle cx='32' cy='32' r='16'/></clipPath><g clip-path='url(#c)'><rect width='64' height='64' fill='red'/></g></svg>", 0, one ) )
		return;

	if ( !ink_draw ( report, "<svg width='64' height='64'><defs><g id='h'><rect width='8' height='8'/></g><symbol id='s' viewBox='0 0 2 2'><rect width='1' height='2'/></symbol></defs><use href='#h' x='10' y='20' fill='lime'/><use href='#h' transform='translate(40 40) scale(2)' fill='blue'/><use href='#s' x='40' width='20' height='20' fill='red'/></svg>", 0, two ) )
		return;

	report.expect ( ink_is ( one, 32, 32, 255, 0, 0, 255 ) && ink_is ( one, 5, 5, 0, 0, 0, 0 ) && stock::abs ( ink_area ( one ) - 804.25 ) < 4.0, "a clip leaves what is inside its shape" );
	report.expect ( ink_is ( two, 14, 24, 0, 255, 0, 255 ) && ink_is ( two, 50, 50, 0, 0, 255, 255 ) && ink_is ( two, 58, 58, 0, 0, 0, 0 ), "a copy takes its own place, size and color" );
	report.expect ( ink_is ( two, 45, 10, 255, 0, 0, 255 ) && ink_is ( two, 55, 10, 0, 0, 0, 0 ), "and a symbol fits the box it is given" );

}

void tests::ink_styles_win_in_order ( check& report ) {

	image::picture one;

	if ( !ink_draw ( report, "<svg width='64' height='64'><style>/* two */ rect { fill: red } .b, .c { fill : blue; } #d{fill:lime}</style><rect width='16' height='16' fill='black'/><rect class='a b' x='16' width='16' height='16'/><rect class='b' id='d' x='32' width='16' height='16'/><rect class='b' id='d' style='fill-opacity:1;fill:white' x='48' width='16' height='16'/></svg>", 0, one ) )
		return;

	report.expect ( ink_is ( one, 8, 8, 255, 0, 0, 255 ) && ink_is ( one, 24, 8, 0, 0, 255, 255 ) && ink_is ( one, 40, 8, 0, 255, 0, 255 ) && ink_is ( one, 56, 8, 255, 255, 255, 255 ), "a kind's style wins over an attribute, a class over a kind, an id over a class and the shape's own style over all" );

}

void tests::ink_is_the_same_on_every_worker_count ( check& report ) {

	const char* file = "<svg viewBox='0 0 100 100'><linearGradient id='a' x2='1' y2='1'><stop offset='0' stop-color='gold'/><stop offset='1' stop-color='navy'/></linearGradient><g opacity='.7'><circle cx='50' cy='50' r='45' fill='url(#a)' stroke='black' stroke-width='3' stroke-dasharray='7 3'/></g></svg>";
	ink::drawing read;
	stock::text why;
	stock::list < uint8_t > alone;
	stock::list < uint8_t > shared;
	jobs::pool on;

	if ( !report.expect ( ink::svg_read ( reinterpret_cast < const uint8_t* > ( file ), stock::length ( file ), read, why ), why.empty ( ) ? "the drawing is read" : why.get ( ) ) )
		return;

	alone.resize ( 700 * 700 * 4 );
	shared.resize ( 700 * 700 * 4 );
	on.start ( 4 );
	ink::painting_run ( read, 700, 700, alone.data ( ) );
	ink::painting_run ( read, 700, 700, shared.data ( ), &on );
	on.stop ( );
	report.expect ( stock::bytes_equal ( alone.data ( ), shared.data ( ), alone.count ( ) ), "drawn by one or by four, every byte is the same" );

}

void tests::ink_says_what_is_wrong_or_left_out ( check& report ) {

	const char* noted = "<svg width='64' height='64'><text x='1'>hi</text><rect width='9' height='9' filter='url(#f)'/><image/></svg>";
	const char* open = "<svg width='64' height='64'><rect>";
	const char* flat = "<svg width='0' height='64'/>";
	ink::drawing read;
	stock::text why;

	report.expect ( ink::svg_read ( reinterpret_cast < const uint8_t* > ( noted ), stock::length ( noted ), read, why ) && read.left_out.count ( ) == 3 && read.left_out.has ( stock::text ( "text" ) ) && read.left_out.has ( stock::text ( "filters" ) ) && read.items.count ( ) == 1, "what is not drawn is named, and the rest is drawn" );
	report.expect ( !ink::svg_read ( reinterpret_cast < const uint8_t* > ( open ), stock::length ( open ), read, why ) && why.starts ( "the drawing cannot be read: line 1: " ), why.get ( ) );
	report.expect ( !ink::svg_read ( reinterpret_cast < const uint8_t* > ( flat ), stock::length ( flat ), read, why ), why.get ( ) );

	image::picture out;

	report.expect ( image::decoding_sniff ( reinterpret_cast < const uint8_t* > ( noted ), stock::length ( noted ) ) == image::decoding_kind::SVG && image::decoding_read ( reinterpret_cast < const uint8_t* > ( noted ), stock::length ( noted ), nullptr, out, why ) && out.width == 64, "a drawing is read wherever a picture is" );

}

void tests::ink_survives_damage ( check& report ) {

	const char* good = "<svg viewBox='0 0 64 64'><style>.a{fill:red;stroke:#123}</style><defs><radialGradient id='g' fx='.2'><stop offset='.1' stop-color='red'/><stop offset='.9'/></radialGradient><clipPath id='c'><path d='M0 0L64 9V64z'/></clipPath></defs><g clip-path='url(#c)' transform='rotate(12 3 4) scale(1.2)'><path class='a' d='M4 4c9 9 3-4 40 3s9 9 4 30q-9-4-9-9t4-4a9 4 30 1 0 9 9z' stroke-dasharray='3 1 2'/><use href='#u'/><ellipse id='u' cx='30' cy='30' rx='9' ry='4' fill='url(#g)'/></g></svg>";
	stock::random_state chance = stock::random_seeded ( 77 );
	int32_t size = stock::length ( good );
	int32_t read = 0;

	for ( int32_t i = 0; i < 400; i++ ) {

		stock::list < uint8_t > bytes;
		image::picture out;
		stock::text why;

		bytes.add ( reinterpret_cast < const uint8_t* > ( good ), size );

		for ( int32_t k = 0; k < 1 + i % 4; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( size ) ) ) ] = static_cast < uint8_t > ( 32 + stock::random_below ( chance, 95 ) );

		read += ink::svg_picture ( bytes.data ( ), bytes.count ( ), INK_TEST_SIDE, out, why ) ? 1 : 0;

	}

	report.expect ( read > 50, stock::writer ( ).add ( "of 400 damaged files " ).number ( read ).add ( " still draw something, and none stops the reader" ).get ( ) );

}

void tests::ink_tests ( suite& into ) {

	into.add ( "ink_reads_colors_every_way", ink_reads_colors_every_way );
	into.add ( "ink_reads_paths_every_way", ink_reads_paths_every_way );
	into.add ( "ink_fills_by_both_rules", ink_fills_by_both_rules );
	into.add ( "ink_covers_exact_areas", ink_covers_exact_areas );
	into.add ( "ink_strokes_join_and_end_as_asked", ink_strokes_join_and_end_as_asked );
	into.add ( "ink_dashes_follow_the_line", ink_dashes_follow_the_line );
	into.add ( "ink_gradients_run_and_repeat", ink_gradients_run_and_repeat );
	into.add ( "ink_groups_fade_as_one", ink_groups_fade_as_one );
	into.add ( "ink_clips_and_copies", ink_clips_and_copies );
	into.add ( "ink_styles_win_in_order", ink_styles_win_in_order );
	into.add ( "ink_is_the_same_on_every_worker_count", ink_is_the_same_on_every_worker_count );
	into.add ( "ink_says_what_is_wrong_or_left_out", ink_says_what_is_wrong_or_left_out );
	into.add ( "ink_survives_damage", ink_survives_damage );

}