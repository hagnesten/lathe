#include "tests/linux_note_tests/linux_note_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/link/elf_object/elf_object.h"
#include "code/compile/units/units.h"
#include "os/files/files/files.h"
#include "os/process/spawn/spawn.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

bool tests::linux_note_compile ( const char* letters, bool debug, bool optimize, code::coff_object& out, check& report ) {

	code::unit_settings settings;
	code::problems problems;

	settings.system = os::system_kind::LINUX;
	settings.debug = debug;
	settings.optimize = optimize;

	bool fine = code::units_compile_text ( "noted.cpp", letters, stock::length ( letters ), settings, out, problems );

	return report.expect ( fine, fine ? "the unit compiles" : link_problems_text ( problems ).get ( ) );

}

const code::coff_section* tests::linux_note_find ( const code::coff_object& from, const char* name ) {

	for ( const code::coff_section& one : from.sections )
		if ( one.name == name )
			return &one;

	return nullptr;

}

int64_t tests::linux_note_number ( const uint8_t*& at, bool negatives ) {

	int64_t value = 0;
	int32_t shift = 0;

	for ( ; *at & 0x80; at++, shift += 7 )
		value |= static_cast < int64_t > ( *at & 0x7F ) << shift;

	value |= static_cast < int64_t > ( *at & 0x7F ) << shift;

	if ( negatives && ( *at & 0x40 ) )
		value -= 1ll << ( shift + 7 );

	at++;

	return value;

}

void tests::linux_note_rows ( const code::coff_section& lines, stock::list < noted_row >& rows ) {

	const uint8_t* at = lines.bytes.data ( ) + 12 + code::coff_get32 ( lines.bytes.data ( ) + 8 );
	const uint8_t* end = lines.bytes.end ( );
	noted_row now { 0, 1, 0 };

	while ( at < end ) {

		uint8_t step = *at++;

		if ( step >= 13 ) {

			now.at += ( step - 13 ) / 14;
			now.line += ( step - 13 ) % 14 - 5;
			rows.push ( now );

		} else if ( step == 0 ) {

			int64_t size = linux_note_number ( at, false );

			if ( *at == 1 ) {

				rows.push ( { now.at, 0, 0 } );
				now = { 0, 1, 0 };

			}

			at += size;

		} else if ( step == 2 ) {

			now.at += linux_note_number ( at, false );

		} else if ( step == 3 ) {

			now.line += linux_note_number ( at, true );

		} else if ( step == 5 ) {

			now.column = linux_note_number ( at, false );

		} else if ( step == 4 ) {

			linux_note_number ( at, false );

		}

	}

}

void tests::linux_notes_map_code_to_lines ( check& report ) {

	const char* letters =
		"int add ( int a, int b ) {\n"
		"	int sum = a;\n"
		"\n"
		"	while ( sum < 100 )\n"
		"		sum += b;\n"
		"\n"
		"	return sum;\n"
		"}\n";
	const int64_t wanted [ 6 ] [ 2 ] = { { 1, 26 }, { 2, 2 }, { 4, 2 }, { 5, 3 }, { 7, 2 }, { 0, 0 } };
	code::coff_object made;

	if ( !linux_note_compile ( letters, true, false, made, report ) )
		return;

	const code::coff_section* lines = linux_note_find ( made, ".debug_line" );
	const code::coff_section* text = linux_note_find ( made, ".text$mn" );
	stock::list < noted_row > rows;

	if ( !report.expect ( lines && text, "the object has code and its lines" ) )
		return;

	linux_note_rows ( *lines, rows );

	if ( !report.same ( rows.count ( ), 6, "five statements and an end" ) )
		return;

	for ( int32_t i = 0; i < 6; i++ ) {

		report.same ( rows [ i ].line, wanted [ i ] [ 0 ], "the line of a statement" );
		report.same ( rows [ i ].column, wanted [ i ] [ 1 ], "the column of a statement" );
		report.expect ( i == 0 ? rows [ 0 ].at == 0 : rows [ i ].at > rows [ i - 1 ].at, "each statement's code follows the one before" );

	}

	report.same ( rows [ 5 ].at, text->size, "the lines end where the code ends" );

}

void tests::linux_notes_leave_the_code_alone ( check& report ) {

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

	if ( !linux_note_compile ( letters, false, true, plain, report ) || !linux_note_compile ( letters, true, true, noted, report ) )
		return;

	const code::coff_section* a = linux_note_find ( plain, ".text$mn" );
	const code::coff_section* b = linux_note_find ( noted, ".text$mn" );

	report.expect ( !linux_note_find ( plain, ".debug_info" ) && linux_note_find ( noted, ".debug_info" ), "only a unit that asks for them has debug sections" );
	report.expect ( a && b && a->bytes.count ( ) == b->bytes.count ( ) && stock::bytes_equal ( a->bytes.data ( ), b->bytes.data ( ), a->bytes.count ( ) ), "optimized code is the same with and without them" );

}

void tests::linux_notes_survive_damage ( check& report ) {

	const char* letters =
		"struct part { int size; };\n"
		"int measure ( part one ) { int size = one.size; return size; }\n"
		"extern \"C\" int _start ( ) { part one { 4 }; return measure ( one ); }\n";
	code::coff_object made;
	stock::list < uint8_t > clean;
	stock::random_state random = stock::random_seeded ( 91 );
	int32_t linked = 0;

	if ( !linux_note_compile ( letters, true, false, made, report ) )
		return;

	code::elf_object_write ( made, clean );

	for ( int32_t round = 0; round < 2000; round++ ) {

		stock::list < uint8_t > bytes = clean;
		stock::list < code::coff_object > objects;
		stock::list < uint8_t > image;
		stock::writer why;
		code::link_options options;
		code::problems problems;

		for ( int32_t change = 0; change < 3; change++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		if ( !code::elf_object_read ( bytes.data ( ), bytes.count ( ), "damaged.o", objects.emplace ( ), why ) )
			continue;

		options.system = os::system_kind::LINUX;
		options.kind = code::link_kind::EXECUTABLE;
		options.entry = stock::text ( "_start" );
		options.debug = true;
		linked += code::link_image ( objects, options, image, problems ) ? 1 : 0;

	}

	report.expect ( linked > 500, "most damage in debug sections does not stop a link" );

}

void tests::linux_notes_lead_a_debugger ( check& report ) {

	if ( os::system_now ( ) != os::system_kind::LINUX || !os::file_exists ( stock::text ( "/usr/bin/gdb" ) ) ) {

		report.skip ( "this needs Linux with gdb" );

		return;

	}

	const char* letters =
		"namespace shop {\n"
		"	enum class color { red, green = 5, blue };\n"
		"	struct point { int x; float y; unsigned flags : 3; int level : 5; };\n"
		"	struct shape { virtual ~shape ( ) { } int sides = 3; point corner { 1, 2.5f, 5, -3 }; };\n"
		"	template < typename type, int count > struct bag : shape {\n"
		"		type items [ count ];\n"
		"		type sum ( int scale ) {\n"
		"			type total = 0;\n"
		"			for ( int i = 0; i < count; i++ ) {\n"
		"				type one = items [ i ];\n"
		"				total += one * scale;\n"
		"			}\n"
		"			return total;\n"
		"		}\n"
		"	};\n"
		"	int visits = 7;\n"
		"}\n"
		"int main ( ) {\n"
		"	shop::bag < long, 4 > box;\n"
		"	shop::color paint = shop::color::blue;\n"
		"	const char* word = \"lathe\";\n"
		"	for ( int i = 0; i < 4; i++ ) box.items [ i ] = i * 10;\n"
		"	return box.sum ( 2 ) == 120 && paint == shop::color::blue && word [ 0 ] == 'l' ? 0 : 1;\n"
		"}\n";
	const char* asked [ 12 ] = { "break shop::bag<long,4>::sum", "run", "backtrace", "print *this", "next", "next", "next", "info locals", "finish", "print paint", "print word", "print shop::visits" };
	const char* wanted [ 11 ] = {
		"Breakpoint 1, shop::bag<long, 4>::sum (this=0x",
		", scale=2) at ",
		"noted.cpp:8\n",
		" in main () at ",
		"{<shop::shape> = {sides = 3, corner = {x = 1, y = 2.5, flags = 5, level = -3}}, items = {0, 10, 20, 30}}",
		"noted.cpp:23\n",
		"one = 0\ni = 0\ntotal = 0\n",
		"Value returned is $2 = 120\n",
		"$3 = shop::color::blue\n",
		"\"lathe\"\n",
		"$5 = 7\n"
	};
	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	code::command_options options;
	stock::text source = files_in ( folder, "noted.cpp" );
	stock::writer printed;
	os::process debugger;
	os::spawn_settings settings;

	os::file_save ( source, letters, stock::length ( letters ) );
	options.sources.push ( source );
	options.output = files_in ( folder, "noted" );
	options.level = 0;
	options.debug = true;
	settings.program = stock::text ( "/usr/bin/gdb" );
	settings.arguments.push ( stock::text ( "-nx" ) );
	settings.arguments.push ( stock::text ( "-batch" ) );

	for ( const char* one : asked ) {

		settings.arguments.push ( stock::text ( "-ex" ) );
		settings.arguments.push ( stock::text ( one ) );

	}

	settings.arguments.push ( options.output );

	if ( report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) && report.expect ( debugger.start ( settings ) && debugger.wait ( SUITE_PATIENCE ), "the debugger runs and ends" ) ) {

		stock::text said = debugger.output_text ( );

		for ( const char* one : wanted )
			report.expect ( said.find ( one ) >= 0, stock::writer ( ).add ( "the debugger says " ).add ( one ).add ( "; it said:\n" ).add ( said ).get ( ) );

	}

	files_clean ( report, folder );

}

void tests::linux_note_tests ( suite& into ) {

	into.add ( "linux_notes_map_code_to_lines", linux_notes_map_code_to_lines );
	into.add ( "linux_notes_leave_the_code_alone", linux_notes_leave_the_code_alone );
	into.add ( "linux_notes_survive_damage", linux_notes_survive_damage );
	into.add ( "linux_notes_lead_a_debugger", linux_notes_lead_a_debugger );

}