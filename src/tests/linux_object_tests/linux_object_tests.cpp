#include "tests/linux_object_tests/linux_object_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/build/tools/tools.h"
#include "code/compile/command/command.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/runtime/runtime.h"
#include "os/files/files/files.h"
#include "os/process/spawn/spawn.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

bool tests::linux_object_reread ( const code::coff_object& from, code::coff_object& out, check& report ) {

	stock::list < uint8_t > bytes;
	stock::writer why;

	code::elf_object_write ( from, bytes );
	return report.expect ( code::elf_object_read ( bytes.data ( ), bytes.count ( ), "again.o", out, why ), why.get ( ) );

}

bool tests::linux_object_run ( const stock::text& program, int32_t expected, check& report ) {

	os::process child;
	os::spawn_settings settings;

	settings.program = program;
	return report.expect ( child.start ( settings ) && child.wait ( SUITE_PATIENCE ), "the program runs and ends" ) && report.same ( child.exit_code ( ), expected, "both compilers' code found each other's functions and data" );

}

void tests::linux_objects_link_to_the_same_program ( check& report ) {

	const char* letters [ 2 ] = {
		"template < typename kind > kind twice ( kind a ) { return a * 2; }\n"
		"struct shape { virtual int sides ( ) { return 0; } };\n"
		"struct square : shape { int sides ( ) override { return 4; } };\n"
		"extern thread_local int own;\n"
		"extern int zeroed [ 5000 ];\n"
		"extern \"C\" __declspec ( dllexport ) int shown = twice ( 4 );\n"
		"int made ( );\n"
		"int started = made ( );\n"
		"square kept;\n"
		"extern \"C\" int _start ( ) { return own + zeroed [ 2 ] + kept.sides ( ) + twice ( started ); }\n",
		"template < typename kind > kind twice ( kind a ) { return a * 2; }\n"
		"extern const char* const words [ 2 ] = { \"first\", \"second\" };\n"
		"thread_local int own = 5;\n"
		"int zeroed [ 5000 ];\n"
		"int made ( ) { return twice ( 3 ) + words [ 1 ] [ 2 ]; }\n"
	};
	stock::list < code::coff_object > direct;
	stock::list < code::coff_object > through;
	stock::list < uint8_t > images [ 2 ];
	code::coff_object runtime;
	code::link_options options;
	code::problems problems;

	options.system = os::system_kind::LINUX;
	options.kind = code::link_kind::EXECUTABLE;
	options.entry = stock::text ( "_start" );

	if ( !report.expect ( code::runtime_make ( options, runtime, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	for ( const char* one : letters ) {

		if ( !link_compile ( one, "part.cpp", direct.emplace ( ), report, os::system_kind::LINUX ) || !linux_object_reread ( direct.back ( ), through.emplace ( ), report ) )
			return;

	}

	if ( report.expect ( code::link_image ( direct, options, images [ 0 ], problems ) && code::link_image ( through, options, images [ 1 ], problems ), link_problems_text ( problems ).get ( ) ) )
		report.expect ( images [ 0 ].count ( ) == images [ 1 ].count ( ) && stock::bytes_equal ( images [ 0 ].data ( ), images [ 1 ].data ( ), images [ 0 ].count ( ) ), "a program linked from written objects has the bytes of one made in one command" );

	options.system = os::system_kind::WINDOWS;
	report.expect ( !code::link_image ( through, options, images [ 1 ], problems ) && link_problems_text ( problems ).find ( "again.o is an object for Linux, not for the system this is linked for" ) >= 0, "an object for one system is refused in a program for the other" );

}

void tests::linux_objects_choose_one_definition ( check& report ) {

	stock::list < code::coff_object > objects;
	code::link_options options;
	code::problems problems;
	stock::list < uint8_t > image;
	int32_t kept = 0;

	for ( int32_t i = 0; i < 2; i++ ) {

		code::coff_object made;
		int32_t section = code::coff_add_section ( made, ".text$mn", COFF_CODE | COFF_EXECUTE | COFF_READ, 16 );
		int32_t inside = code::coff_add_symbol ( made, stock::text ( "inside" ), section, 0, COFF_STORAGE_STATIC );
		int32_t weak = code::coff_add_symbol ( made, stock::text ( "chosen" ), i == 0 ? COFF_UNDEFINED : section, 0, i == 0 ? COFF_STORAGE_WEAK_EXTERNAL : COFF_STORAGE_EXTERNAL );

		made.system = os::system_kind::LINUX;
		made.symbols [ weak ].fallback = i == 0 ? inside : -1;
		made.sections [ section - 1 ].bytes.fill ( 16, static_cast < uint8_t > ( 0xB0 + i ) );
		made.sections [ section - 1 ].size = 16;

		if ( i == 0 ) {

			int32_t table = code::coff_add_section ( made, ".data", COFF_INITIALIZED | COFF_READ | COFF_WRITE, 8 );
			code::coff_relocation moved;

			moved.symbol = weak;
			moved.kind = COFF_AMD64_ADDR64;
			made.sections [ table - 1 ].bytes.fill ( 8, 0 );
			made.sections [ table - 1 ].size = 8;
			made.sections [ table - 1 ].relocations.push ( moved );

		}

		if ( !linux_object_reread ( made, objects.emplace ( ), report ) )
			return;

	}

	options.system = os::system_kind::LINUX;
	options.kind = code::link_kind::EXECUTABLE;
	options.entry = stock::text ( "chosen" );

	if ( !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	int64_t entry = static_cast < int64_t > ( code::coff_get64 ( image.data ( ) + 24 ) );

	report.same ( image [ static_cast < int32_t > ( entry ) ], 0xB1, "a full definition wins over a weak one in an earlier object" );

	for ( int32_t i = 0; i + 8 <= image.count ( ); i += 8 )
		kept += code::coff_get64 ( image.data ( ) + i ) == static_cast < uint64_t > ( entry ) ? 1 : 0;

	report.expect ( kept >= 2, "and the earlier object's table points to it" );

}

void tests::linux_objects_survive_damage ( check& report ) {

	code::coff_object made;
	const char* letters =
		"int table [ 3 ] = { 1, 2, 3 };\n"
		"int* middle = &table [ 1 ];\n"
		"thread_local int own = 4;\n"
		"inline int twice ( int x ) { return x * 2; }\n"
		"extern \"C\" int _start ( ) { return twice ( *middle ) + own; }\n";

	if ( !link_compile ( letters, "damaged.cpp", made, report, os::system_kind::LINUX ) )
		return;

	stock::list < uint8_t > clean;
	stock::random_state random = stock::random_seeded ( 78 );
	int32_t read = 0;
	int32_t linked = 0;

	code::elf_object_write ( made, clean );

	for ( int32_t round = 0; round < 2000; round++ ) {

		stock::list < uint8_t > bytes = clean;
		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( random, 6 ) );

		for ( int32_t c = 0; c < changes; c++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		if ( round % 10 == 9 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		stock::list < code::coff_object > objects;
		stock::writer why;

		if ( !code::elf_object_read ( bytes.data ( ), bytes.count ( ), "damaged.o", objects.emplace ( ), why ) ) {

			report.expect ( !why.empty ( ), "a refused object says why" );
			continue;

		}

		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		read++;
		options.system = os::system_kind::LINUX;
		options.kind = code::link_kind::EXECUTABLE;
		options.entry = stock::text ( "_start" );
		linked += code::link_image ( objects, options, image, problems ) ? 1 : 0;

	}

	report.expect ( read > 0 && linked > 0 && read < 2000, stock::writer ( ).add ( "2000 damaged objects end without a crash; " ).number ( read ).add ( " still read and " ).number ( linked ).add ( " still linked" ).get ( ) );

}

void tests::linux_objects_mix_with_those_of_clang ( check& report ) {

	code::toolset tools;

	if ( os::system_now ( ) != os::system_kind::LINUX || !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "this needs Linux with clang" );
		return;

	}

	const char* theirs =
		"extern \"C\" {\n"
		"struct point { int x, y, z; };\n"
		"int ours_add ( int a, int b );\n"
		"extern int ours_count;\n"
		"extern __thread int ours_own;\n"
		"__thread int theirs_own = 30;\n"
		"__attribute__ ( ( weak ) ) int chosen ( ) { return 1; }\n"
		"__attribute__ ( ( weak ) ) int absent ( );\n"
		"inline int same ( int a ) { return a; }\n"
		"inline int square ( int a ) { return a * a; }\n"
		"int ( *const steps [ 2 ] ) ( int ) = { same, square };\n"
		"int theirs_total ( int a ) { ours_own += 1; ours_count += a; return ours_add ( steps [ a & 1 ] ( a ), ours_count ) + ours_own + theirs_own; }\n"
		"int theirs_absent ( ) { return absent ? 1 : 2; }\n"
		"const char* theirs_word ( ) { return \"word\"; }\n"
		"point theirs_move ( point p, double by ) { return { int ( p.x * by ), int ( p.y * by ), int ( p.z * by ) }; }\n"
		"}\n";
	const char* ours =
		"extern \"C\" {\n"
		"struct point { int x, y, z; };\n"
		"int theirs_total ( int a );\n"
		"int theirs_absent ( );\n"
		"const char* theirs_word ( );\n"
		"point theirs_move ( point p, double by );\n"
		"int chosen ( ) { return 2; }\n"
		"int ours_add ( int a, int b ) { return a + b; }\n"
		"int ours_count = 5;\n"
		"thread_local int ours_own = 7;\n"
		"}\n"
		"int main ( ) {\n"
		"	point moved = theirs_move ( { 1, 2, 3 }, 2.5 );\n"
		"	return theirs_total ( 3 ) + moved.x + moved.y + moved.z + theirs_absent ( ) + chosen ( ) + ( theirs_word ( ) [ 1 ] == 'o' );\n"
		"}\n";
	stock::text folder;
	stock::text object;

	if ( !files_scratch ( report, folder ) )
		return;

	code::command_options options;
	stock::text source = files_in ( folder, "ours.cpp" );
	stock::writer printed;

	os::file_save ( source, ours, stock::length ( ours ) );
	options.sources.push ( source );
	options.output = files_in ( folder, "ours.o" );
	options.compile_only = true;

	if ( link_compile_with_clang ( tools, folder, theirs, object, report, os::system_kind::LINUX ) && report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) ) {

		code::command_options linking;
		os::process clang;
		os::spawn_settings settings;

		linking.objects.push ( options.output );
		linking.objects.push ( object );
		linking.output = files_in ( folder, "by_lathe" );

		if ( report.expect ( code::command_run ( linking, printed ) == 0, printed.get ( ) ) )
			linux_object_run ( linking.output, 74, report );

		settings.program = tools.clang;
		settings.arguments.push ( options.output );
		settings.arguments.push ( object );
		settings.arguments.push ( stock::text ( "-o" ) );
		settings.arguments.push ( files_in ( folder, "by_system" ) );

		if ( report.expect ( clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0, clang.error_text ( ).get ( ) ) )
			linux_object_run ( files_in ( folder, "by_system" ), 74, report );

	}

	files_clean ( report, folder );

}

void tests::linux_object_tests ( suite& into ) {

	into.add ( "linux_objects_link_to_the_same_program", linux_objects_link_to_the_same_program );
	into.add ( "linux_objects_choose_one_definition", linux_objects_choose_one_definition );
	into.add ( "linux_objects_survive_damage", linux_objects_survive_damage );
	into.add ( "linux_objects_mix_with_those_of_clang", linux_objects_mix_with_those_of_clang );

}