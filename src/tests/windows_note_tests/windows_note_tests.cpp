#include "tests/windows_note_tests/windows_note_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/link/linker/linker.h"
#include "code/compile/debug/codeview/codeview.h"
#include "code/compile/units/units.h"
#include "os/files/files/files.h"
#include "os/process/library/library.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

bool tests::windows_note_compile ( const char* letters, bool debug, bool optimize, code::coff_object& out, check& report ) {

	code::unit_settings settings;
	code::problems problems;

	settings.system = os::system_kind::WINDOWS;
	settings.folder = stock::text ( "C:/shop" );
	settings.debug = debug;
	settings.optimize = optimize;

	bool fine = code::units_compile_text ( "noted.cpp", letters, stock::length ( letters ), settings, out, problems );

	return report.expect ( fine, fine ? "the unit compiles" : link_problems_text ( problems ).get ( ) );

}

bool tests::windows_note_link ( const code::coff_object& object, stock::list < uint8_t >& image, stock::list < uint8_t >& notes, check& report ) {

	stock::list < code::coff_object > objects;
	code::link_options options;
	code::problems problems;

	objects.push ( object );
	options.default_libraries = false;
	options.exports.push ( stock::text ( "measure" ) );
	options.debug = true;
	options.notes = &notes;
	options.notes_path = stock::text ( "C:\\shop\\noted.pdb" );

	bool fine = code::link_image ( objects, options, image, problems );

	return report.expect ( fine, fine ? "the unit links" : link_problems_text ( problems ).get ( ) );

}

void tests::windows_notes_map_code_to_lines ( check& report ) {

	const char* letters =
		"int add ( int a, int b ) {\n"
		"	int sum = a;\n"
		"\n"
		"	while ( sum < 100 )\n"
		"		sum += b;\n"
		"\n"
		"	return sum;\n"
		"}\n";
	const uint32_t wanted [ 5 ] = { 1, 2, 4, 5, 7 };
	code::coff_object made;
	int32_t found = 0;

	if ( !windows_note_compile ( letters, true, false, made, report ) )
		return;

	for ( const code::coff_section& one : made.sections ) {

		int32_t at = 4;

		while ( one.name == ".debug$S" && at + 8 <= one.bytes.count ( ) ) {

			const uint8_t* part = one.bytes.data ( ) + at;
			int32_t size = static_cast < int32_t > ( code::coff_get32 ( part + 4 ) );

			at += 8 + ( ( size + 3 ) & ~3 );

			if ( code::coff_get32 ( part ) != CODEVIEW_LINES )
				continue;

			found++;

			if ( !report.same ( code::coff_get32 ( part + 24 ), 5, "five statements" ) )
				return;

			for ( int32_t i = 0; i < 5; i++ ) {

				const uint8_t* row = part + 32 + i * 8;

				report.same ( code::coff_get32 ( row + 4 ) & 0xFFFFFF, wanted [ i ], "the line of a statement" );
				report.expect ( i == 0 ? code::coff_get32 ( row ) == 0 : code::coff_get32 ( row ) > code::coff_get32 ( row - 8 ), "each statement's code follows the one before" );

			}

		}

	}

	report.same ( found, 1, "one function has lines" );

}

void tests::windows_notes_know_their_sources ( check& report ) {

	const char* letters = "int first ( ) {\r\n	return 1; \\\r\n}\r\n";
	uint8_t digest [ SHA256_SIZE ];
	code::coff_object made;
	int32_t found = 0;

	if ( !windows_note_compile ( letters, true, false, made, report ) )
		return;

	stock::sha256_of ( letters, stock::length ( letters ), digest );

	for ( const code::coff_section& one : made.sections )
		for ( int32_t at = 4; one.name == ".debug$S" && at + 8 <= one.bytes.count ( ); at += 8 + ( ( static_cast < int32_t > ( code::coff_get32 ( one.bytes.data ( ) + at + 4 ) ) + 3 ) & ~3 ) )
			if ( code::coff_get32 ( one.bytes.data ( ) + at ) == CODEVIEW_FILES )
				found += one.bytes [ at + 12 ] == SHA256_SIZE && one.bytes [ at + 13 ] == CODEVIEW_SHA256 && stock::bytes_equal ( one.bytes.data ( ) + at + 14, digest, SHA256_SIZE ) ? 1 : 0;

	report.same ( found, 1, "the unit carries the SHA-256 of its file as it is on disk" );

}

void tests::windows_notes_leave_the_code_alone ( check& report ) {

	const char* letters =
		"struct part { int size; double weight; };\n"
		"double total ( const part* parts, int count ) {\n"
		"	double sum = 0;\n"
		"	for ( int i = 0; i < count; i++ ) {\n"
		"		double one = parts [ i ].weight * parts [ i ].size;\n"
		"		sum += one;\n"
		"	}\n"
		"	return sum;\n"
		"}\n";
	code::coff_object plain;
	code::coff_object noted;

	if ( !windows_note_compile ( letters, false, true, plain, report ) || !windows_note_compile ( letters, true, true, noted, report ) )
		return;

	if ( !report.expect ( noted.sections.count ( ) > plain.sections.count ( ), "a unit that asks for them has more sections" ) )
		return;

	for ( int32_t i = 0; i < plain.sections.count ( ); i++ ) {

		const code::coff_section& a = plain.sections [ i ];
		const code::coff_section& b = noted.sections [ i ];

		report.expect ( a.name == b.name && a.bytes.count ( ) == b.bytes.count ( ) && stock::bytes_equal ( a.bytes.data ( ), b.bytes.data ( ), a.bytes.count ( ) ), "optimized code is the same with and without them" );

	}

	for ( const code::coff_section& one : plain.sections )
		report.expect ( !code::coff_is_note ( one ), "a unit that does not ask for them has none" );

}

void tests::windows_notes_belong_to_their_image ( check& report ) {

	const char* letters = "extern \"C\" int measure ( int size ) {\n	return size * 3;\n}\n";
	code::coff_object made;
	stock::list < uint8_t > image;
	stock::list < uint8_t > notes;
	stock::list < uint8_t > again;

	if ( !windows_note_compile ( letters, true, false, made, report ) || !windows_note_link ( made, image, again, report ) || !windows_note_link ( made, image, notes, report ) )
		return;

	uint32_t blocks = code::coff_get32 ( notes.data ( ) + 40 );
	const uint8_t* info = notes.data ( ) + 3 * 4096;
	int32_t mark = -1;

	for ( int32_t i = 0; i + 4 <= image.count ( ) && mark < 0; i += 4 )
		if ( code::coff_get32 ( image.data ( ) + i ) == 0x53445352 )
			mark = i;

	report.expect ( stock::equal ( reinterpret_cast < const char* > ( notes.data ( ) ), "Microsoft C/C++ MSF 7.00\r\n\x1A" "DS" ), "the file starts with its mark" );
	report.same ( static_cast < int64_t > ( blocks ) * 4096, notes.count ( ), "the file is as long as it says" );
	report.expect ( notes.count ( ) == again.count ( ) && stock::bytes_equal ( notes.data ( ), again.data ( ), notes.count ( ) ), "the same link writes the same file" );

	if ( !report.expect ( mark > 0, "the image names its debug information" ) )
		return;

	report.expect ( stock::bytes_equal ( image.data ( ) + mark + 4, info + 12, 16 ), "the image and the file carry the same identity" );
	report.expect ( stock::equal ( reinterpret_cast < const char* > ( image.data ( ) ) + mark + 24, "C:\\shop\\noted.pdb" ), "the image says where the file is" );

}

void tests::windows_notes_survive_damage ( check& report ) {

	const char* letters =
		"struct part { int size; virtual int twice ( ) { return size * 2; } };\n"
		"enum class kind { small, large };\n"
		"extern \"C\" int measure ( kind one ) { part made; made.size = one == kind::large ? 9 : 1; return made.twice ( ); }\n";
	code::coff_object made;
	stock::random_state random = stock::random_seeded ( 57 );
	int32_t linked = 0;

	if ( !windows_note_compile ( letters, true, false, made, report ) )
		return;

	for ( int32_t round = 0; round < 1500; round++ ) {

		stock::list < code::coff_object > objects;
		stock::list < uint8_t > image;
		stock::list < uint8_t > notes;
		code::link_options options;
		code::problems problems;

		objects.push ( made );

		for ( code::coff_section& one : objects [ 0 ].sections )
			for ( int32_t change = 0; change < 2 && code::coff_is_note ( one ); change++ )
				one.bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( one.bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		options.default_libraries = false;
		options.exports.push ( stock::text ( "measure" ) );
		options.debug = true;
		options.notes = &notes;
		options.notes_path = stock::text ( "C:\\shop\\noted.pdb" );
		linked += code::link_image ( objects, options, image, problems ) ? 1 : 0;

	}

	report.same ( linked, 1500, "damaged debug information does not stop a link" );

}

bool tests::windows_note_reader ( void* library, noted_reader& out ) {

	const char* names [ 11 ] = { "SymInitialize", "SymCleanup", "SymLoadModuleEx", "SymFromAddr", "SymFromName", "SymGetTypeFromName", "SymGetLineFromAddr64", "SymGetLineFromName64", "SymSetContext", "SymGetSourceFileChecksum", "SymEnumSymbols" };
	void* found [ 11 ];

	for ( int32_t i = 0; i < 11; i++ ) {

		found [ i ] = os::library_find ( library, names [ i ] );

		if ( !found [ i ] )
			return false;

	}

	stock::bytes_copy ( &out, found, sizeof ( out ) );
	return true;

}

int32_t tests::windows_note_local ( noted_symbol* one, uint32_t size, void* given ) {

	noted_symbol copy;

	stock::bytes_copy ( &copy, one, 84 );
	copy.bytes = size;
	stock::bytes_copy ( copy.name, one->name, stock::min ( stock::length ( one->name ), NOTED_NAME - 1 ) );
	static_cast < noted_look* > ( given )->locals.push ( copy );
	return 1;

}

void tests::windows_note_look ( void* one, void* given ) {

	noted_look& look = *static_cast < noted_look* > ( given );
	void* process = reinterpret_cast < void* > ( static_cast < uintptr_t > ( NOTED_PROCESS ) );
	noted_line line;
	noted_frame frame;
	int32_t further = 0;

	look.looks++;

	if ( !look.report->expect ( look.reader->address_of ( process, nullptr, "noted.cpp", 12, &further, &line ) != 0, "the code of line 12 is found" ) )
		return;

	frame.at = line.address;
	look.reader->enter ( process, &frame, nullptr );
	look.reader->each ( process, 0, "*", windows_note_local, &look );

	const char* names [ 4 ] = { "one", "i", "total", "scale" };
	const int32_t values [ 4 ] = { 20, 2, 60, 2 };
	uint64_t stack = 0;

	for ( const noted_symbol& local : look.locals )
		if ( stock::equal ( local.name, "one" ) )
			stack = reinterpret_cast < uintptr_t > ( one ) - local.address;

	if ( !look.report->expect ( stack != 0, "the variable passed on is known" ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t value = -1;

		for ( const noted_symbol& local : look.locals )
			if ( stock::equal ( local.name, names [ i ] ) && local.bytes == 4 )
				stock::bytes_copy ( &value, reinterpret_cast < const void* > ( static_cast < uintptr_t > ( stack + local.address ) ), 4 );

		look.report->same ( value, values [ i ], names [ i ] );

	}

}

void tests::windows_notes_lead_a_debugger ( check& report ) {

	const char* letters =
		"namespace shop {\n"
		"	enum class color { red, green = 5, blue };\n"
		"	struct point { int x; float y; unsigned flags : 3; int level : 5; };\n"
		"	struct shape { virtual int area ( ) { return sides; } int sides = 3; point corner { 1, 2.5f, 5, -3 }; };\n"
		"	template < typename type, int count > struct bag : shape {\n"
		"		type items [ count ];\n"
		"		type sum ( int scale, void ( *look ) ( void*, void* ), void* given ) {\n"
		"			type total = 0;\n"
		"			for ( int i = 0; i < count; i++ ) {\n"
		"				type one = items [ i ];\n"
		"				total += one * scale;\n"
		"				if ( i == 2 ) look ( &one, given );\n"
		"			}\n"
		"			return total;\n"
		"		}\n"
		"	};\n"
		"	color paint = color::blue;\n"
		"}\n"
		"extern \"C\" __declspec ( dllexport ) int run ( void ( *look ) ( void*, void* ), void* given ) {\n"
		"	shop::bag < long, 4 > box;\n"
		"	for ( int i = 0; i < 4; i++ ) box.items [ i ] = i * 10;\n"
		"	return box.sum ( 2, look, given ) + static_cast < int > ( shop::paint );\n"
		"}\n";
	void* library = os::system_now ( ) == os::system_kind::WINDOWS ? os::library_open ( "dbghelp.dll" ) : nullptr;
	void* process = reinterpret_cast < void* > ( static_cast < uintptr_t > ( NOTED_PROCESS ) );
	noted_reader reader;
	stock::text folder;

	if ( !library || !windows_note_reader ( library, reader ) ) {

		report.skip ( "this needs Windows and its symbol reader" );
		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	code::command_options options;
	stock::text source = files_in ( folder, "noted.cpp" );
	stock::writer printed;

	os::file_save ( source, letters, stock::length ( letters ) );
	options.sources.push ( source );
	options.output = files_in ( folder, "noted.dll" );
	options.system = os::system_kind::WINDOWS;
	options.dll = true;
	options.level = 0;
	options.debug = true;

	void* made = report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) ? os::library_open ( options.output.get ( ) ) : nullptr;

	if ( report.expect ( made != nullptr, "the library loads" ) ) {

		int32_t ( *run ) ( void ( * ) ( void*, void* ), void* ) = reinterpret_cast < int32_t ( * ) ( void ( * ) ( void*, void* ), void* ) > ( os::library_find ( made, "run" ) );
		uint64_t base = reinterpret_cast < uintptr_t > ( made );
		uint64_t at = reinterpret_cast < uintptr_t > ( run );
		uint64_t further = 0;
		uint32_t past = 0;
		noted_symbol named;
		noted_symbol paint;
		noted_symbol shape;
		noted_line line;
		noted_look look;
		uint8_t wanted [ SHA256_SIZE ];
		uint8_t digest [ SHA256_SIZE ] = { };
		uint32_t kind = 0;
		uint32_t written = 0;

		look.reader = &reader;
		look.report = &report;
		reader.start ( process, folder.get ( ), 0 );
		report.expect ( reader.load ( process, nullptr, options.output.get ( ), nullptr, base, 0, nullptr, 0 ) == base, "the reader takes the library" );
		report.expect ( reader.from_address ( process, at, &further, &named ) && stock::equal ( named.name, "run" ), named.name );
		report.expect ( reader.line_of ( process, at, &past, &line ) && line.line == 19, "the function starts at line 19" );
		report.expect ( reader.from_name ( process, "shop::paint", &paint ) && *reinterpret_cast < const int32_t* > ( static_cast < uintptr_t > ( paint.address ) ) == 6, "a variable in a namespace is found where it is" );
		report.expect ( reader.type_from_name ( process, base, "shop::shape", &shape ) && shape.bytes == 24, "a class is found by its name" );
		stock::sha256_of ( letters, stock::length ( letters ), wanted );
		report.expect ( reader.digest_of ( process, base, line.file, &kind, digest, SHA256_SIZE, &written ) && kind == CODEVIEW_SHA256 && written == SHA256_SIZE && stock::bytes_equal ( digest, wanted, SHA256_SIZE ), "the reader knows the source file by its SHA-256" );
		report.same ( run ( windows_note_look, &look ), 126, "0 + 20 + 40 + 60 and blue" );
		report.same ( look.looks, 1, "the program stops once" );
		reader.stop ( process );
		os::library_close ( made );

	}

	os::library_close ( library );
	files_clean ( report, folder );

}

void tests::windows_note_tests ( suite& into ) {

	into.add ( "windows_notes_map_code_to_lines", windows_notes_map_code_to_lines );
	into.add ( "windows_notes_know_their_sources", windows_notes_know_their_sources );
	into.add ( "windows_notes_leave_the_code_alone", windows_notes_leave_the_code_alone );
	into.add ( "windows_notes_belong_to_their_image", windows_notes_belong_to_their_image );
	into.add ( "windows_notes_survive_damage", windows_notes_survive_damage );
	into.add ( "windows_notes_lead_a_debugger", windows_notes_lead_a_debugger );

}