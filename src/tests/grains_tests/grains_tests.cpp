#include "tests/grains_tests/grains_tests.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::grains_start ( grains_bench& bench, int32_t width, int32_t height ) {

	stock::text why;

	if ( !sim::kinds_parse ( sim::kinds_starter, stock::length ( sim::kinds_starter ), bench.kit, why ) )
		return false;

	bench.rules = sim::falling_compile ( bench.kit, GRAINS_TESTS_FINE, GRAINS_TESTS_GRAVITY, GRAINS_TESTS_RATE );
	bench.bytes.resize ( static_cast < int32_t > ( sim::falling_bytes ( width, height ) ) );
	sim::falling_clear ( bench.bytes.data ( ), width, height );

	return sim::falling_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.field );

}

uint32_t tests::grains_kind ( const grains_bench& bench, const char* name ) {

	return static_cast < uint32_t > ( sim::kinds_find ( bench.kit, stock::text ( name ) ) );

}

void tests::grains_fill ( grains_bench& bench, int32_t x, int32_t y, int32_t width, int32_t height, const char* name ) {

	for ( int32_t cy = y; cy < y + height; cy++ ) {

		for ( int32_t cx = x; cx < x + width; cx++ ) {

			bench.field.cells [ cy * bench.field.width + cx ] = sim::falling_fresh ( bench.rules, grains_kind ( bench, name ), sim::falling_random ( 0, cx, cy ) );
			sim::falling_wake ( bench.field, cx, cy );

		}

	}

}

int32_t tests::grains_run ( grains_bench& bench, int32_t steps, jobs::pool* on ) {

	int32_t ran = 0;

	while ( ran < steps && sim::falling_step ( bench.bytes.data ( ), bench.bytes.count ( ), bench.rules, on ) )
		ran++;

	return ran;

}

int32_t tests::grains_count ( const grains_bench& bench, const char* name ) {

	return sim::falling_kinds_count ( bench.field, grains_kind ( bench, name ) );

}

int32_t tests::grains_top ( const grains_bench& bench, int32_t x, const char* name ) {

	for ( int32_t y = bench.field.height - 1; y >= 0; y-- )
		if ( ( bench.field.cells [ y * bench.field.width + x ] & FALLING_KIND ) == grains_kind ( bench, name ) )
			return y;

	return -1;

}

void tests::grains_mixture ( grains_bench& bench ) {

	int32_t w = bench.field.width;
	int32_t h = bench.field.height;

	grains_fill ( bench, 0, 0, w, h / 16, "stone" );
	grains_fill ( bench, w / 8, h / 16, w / 16, h / 4, "wood" );
	grains_fill ( bench, w / 4, h / 2, w / 8, h / 4, "sand" );
	grains_fill ( bench, w / 2, h / 4, w / 4, h / 4, "water" );
	grains_fill ( bench, w / 2, h / 2, w / 8, h / 8, "oil" );
	grains_fill ( bench, w * 3 / 4, h / 2, w / 16, h / 8, "lava" );
	grains_fill ( bench, w / 16, h * 3 / 4, w / 16, h / 16, "acid" );
	grains_fill ( bench, w / 8, h / 16 + h / 4, w / 16, 2, "fire" );

}

void tests::grains_kits_read ( check& report ) {

	sim::grain_kit kit;
	sim::grain_kit refused;
	stock::text why;
	bool read = sim::kinds_parse ( sim::kinds_starter, stock::length ( sim::kinds_starter ), kit, why );

	if ( !report.expect ( read, why.get ( ) ) )
		return;

	int32_t water = sim::kinds_find ( kit, stock::text ( "water" ) );
	int32_t fire = sim::kinds_find ( kit, stock::text ( "fire" ) );

	report.expect ( kit.kinds.count ( ) == 11 && kit.meetings.count ( ) == 7 && water == 4 && kit.kinds [ water ].form == sim::kind_form::LIQUID && kit.kinds [ water ].flow == 4.0f, "air, the ten kinds in order and the seven meetings" );
	report.expect ( kit.kinds [ fire ].life_least == 0.2f && kit.kinds [ fire ].life_most == 0.6f && kit.kinds [ fire ].becomes == "smoke" && kit.kinds [ fire ].colors.count ( ) == 2, "a kind's life, what it becomes and its colors" );

	const char* const wrong [ ] [ 2 ] = {
		{ "lathe grains 2\n", "does not start" },
		{ "lathe grains 1\nweight 4\n", "line 2" },
		{ "lathe grains 1\nkind \"a\" solid\ncolors \"#112233\"\nheavy 3\n", "line 4" },
		{ "lathe grains 1\nkind \"a\" solid\n", "colors" },
		{ "lathe grains 1\nkind \"a\" solid\ncolors \"#112233\"\nbecomes \"b\"\n", "b, which is not a kind" },
		{ "lathe grains 1\nkind \"a\" solid\ncolors \"#112233\"\nkind \"a\" gas\ncolors \"#112233\"\n", "two kinds" },
		{ "lathe grains 1\nkind \"a\" solid\ncolors \"#112233\"\nmeet \"a\" \"mud\" makes \"a\" \"a\" time 1\n", "mud" }
	};

	for ( const char* const* one : wrong )
		report.expect ( !sim::kinds_parse ( one [ 0 ], stock::length ( one [ 0 ] ), refused, why ) && why.find ( one [ 1 ] ) >= 0, stock::writer ( ).add ( "refused, naming " ).add ( one [ 1 ] ).add ( ": " ).add ( why ).get ( ) );

}

void tests::grains_pile_and_level ( check& report ) {

	grains_bench sand;
	grains_bench water;

	if ( !report.expect ( grains_start ( sand, 200, 120 ) && grains_start ( water, 200, 120 ), "the fields open" ) )
		return;

	grains_fill ( sand, 95, 10, 10, 100, "sand" );

	int32_t steps = grains_run ( sand, 2000, nullptr );
	int32_t top = grains_top ( sand, 100, "sand" );
	int32_t steepest = 0;

	for ( int32_t x = 1; x < 200; x++ )
		steepest = stock::max ( steepest, stock::abs ( grains_top ( sand, x, "sand" ) - grains_top ( sand, x - 1, "sand" ) ) );

	report.expect ( steps < 2000 && sim::falling_awake ( sand.field ) == 0, "a column of sand falls and comes to rest" );
	report.same ( grains_count ( sand, "sand" ), 1000, "with every grain kept" );
	report.expect ( steepest <= 1 && top >= 28 && top <= 33, stock::writer ( ).add ( "in a pile with slopes of one grain a column, about the root of 1000 high: " ).number ( top + 1 ).add ( " high, steps of " ).number ( steepest ).get ( ) );

	grains_fill ( water, 0, 0, 40, 100, "water" );
	steps = grains_run ( water, 6000, nullptr );

	int32_t low = 200;
	int32_t high = 0;

	for ( int32_t x = 0; x < 200; x++ ) {

		low = stock::min ( low, grains_top ( water, x, "water" ) );
		high = stock::max ( high, grains_top ( water, x, "water" ) );

	}

	report.expect ( steps < 6000, stock::writer ( ).add ( "a column of water at one end comes to rest too, after " ).number ( steps ).add ( " steps" ).get ( ) );
	report.same ( grains_count ( water, "water" ), 4000, "with all of it kept" );
	report.expect ( low >= 18 && high <= 20, stock::writer ( ).add ( "spread level over the whole floor, 20 deep: from " ).number ( low + 1 ).add ( " to " ).number ( high + 1 ).get ( ) );

}

void tests::grains_sort_by_weight ( check& report ) {

	grains_bench bench;

	if ( !report.expect ( grains_start ( bench, 64, 96 ), "the field opens" ) )
		return;

	grains_fill ( bench, 0, 0, 64, 10, "oil" );
	grains_fill ( bench, 0, 10, 64, 10, "water" );
	grains_fill ( bench, 0, 20, 64, 10, "sand" );

	int32_t steps = grains_run ( bench, 6000, nullptr );
	int32_t right = 0;

	for ( int32_t y = 0; y < 30; y++ )
		for ( int32_t x = 0; x < 64; x++ )
			right += ( bench.field.cells [ y * 64 + x ] & FALLING_KIND ) == grains_kind ( bench, y < 10 ? "sand" : y < 20 ? "water" : "oil" ) ? 1 : 0;

	report.expect ( steps < 6000 && right > 30 * 64 * 97 / 100, stock::writer ( ).add ( "poured in the wrong order, sand sinks under water and oil rises over it: " ).number ( right ).add ( " of 1920 cells in their layer after " ).number ( steps ).add ( " steps" ).get ( ) );
	report.expect ( grains_count ( bench, "sand" ) == 640 && grains_count ( bench, "water" ) == 640 && grains_count ( bench, "oil" ) == 640, "none lost" );

}

void tests::grains_meet_as_the_kit_says ( check& report ) {

	grains_bench burning;
	grains_bench cooling;
	grains_bench eating;

	if ( !report.expect ( grains_start ( burning, 80, 80 ) && grains_start ( cooling, 80, 80 ) && grains_start ( eating, 80, 80 ), "the fields open" ) )
		return;

	grains_fill ( burning, 20, 0, 40, 20, "wood" );
	grains_fill ( burning, 38, 20, 4, 1, "fire" );
	grains_run ( burning, 3600, nullptr );
	report.expect ( grains_count ( burning, "wood" ) < 400 && grains_count ( burning, "fire" ) == 0 && grains_count ( burning, "smoke" ) == 0, stock::writer ( ).add ( "fire spreads through wood and goes out when it has nothing left to burn beside it: " ).number ( grains_count ( burning, "wood" ) ).add ( " of 800 left" ).get ( ) );

	grains_fill ( cooling, 0, 0, 80, 4, "water" );
	grains_fill ( cooling, 36, 30, 8, 8, "lava" );
	grains_run ( cooling, 3600, nullptr );

	int32_t stone = grains_count ( cooling, "stone" );

	report.expect ( stone > 0 && stone + grains_count ( cooling, "lava" ) == 64, "each lava cell that meets water becomes one of stone" );
	report.same ( grains_count ( cooling, "water" ) + grains_count ( cooling, "steam" ), 320, "and each such water cell steam, which rains back" );

	grains_fill ( eating, 0, 0, 80, 20, "stone" );
	grains_fill ( eating, 38, 20, 4, 10, "acid" );
	grains_run ( eating, 3600, nullptr );
	report.expect ( grains_count ( eating, "acid" ) == 0 && grains_count ( eating, "stone" ) == 1560, stock::writer ( ).add ( "40 cells of acid eat 40 of stone and are used up: " ).number ( grains_count ( eating, "stone" ) ).add ( " of 1600 left" ).get ( ) );

}

void tests::grains_same_for_any_worker_count ( check& report ) {

	const int32_t sizes [ 4 ] = { 0, 1, 3, 8 };
	uint64_t first = 0;

	for ( int32_t size : sizes ) {

		grains_bench bench;
		jobs::pool pool;

		if ( size > 0 )
			pool.start ( size );

		if ( !report.expect ( grains_start ( bench, 512, 384 ), "the field opens" ) )
			return;

		grains_mixture ( bench );
		grains_run ( bench, 600, size > 0 ? &pool : nullptr );

		uint64_t hash = stock::hash_bytes ( bench.bytes.data ( ), bench.bytes.count ( ), 0 );

		if ( size == 0 )
			first = hash;

		report.expect ( hash == first, stock::writer ( ).number ( size ).add ( " workers end in the same cells as none: " ).hex ( hash, 16 ).get ( ) );
		pool.stop ( );

	}

	report.same ( stock::text ( stock::writer ( ).hex ( first, 16 ).get ( ) ), "dc0f896ea33420e5", "and the same on every system and build" );

}

void tests::grains_two_million_within_budget ( check& report ) {

	grains_bench bench;
	jobs::pool pool;
	stock::list < int64_t > times;

	if ( !report.expect ( grains_start ( bench, 2048, 1024 ) && pool.start ( ), "the field and the workers start" ) )
		return;

	for ( int32_t y = 0; y < 1024; y++ )
		for ( int32_t x = 0; x < 2048; x++ )
			bench.field.cells [ y * 2048 + x ] = sim::falling_fresh ( bench.rules, grains_kind ( bench, y % 64 < 24 ? "sand" : y % 64 < 48 ? "water" : "smoke" ), sim::falling_random ( 1, x, y ) );

	for ( int32_t i = 0; i < 40; i++ ) {

		for ( int32_t c = 0; c < bench.field.across * bench.field.up; c++ ) {

			uint8_t* rect = bench.field.rects + c * FALLING_RECT;

			rect [ 0 ] = 0;
			rect [ 1 ] = 0;
			rect [ 2 ] = FALLING_CHUNK;
			rect [ 3 ] = FALLING_CHUNK;

		}

		int64_t began = os::clock_now ( );

		sim::falling_step ( bench.bytes.data ( ), bench.bytes.count ( ), bench.rules, &pool );
		times.push ( os::clock_now ( ) - began );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

#if defined ( LATHE_CHECKS )
	double budget = 160.0;
#else
	double budget = 16.0;
#endif

	double median = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;
	stock::writer note;

	note.add ( "  2,097,152 awake grains step in " ).fixed ( median, 2 ).add ( " ms on " ).number ( pool.size ( ) ).add ( " workers\n" );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( median < budget, stock::writer ( ).add ( "a whole field of 2048 by 1024 awake steps within its budget: " ).fixed ( median, 2 ).add ( " ms" ).get ( ) );
	pool.stop ( );

}

void tests::grains_tests ( suite& into ) {

	into.add ( "grains_kits_read", grains_kits_read );
	into.add ( "grains_pile_and_level", grains_pile_and_level );
	into.add ( "grains_sort_by_weight", grains_sort_by_weight );
	into.add ( "grains_meet_as_the_kit_says", grains_meet_as_the_kit_says );
	into.add ( "grains_same_for_any_worker_count", grains_same_for_any_worker_count );
	into.add ( "grains_two_million_within_budget", grains_two_million_within_budget );

}