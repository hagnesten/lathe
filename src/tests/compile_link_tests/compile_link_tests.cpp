#include "tests/compile_link_tests/compile_link_tests.h"
#include "code/compile/units/units.h"
#include "code/compile/link/archives/archives.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/runtime/runtime.h"
#include "code/compile/start/start.h"
#include "code/compile/link/inspect/inspect.h"
#include "code/compile/link/image/image.h"
#include "code/compile/link/system/system.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/library/library.h"
#include "os/process/spawn/spawn.h"
#include "os/process/control/control.h"
#include "os/process/machine/machine.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::link_windows ( check& report ) {

	if ( os::system_now ( ) == os::system_kind::WINDOWS )
		return true;

	report.skip ( "the linker writes Windows images, which this system cannot load" );

	return false;

}

stock::text tests::link_problems_text ( const code::problems& report ) {

	stock::writer said;

	code::problems_write ( report, said );

	return said.take ( );

}

bool tests::link_compile ( const char* letters, const char* name, code::coff_object& out, check& report, os::system_kind system ) {

	code::unit_settings settings;
	code::problems problems;

	settings.system = system;
	settings.starts_globals = true;

	bool fine = code::units_compile_text ( name, letters, stock::length ( letters ), settings, out, problems );

	return report.expect ( fine, fine ? "the unit compiles" : link_problems_text ( problems ).get ( ) );

}

bool tests::link_write ( const stock::text& path, const stock::list < uint8_t >& bytes ) {

	return os::file_replace ( path, bytes ) == os::file_error::NONE;

}

void tests::coff_objects_survive_a_round_trip ( check& report ) {

	const char* letters =
		"int table [ 3 ] = { 1, 2, 3 };\n"
		"int* middle = &table [ 1 ];\n"
		"__declspec ( noinline ) inline int twice ( int x ) {\n\treturn x * 2;\n}\n"
		"extern \"C\" __declspec ( dllexport ) int lathe_value ( int x ) {\n\treturn twice ( x ) + *middle;\n}\n"
		"extern \"C\" __declspec ( dllexport ) int lathe_shown = 5;\n";
	code::coff_object made;

	if ( !link_compile ( letters, "round.cpp", made, report ) )
		return;

	stock::list < uint8_t > bytes;
	code::coff_object back;
	stock::writer why;

	code::coff_write ( made, bytes );

	if ( !report.expect ( code::coff_read ( bytes.data ( ), bytes.count ( ), "round.obj", back, why ), why.get ( ) ) )
		return;

	bool same = back.sections.count ( ) == made.sections.count ( ) && back.symbols.count ( ) == made.symbols.count ( );

	for ( int32_t k = 0; same && k < made.sections.count ( ); k++ ) {

		const code::coff_section& a = made.sections [ k ];
		const code::coff_section& b = back.sections [ k ];

		same = a.name == b.name && a.flags == b.flags && a.size == b.size && a.pick == b.pick && a.associate == b.associate && a.relocations.count ( ) == b.relocations.count ( ) && a.bytes.count ( ) == b.bytes.count ( );
		same = same && stock::bytes_equal ( a.bytes.data ( ), b.bytes.data ( ), a.bytes.count ( ) );

		for ( int32_t r = 0; same && r < a.relocations.count ( ); r++ )
			same = a.relocations [ r ].offset == b.relocations [ r ].offset && a.relocations [ r ].symbol == b.relocations [ r ].symbol && a.relocations [ r ].kind == b.relocations [ r ].kind;

	}

	for ( int32_t j = 0; same && j < made.symbols.count ( ); j++ )
		same = made.symbols [ j ].name == back.symbols [ j ].name && made.symbols [ j ].section == back.symbols [ j ].section && made.symbols [ j ].storage == back.symbols [ j ].storage && made.symbols [ j ].definition == back.symbols [ j ].definition;

	report.expect ( same, "sections, bytes, relocations and symbols read back as written" );

	bool comdat = false;
	bool follows = false;
	bool exported = false;

	for ( const code::coff_section& one : back.sections ) {

		comdat = comdat || ( ( one.flags & COFF_LINK_COMDAT ) && one.pick == COFF_PICK_ANY );
		follows = follows || one.pick == COFF_PICK_ASSOCIATIVE;

		if ( one.name != ".drectve" )
			continue;

		stock::text told ( reinterpret_cast < const char* > ( one.bytes.data ( ) ), one.bytes.count ( ) );

		exported = told.find ( "/EXPORT:lathe_value" ) >= 0 && told.find ( "/EXPORT:lathe_shown,DATA" ) >= 0;

	}

	report.expect ( comdat && follows, "an inline function is a COMDAT with its unwind data following it" );
	report.expect ( exported, "a dllexport function and a dllexport variable become /EXPORT directives" );

}

void tests::coff_big_objects_survive_a_round_trip ( check& report ) {

	code::coff_object made;

	for ( int32_t k = 0; k < COFF_MOST_SMALL_SECTIONS + 20; k++ ) {

		int32_t section = code::coff_add_section ( made, k % 2 == 0 ? ".text$mn" : ".rdata$long_section_name", k % 2 == 0 ? COFF_CODE | COFF_EXECUTE | COFF_READ : COFF_INITIALIZED | COFF_READ, 4 );

		made.sections [ section - 1 ].bytes.push ( static_cast < uint8_t > ( k ) );
		made.sections [ section - 1 ].size = 1;
		code::objects_section_symbol ( made, section );

	}

	stock::list < uint8_t > bytes;
	code::coff_object back;
	stock::writer why;

	code::coff_write ( made, bytes );
	report.expect ( code::coff_is_big ( bytes.data ( ), bytes.count ( ) ), "more than 65279 sections are written in the big object form" );

	if ( !report.expect ( code::coff_read ( bytes.data ( ), bytes.count ( ), "big.obj", back, why ), why.get ( ) ) )
		return;

	bool same = back.sections.count ( ) == made.sections.count ( ) && back.symbols.count ( ) == made.symbols.count ( );

	for ( int32_t k = 0; same && k < made.sections.count ( ); k += 997 )
		same = back.sections [ k ].name == made.sections [ k ].name && back.sections [ k ].bytes.count ( ) == 1 && back.sections [ k ].bytes [ 0 ] == static_cast < uint8_t > ( k );

	same = same && back.symbols.back ( ).section == made.sections.count ( );
	report.expect ( same, "and read back with every section, long names and section numbers above 65535" );

}

void tests::archives_read_members_and_import_entries ( check& report ) {

	code::coff_object small;

	if ( !link_compile ( "int thing_value ( ) {\n\treturn 3;\n}\n", "small.cpp", small, report ) )
		return;

	stock::list < uint8_t > object;
	stock::list < uint8_t > import;
	const char* strings = "Thing\0thing.dll\0";

	code::coff_write ( small, object );
	code::coff_push16 ( import, 0 );
	code::coff_push16 ( import, 0xFFFF );
	code::coff_push16 ( import, 0 );
	code::coff_push16 ( import, COFF_MACHINE_AMD64 );
	code::coff_push32 ( import, 0 );
	code::coff_push32 ( import, 16 );
	code::coff_push16 ( import, 7 );
	code::coff_push16 ( import, ARCHIVES_NAME_PLAIN << 2 );
	import.add ( reinterpret_cast < const uint8_t* > ( strings ), 16 );

	auto member = [ ] ( stock::list < uint8_t >& into, const char* name, const stock::list < uint8_t >& body ) {

		stock::writer header;

		header.add ( name ).repeat ( ' ', 16 - stock::length ( name ) );
		header.add ( "0           0     0     0       " );
		header.natural ( static_cast < uint64_t > ( body.count ( ) ) ).repeat ( ' ', 10 - stock::writer ( ).natural ( static_cast < uint64_t > ( body.count ( ) ) ).size ( ) );
		header.add ( "`\n" );
		into.add ( reinterpret_cast < const uint8_t* > ( header.get ( ) ), header.size ( ) );
		into.add ( body.data ( ), body.count ( ) );

		if ( into.count ( ) & 1 )
			into.push ( '\n' );

	};

	stock::list < uint8_t > names;
	const char* long_name = "a_long_member_name.obj";

	names.add ( reinterpret_cast < const uint8_t* > ( long_name ), stock::length ( long_name ) + 1 );

	stock::list < uint8_t > plain;

	plain.add ( reinterpret_cast < const uint8_t* > ( ARCHIVES_MAGIC ), 8 );
	member ( plain, "//", names );

	int64_t import_at = plain.count ( );

	member ( plain, "/0", import );
	member ( plain, "small.obj/", object );

	stock::list < uint8_t > index;
	const char* index_names = "__imp_Thing\0Thing\0";
	int64_t index_size = 60 + 4 + 8 + 18;
	int64_t shift = index_size + ( index_size & 1 );

	index.push ( 0 );
	index.push ( 0 );
	index.push ( 0 );
	index.push ( 2 );

	for ( int32_t i = 0; i < 2; i++ ) {

		int64_t at = import_at + shift;

		index.push ( static_cast < uint8_t > ( at >> 24 ) );
		index.push ( static_cast < uint8_t > ( at >> 16 ) );
		index.push ( static_cast < uint8_t > ( at >> 8 ) );
		index.push ( static_cast < uint8_t > ( at ) );

	}

	index.add ( reinterpret_cast < const uint8_t* > ( index_names ), 18 );

	stock::list < uint8_t > indexed;

	indexed.add ( reinterpret_cast < const uint8_t* > ( ARCHIVES_MAGIC ), 8 );
	member ( indexed, "/", index );
	indexed.add ( plain.data ( ) + 8, plain.count ( ) - 8 );

	code::archive_file read;
	stock::writer why;
	stock::list < uint8_t > copy = indexed;

	if ( report.expect ( code::archive_read ( copy, "indexed.lib", read, why ), why.get ( ) ) ) {

		const int32_t* thing = read.symbols.find ( stock::text ( "Thing" ) );
		const int32_t* address = read.symbols.find ( stock::text ( "__imp_Thing" ) );

		report.expect ( read.members.count ( ) == 2 && read.members [ 0 ].name == long_name && read.members [ 1 ].name == "small.obj", "both members are found with their long and short names" );
		report.expect ( thing && address && *thing == 0 && *address == 0, "the symbol index points both names at the import entry" );

		code::import_entry entry;

		report.expect ( code::import_read ( read.bytes.data ( ) + read.members [ 0 ].offset, read.members [ 0 ].size, entry, why ) && entry.dll == "thing.dll" && entry.name == "Thing" && entry.hint == 7 && entry.kind == ARCHIVES_IMPORT_CODE, "the import entry names its DLL, name and hint" );

	}

	copy = plain;

	if ( report.expect ( code::archive_read ( copy, "plain.lib", read, why ), why.get ( ) ) ) {

		const int32_t* value = read.symbols.find ( stock::text ( "?thing_value@@YAHXZ" ) );

		report.expect ( value && *value == 1 && read.symbols.has ( stock::text ( "__imp_Thing" ) ), "without an index, the members themselves are read for their symbols" );

	}

	copy = indexed;
	copy.cut ( copy.count ( ) - 40 );
	report.expect ( !code::archive_read ( copy, "cut.lib", read, why ), "a cut archive is refused" );

}

void tests::link_makes_a_dll_the_system_loads ( check& report ) {

	const char* first =
		"extern \"C\" __declspec ( dllexport ) int lathe_add ( int a, int b ) {\n\treturn a + b * 3;\n}\n"
		"int table [ 4 ] = { 10, 20, 30, 40 };\n"
		"int* pointer = &table [ 2 ];\n"
		"inline int twice ( int x ) {\n\treturn x * 2;\n}\n"
		"int sum_guarded ( int n ) {\n\tint values [ 16 ];\n\tfor ( int i = 0; i < 16; i++ )\n\t\tvalues [ i ] = i * n;\n\tint total = 0;\n\tfor ( int i = 0; i < 16; i++ )\n\t\ttotal += values [ i ];\n\treturn total;\n}\n"
		"extern \"C\" __declspec ( dllexport ) int lathe_read ( int n ) {\n\treturn *pointer + twice ( n ) + sum_guarded ( n );\n}\n";
	const char* second =
		"inline int twice ( int x ) {\n\treturn x * 2;\n}\n"
		"extern \"C\" __declspec ( dllexport ) int lathe_twice ( int x ) {\n\treturn twice ( x ) + 1;\n}\n";
	stock::list < code::coff_object > objects;

	if ( !link_compile ( first, "first.cpp", objects.emplace ( ), report ) || !link_compile ( second, "second.cpp", objects.emplace ( ), report ) )
		return;

	code::link_options options;
	code::problems problems;
	stock::list < uint8_t > image;

	options.output = stock::text ( "pair.dll" );

	if ( !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	code::inspect_image seen;
	stock::writer why;

	if ( !report.expect ( code::inspect_read ( image.data ( ), image.count ( ), seen, why ), why.get ( ) ) )
		return;

	report.expect ( seen.dll && seen.entry == 0 && seen.base == LINK_BASE_DLL, "a DLL with no entry at the usual base" );
	report.expect ( seen.exports.count ( ) == 3 && seen.exports [ 0 ].name == "lathe_add" && seen.exports [ 2 ].name == "lathe_twice", "three exports in name order" );
	report.expect ( seen.relocations.count ( ) == 2, "two base relocations: the pointer and the load configuration's cookie" );
	report.expect ( seen.functions >= 4 && seen.directories [ 21 ] == LINK_CONFIG_SIZE, "unwind entries for each function and a load configuration for the stack cookie" );
	report.expect ( seen.checksum == code::image_checksum_of ( image.data ( ), image.count ( ) ), "the checksum matches the file" );

	if ( !link_windows ( report ) )
		return;

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	stock::text path = stock::path_join ( root, "pair.dll" );

	if ( report.expect ( link_write ( path, image ), "the DLL is written" ) ) {

		void* library = os::library_open ( path.get ( ) );

		if ( report.expect ( library != nullptr, "the system loads the DLL" ) ) {

			using two = int32_t ( * ) ( int32_t, int32_t );
			using one = int32_t ( * ) ( int32_t );
			two add = reinterpret_cast < two > ( os::library_find ( library, "lathe_add" ) );
			one read = reinterpret_cast < one > ( os::library_find ( library, "lathe_read" ) );
			one twice = reinterpret_cast < one > ( os::library_find ( library, "lathe_twice" ) );

			if ( report.expect ( add && read && twice, "the system finds every export" ) ) {

				report.same ( add ( 4, 5 ), 19, "a plain export runs" );
				report.same ( read ( 5 ), 640, "a relocated pointer, a COMDAT and a guarded array run" );
				report.same ( twice ( 7 ), 15, "the second unit's copy of the inline function was folded into one" );

			}

			os::library_close ( library );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::link_makes_a_program_that_runs ( check& report ) {

	stock::list < code::coff_object > objects;

	if ( !link_compile ( "int answer ( int x ) {\n\treturn x * 6;\n}\nint main ( ) {\n\treturn answer ( 7 );\n}\n", "main.cpp", objects.emplace ( ), report ) )
		return;

	code::link_options options;
	code::problems problems;
	code::coff_object start;
	stock::list < uint8_t > image;

	options.kind = code::link_kind::EXECUTABLE;
	options.output = stock::text ( "answer.exe" );

	if ( !report.expect ( code::start_make ( options, start, problems ), link_problems_text ( problems ).get ( ) ) || !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	code::inspect_image seen;
	stock::writer why;

	report.expect ( code::inspect_read ( image.data ( ), image.count ( ), seen, why ) && !seen.dll && seen.entry > 0 && seen.imports.count ( ) == START_IMPORTS && seen.imports [ 0 ].dll == "kernel32.dll", "an executable that imports only what its start needs, from kernel32.dll" );

	bool leaves = false;

	for ( const code::inspect_import& one : seen.imports )
		leaves = leaves || one.name == "ExitProcess";

	report.expect ( leaves, "ExitProcess is one of them" );

	if ( !link_windows ( report ) )
		return;

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	stock::text path = stock::path_join ( root, "answer.exe" );

	if ( report.expect ( link_write ( path, image ), "the program is written" ) ) {

		os::process child;
		os::spawn_settings settings;

		settings.program = path;

		if ( report.expect ( child.start ( settings ), "the program starts" ) ) {

			report.expect ( child.wait ( SUITE_PATIENCE ), "and ends" );
			report.same ( child.exit_code ( ), 42, "main's result is the exit code" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::link_keeps_same_named_types_apart ( check& report ) {

	const char* shared =
		"template < class type > struct counter {\n\tstatic int total;\n\tint add ( type one ) {\n\t\ttotal += one.value ( );\n\t\treturn total;\n\t}\n};\n"
		"template < class type > int counter < type >::total = 0;\n"
		"template < class type > int stored = type::number;\n"
		"template < class call > __declspec ( noinline ) int ask ( call one ) {\n\tstatic int asked;\n\tasked++;\n\treturn one ( ) * 10 + asked;\n}\n"
		"template < class type > struct shape {\n\tvirtual int sides ( ) {\n\t\treturn type::number;\n\t}\n};\n"
		"struct five {\n\tint value ( ) {\n\t\treturn 5;\n\t}\n};\n"
		"inline int together ( ) {\n\tstruct local {\n\t\tint value ( ) {\n\t\t\treturn 3;\n\t\t}\n\t};\n\tcounter < local > one;\n\tauto step = [ ] {\n\t\tstatic int steps;\n\t\treturn ++steps;\n\t};\n\treturn one.add ( local { } ) * 10 + step ( );\n}\n"
		"typedef struct {\n\tint value;\n} plain;\n"
		"int read ( plain* one );\n"
		"namespace {\n\tstruct hidden {\n\t\tstatic constexpr int number = NUMBER;\n\t\tint value ( ) {\n\t\t\treturn NUMBER;\n\t\t}\n\t};\n}\n"
		"static int inside ( ) {\n\tstruct local {\n\t\tint value ( ) {\n\t\t\treturn NUMBER * 2;\n\t\t}\n\t};\n\tcounter < local > one;\n\treturn one.add ( local { } );\n}\n"
		"void NAME ( int* out ) {\n\tcounter < hidden > one;\n\tshape < hidden > solid;\n\tshape < hidden >* held = &solid;\n"
		"\tout [ 0 ] = one.add ( hidden { } );\n\tout [ 1 ] = inside ( );\n\tout [ 2 ] = ask ( [ ] { return NUMBER; } );\n\tout [ 3 ] = held->sides ( );\n\tout [ 4 ] = stored < hidden >;\n"
		"\tout [ 5 ] = together ( );\n\tcounter < five > both;\n\tout [ 6 ] = both.add ( five { } );\n}\n";
	const char* rest =
		"int read ( plain* one ) {\n\treturn one->value;\n}\n"
		"void first ( int* out );\n"
		"int main ( ) {\n\tint out [ 28 ];\n\tint right [ 28 ] = { 1, 2, 11, 1, 1, 31, 5, 2, 4, 21, 2, 2, 62, 10, 2, 4, 12, 1, 1, 93, 15, 4, 8, 22, 2, 2, 124, 20 };\n\tplain one = { 7 };\n"
		"\tfirst ( out );\n\tsecond ( out + 7 );\n\tfirst ( out + 14 );\n\tsecond ( out + 21 );\n\n\tfor ( int i = 0; i < 28; i++ )\n\t\tif ( out [ i ] != right [ i ] )\n\t\t\treturn i + 1;\n\n\treturn read ( &one ) == 7 ? 100 : 99;\n}\n";
	stock::writer first;
	stock::writer second;
	stock::list < code::coff_object > objects;

	first.add ( "#define NUMBER 1\n#define NAME first\n" ).add ( shared ).add ( "int use ( plain* one ) {\n\treturn read ( one );\n}\n" );
	second.add ( "#define NUMBER 2\n#define NAME second\n" ).add ( shared ).add ( rest );

	if ( link_compile ( first.get ( ), "first.cpp", objects.emplace ( ), report, os::system_now ( ) ) && link_compile ( second.get ( ), "second.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		link_runs ( report, objects, "apart.exe", 100, "types that only share a name keep their own code, tables and variables, and types two files really share have one of each" );

}

void tests::link_runs ( check& report, const stock::list < code::coff_object >& objects, const char* name, int32_t expected, const char* what ) {

	code::link_options options;
	code::problems problems;
	code::coff_object start;
	code::coff_object runtime;
	stock::list < uint8_t > image;
	stock::text root;

	options.system = os::system_now ( );
	options.kind = code::link_kind::EXECUTABLE;
	options.output = stock::text ( name );

	if ( !report.expect ( code::start_make ( options, start, problems ) && code::runtime_make ( options, runtime, problems ), link_problems_text ( problems ).get ( ) ) || !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	os::process child;
	os::spawn_settings settings;

	settings.program = stock::path_join ( root, name );

	if ( report.expect ( link_write ( settings.program, image ) && os::file_make_runnable ( settings.program ) == os::file_error::NONE && child.start ( settings ) && child.wait ( SUITE_PATIENCE ), "the program runs and ends" ) )
		report.same ( child.exit_code ( ), expected, what );

	os::folder_remove_tree ( root );

}
void tests::link_ends_main_with_zero ( check& report ) {

	stock::list < code::coff_object > objects;

	if ( link_compile ( "struct held {\n\t~held ( ) { }\n};\n__declspec ( noinline ) int seven ( int one ) {\n\treturn one + 6;\n}\nint main ( ) {\n\theld one;\n\tseven ( 1 );\n}\n", "main.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		link_runs ( report, objects, "ends.exe", 0, "[basic.start.main] a main that runs off its end returns 0" );

}
void tests::link_lets_files_share_one_copy ( check& report ) {

	const char* shared =
		"extern \"C\" __declspec ( selectany ) int any = 5;\n"
		"extern \"C\" __forceinline int forced ( int one ) {\n\treturn one * any;\n}\n"
		"struct shape {\n\tvirtual ~shape ( ) { }\n};\n";
	stock::writer first;
	stock::writer second;
	stock::list < code::coff_object > objects;
	int32_t weak = 0;

	first.add ( shared ).add ( "int first ( ) {\n\tshape one;\n\tshape* volatile kept = &one;\n\tany++;\n\treturn forced ( 1 );\n}\n" );
	second.add ( shared ).add ( "int first ( );\nint main ( ) {\n\tshape one;\n\tint before = first ( );\n\treturn before * 10 + forced ( 1 );\n}\n" );

	if ( !link_compile ( first.get ( ), "first.cpp", objects.emplace ( ), report, os::system_now ( ) ) || !link_compile ( second.get ( ), "second.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		return;

	for ( const code::coff_symbol& one : objects [ 0 ].symbols ) {

		if ( one.storage != COFF_STORAGE_WEAK_EXTERNAL )
			continue;

		weak++;
		report.expect ( one.fallback >= 0 && objects [ 0 ].symbols [ one.fallback ].storage == COFF_STORAGE_EXTERNAL, "a weak name falls back to one that link.exe can see too" );

	}

	report.expect ( weak > 0, "the unit has weak names" );
	link_runs ( report, objects, "shared.exe", 66, "selectany data and __forceinline functions are one object in the program" );

}

void tests::link_imports_from_system_libraries ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	code::link_options options;

	code::system_library_folders ( options.library_folders );

	if ( options.library_folders.empty ( ) ) {

		report.skip ( "the Windows SDK's import libraries are not installed" );

		return;

	}

	stock::list < code::coff_object > objects;

	if ( !link_compile ( "extern \"C\" unsigned long GetCurrentProcessId ( );\nextern \"C\" __declspec ( dllexport ) unsigned long lathe_process ( ) {\n\treturn GetCurrentProcessId ( );\n}\n", "process.cpp", objects.emplace ( ), report ) )
		return;

	code::problems problems;
	stock::list < uint8_t > image;

	options.output = stock::text ( "process.dll" );
	options.libraries.push ( stock::text ( "kernel32" ) );

	if ( !report.expect ( code::link_image ( objects, options, image, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	code::inspect_image seen;
	stock::writer why;
	bool named = false;

	report.expect ( code::inspect_read ( image.data ( ), image.count ( ), seen, why ), why.get ( ) );

	for ( const code::inspect_import& one : seen.imports )
		named = named || ( one.name == "GetCurrentProcessId" && code::link_lower ( one.dll ) == "kernel32.dll" );

	report.expect ( named && seen.imports.count ( ) == 1, "only the one function used is imported from kernel32.lib" );

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	stock::text path = stock::path_join ( root, "process.dll" );

	if ( report.expect ( link_write ( path, image ), "the DLL is written" ) ) {

		void* library = os::library_open ( path.get ( ) );

		if ( report.expect ( library != nullptr, "the system loads the DLL and binds its import" ) ) {

			using asked = uint32_t ( * ) ( );
			asked process = reinterpret_cast < asked > ( os::library_find ( library, "lathe_process" ) );

			report.expect ( process && process ( ) == os::process_id ( ), "the call through the import thunk reaches kernel32" );
			os::library_close ( library );

		}

	}

	os::folder_remove_tree ( root );

}

bool tests::link_compile_with_clang ( const code::toolset& tools, const stock::text& root, const char* letters, stock::text& object_path, check& report, os::system_kind system ) {

	stock::text source_path = stock::path_join ( root, "made.cpp" );
	os::process clang;
	os::spawn_settings settings;
	const char* arguments [ 10 ] = { system == os::system_kind::LINUX ? "--target=x86_64-linux-gnu" : "--target=x86_64-pc-windows-msvc", "-c", "-O2", "-std=c++20", "-ffreestanding", "-fno-exceptions", system == os::system_kind::LINUX ? "-frtti" : "-fno-rtti", "-fno-stack-protector", "-nostdinc", "-o" };

	object_path = stock::path_join ( root, "made.obj" );
	os::file_replace ( source_path, letters, stock::length ( letters ) );
	settings.program = tools.clang;

	for ( const char* one : arguments )
		settings.arguments.push ( stock::text ( one ) );

	settings.arguments.push ( object_path );
	settings.arguments.push ( source_path );

	return report.expect ( clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0, clang.error_text ( ).get ( ) );

}
bool tests::link_compile_with_cl ( const stock::text& compiler, const stock::text& root, const char* letters, stock::text& object_path, check& report ) {

	const char* const arguments [ 6 ] = { "/nologo", "/c", "/O2", "/std:c++20", "/GR-", "/GS-" };
	stock::text source_path = stock::path_join ( root, "cl.cpp" );
	os::process running;
	os::spawn_settings settings;

	object_path = stock::path_join ( root, "cl.obj" );
	os::file_replace ( source_path, letters, stock::length ( letters ) );
	settings.program = compiler;

	for ( const char* one : arguments )
		settings.arguments.push ( stock::text ( one ) );

	settings.arguments.push ( stock::text ( stock::writer ( ).add ( "/Fo" ).add ( object_path ).get ( ) ) );
	settings.arguments.push ( source_path );

	return report.expect ( running.start ( settings ) && running.wait ( 120000000000ll ) && running.exit_code ( ) == 0, "cl compiles its half" );

}

void tests::link_across_compilers ( check& report, const char* shared, const char* const* halves, int32_t expected, const char* what ) {

	code::toolset tools;
	stock::text root;
	stock::text studio;
	bool has_clang = code::tools_find ( code::tool_places_here ( nullptr ), tools );
	bool has_cl = code::system_windows_tools ( studio );
	stock::text cl = stock::path_join ( studio, "bin/Hostx64/x64/cl.exe" );

	has_cl = has_cl && os::file_exists ( cl );

	if ( !has_clang && !has_cl ) {

		report.skip ( "neither clang nor cl is installed" );

		return;

	}

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	for ( int32_t way = 0; way < 8; way++ ) {

		int32_t theirs = way & 1;
		int32_t first = ( way >> 1 ) & 1;
		bool by_cl = way >= 4;

		if ( by_cl ? !has_cl : !has_clang )
			continue;

		stock::writer letters [ 2 ];
		stock::list < code::coff_object > objects;
		stock::list < uint8_t > bytes;
		stock::text object_path;
		stock::writer why;
		code::coff_object made [ 2 ];

		for ( int32_t i = 0; i < 2; i++ )
			letters [ i ].add ( shared ).add ( halves [ i ] );

		bool fine = link_compile ( letters [ 1 - theirs ].get ( ), "ours.cpp", made [ 1 - theirs ], report ) && ( by_cl ? link_compile_with_cl ( cl, root, letters [ theirs ].get ( ), object_path, report ) : link_compile_with_clang ( tools, root, letters [ theirs ].get ( ), object_path, report ) );

		if ( !fine || !report.expect ( os::file_load ( object_path, bytes ) == os::file_error::NONE, "the other compiler's object is there" ) || !report.expect ( code::coff_read ( bytes.data ( ), bytes.count ( ), "theirs.obj", made [ theirs ], why ), why.get ( ) ) )
			break;

		objects.push ( made [ first ] );
		objects.push ( made [ 1 - first ] );
		link_runs ( report, objects, "mixed.exe", expected, what );

	}

	os::folder_remove_tree ( root );

}

void tests::link_builds_virtual_bases_across_compilers ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	const char* shared =
		"extern int seen;\n"
		"extern int gone;\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size );\n"
		"void operator delete ( void* at ) noexcept;\n"
		"void operator delete ( void* at, decltype ( sizeof ( 0 ) ) size ) noexcept;\n"
		"struct base { int k = 1; virtual int f ( ) { return k; } virtual int f ( int x ) { return x + k; } virtual ~base ( ) { gone += k; } };\n"
		"int ask ( base* p );\n"
		"struct part : virtual base { int m = 2; part ( ); int f ( ) override; ~part ( ); };\n"
		"struct whole : part { int pad [ 5 ] = { 4 }; whole ( ); int f ( int x ) override; ~whole ( ); };\n"
		"base* make_part ( );\nvoid drop ( base* at );\n";
	const char* const halves [ 2 ] = {
		"int ask ( base* p ) { return p->f ( ) * 10 + p->f ( 2 ); }\n"
		"part::part ( ) { seen += ask ( this ); }\nint part::f ( ) { return m * 10 + k; }\npart::~part ( ) { gone += ask ( this ); }\n"
		"base* make_part ( ) { return new part; }\nvoid drop ( base* at ) { delete at; }\n",
		"int seen = 0;\nint gone = 0;\nint freed = 0;\nalignas ( 16 ) char heap [ 96 ];\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return heap; }\n"
		"void operator delete ( void* at ) noexcept { freed += at == heap ? 1 : 5000; }\n"
		"void operator delete ( void* at, decltype ( sizeof ( 0 ) ) size ) noexcept { freed += at == heap && ( size == sizeof ( part ) || size == sizeof ( whole ) ) ? 1 : 5000; }\n"
		"whole::whole ( ) { seen += ask ( this ); }\nint whole::f ( int x ) { return x * pad [ 0 ]; }\nwhole::~whole ( ) { gone += ask ( this ); }\n"
		"int main ( ) { base* one = new whole; int said = ask ( one ); drop ( one ); base* two = make_part ( ); said += ask ( two ); delete two; return seen + said + gone + freed; }\n"
	};

	link_across_compilers ( report, shared, halves, 1723, "a class of one compiler with a virtual base is built, asked and destroyed as part of a class of the other" );

}
void tests::link_deletes_through_a_second_base_across_compilers ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	const char* shared =
		"extern int gone;\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size );\n"
		"void operator delete ( void* at ) noexcept;\n"
		"void operator delete ( void* at, decltype ( sizeof ( 0 ) ) size ) noexcept;\n"
		"struct left { int l = 1; virtual int last ( ) { return 5; } };\n"
		"struct right { int r = 2; virtual ~right ( ) { gone += 10 * r; } };\n"
		"struct both : left, right { int b = 3; ~both ( ) { gone += b + l; } };\n"
		"right* make_one ( );\nright* make_two ( );\nvoid drop_one ( right* at );\nvoid drop_two ( right* at );\n";
	const char* const halves [ 2 ] = {
		"right* make_one ( ) { return new both; }\nvoid drop_one ( right* at ) { delete at; }\n",
		"int gone = 0;\nint freed = 0;\nalignas ( 16 ) char heap [ 64 ];\n"
		"void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return heap; }\n"
		"void operator delete ( void* at ) noexcept { freed += at == heap ? 1 : 50; }\n"
		"void operator delete ( void* at, decltype ( sizeof ( 0 ) ) size ) noexcept { freed += at == heap && size == sizeof ( both ) ? 1 : 50; }\n"
		"right* make_two ( ) { return new both; }\nvoid drop_two ( right* at ) { delete at; }\n"
		"int main ( ) { drop_two ( make_one ( ) ); drop_one ( make_two ( ) ); drop_one ( make_one ( ) ); drop_two ( make_two ( ) ); return gone + freed; }\n"
	};
	link_across_compilers ( report, shared, halves, 100, "every object is destroyed once, derived first, and its own start is freed, whichever object comes first" );

}

void tests::link_reads_clang_objects_and_lld_reads_ours ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	code::toolset tools;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "clang and lld are not installed" );

		return;

	}

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	const char* source =
		"inline int helper ( int x ) { return x + 100; }\n"
		"int counter = 5;\n"
		"extern \"C\" __declspec ( dllexport ) int clang_add ( int a, int b ) { return a * b + helper ( counter++ ); }\n"
		"extern \"C\" __declspec ( dllexport ) const char* clang_word ( ) { return \"word\"; }\n";
	stock::text object_path;

	if ( link_compile_with_clang ( tools, root, source, object_path, report ) ) {

		stock::list < stock::text > paths;
		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		paths.push ( object_path );
		options.output = stock::text ( "made.dll" );

		if ( report.expect ( code::link_files ( paths, options, image, problems ), link_problems_text ( problems ).get ( ) ) ) {

			stock::text path = stock::path_join ( root, "made.dll" );

			link_write ( path, image );

			void* library = os::library_open ( path.get ( ) );

			if ( report.expect ( library != nullptr, "the DLL linked from clang's object loads" ) ) {

				using two = int32_t ( * ) ( int32_t, int32_t );
				using word = const char* ( * ) ( );
				two add = reinterpret_cast < two > ( os::library_find ( library, "clang_add" ) );
				word said = reinterpret_cast < word > ( os::library_find ( library, "clang_word" ) );

				if ( report.expect ( add && said, "clang's exports are found" ) ) {

					report.same ( add ( 3, 4 ), 117, "clang's code runs with its data" );
					report.same ( add ( 3, 4 ), 118, "and its global keeps counting" );
					report.expect ( stock::equal ( said ( ), "word" ), "a string from clang's read-only data" );

				}

				os::library_close ( library );

			}

		}

	}

	code::coff_object ours;

	if ( link_compile ( "extern \"C\" __declspec ( dllexport ) int lathe_mix ( int a, int b ) {\n\treturn ( a ^ b ) * 3 + a;\n}\n", "ours.cpp", ours, report ) ) {

		stock::list < uint8_t > bytes;
		stock::text ours_path = stock::path_join ( root, "ours.obj" );
		stock::text dll_path = stock::path_join ( root, "ours.dll" );
		os::process lld;
		os::spawn_settings linking;
		const char* fixed [ 5 ] = { "/nologo", "/dll", "/noentry", "/nodefaultlib", "/machine:x64" };

		code::coff_write ( ours, bytes );
		link_write ( ours_path, bytes );
		linking.program = tools.lld;

		for ( const char* one : fixed )
			linking.arguments.push ( stock::text ( one ) );

		linking.arguments.push ( stock::writer ( ).add ( "/out:" ).add ( dll_path ).take ( ) );
		linking.arguments.push ( ours_path );

		if ( report.expect ( lld.start ( linking ) && lld.wait ( SUITE_PATIENCE ) && lld.exit_code ( ) == 0, lld.output_text ( ).get ( ) ) ) {

			void* library = os::library_open ( dll_path.get ( ) );

			if ( report.expect ( library != nullptr, "lld links Lathe's object into a DLL that loads" ) ) {

				using two = int32_t ( * ) ( int32_t, int32_t );
				two mix = reinterpret_cast < two > ( os::library_find ( library, "lathe_mix" ) );

				report.expect ( mix && mix ( 12, 10 ) == 30, "and Lathe's code runs from it" );
				os::library_close ( library );

			}

		}

	}

	os::folder_remove_tree ( root );

}

void tests::link_joins_clang_cpp_by_msvc_names ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	code::toolset tools;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "clang and lld are not installed" );

		return;

	}

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-names", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	const char* shared =
		"struct pair_t { int a; int b; int sum ( ) const; };\n"
		"struct counter_t { virtual int step ( int x ); int base = 1; };\n"
		"namespace geo { int area ( const pair_t& p ); }\n"
		"int lathe_twice ( int x );\n"
		"extern int total_seen;\n"
		"struct left_b { virtual int lf ( ); int l = 1; };\n"
		"struct right_b { virtual int rf ( ); int r = 2; };\n"
		"struct mixed : left_b, right_b { int rf ( ) override; int m = 3; };\n"
		"struct other : left_b, right_b { int rf ( ) override; int o = 4; };\n";
	stock::writer theirs;
	stock::writer ours;

	theirs.add ( shared );
	theirs.add ( "int pair_t::sum ( ) const { return a + b; }\n" );
	theirs.add ( "int counter_t::step ( int x ) { total_seen += x; return x + base; }\n" );
	theirs.add ( "int left_b::lf ( ) { return l; }\nint right_b::rf ( ) { return r; }\nint mixed::rf ( ) { return r * 10 + m; }\n" );
	theirs.add ( "int lathe_run ( int k );\nint lathe_mixed ( );\n" );
	theirs.add ( "extern \"C\" __declspec ( dllexport ) int mixed_run ( int k ) { pair_t p { k, 2 }; return lathe_twice ( p.sum ( ) ) + geo::area ( p ) + lathe_run ( k ) * 1000; }\n" );
	theirs.add ( "extern \"C\" __declspec ( dllexport ) int mixed_bases ( ) { other y; right_b* q = &y; return lathe_mixed ( ) * 10 + q->rf ( ); }\n" );
	ours.add ( shared );
	ours.add ( "int total_seen = 0;\n" );
	ours.add ( "int lathe_twice ( int x ) { return x * 2; }\n" );
	ours.add ( "namespace geo { int area ( const pair_t& p ) { return p.a * p.b + p.sum ( ); } }\n" );
	ours.add ( "int lathe_run ( int k ) { counter_t c; counter_t* p = &c; int s = p->step ( k ); return s + total_seen; }\n" );
	ours.add ( "int other::rf ( ) { return r + o; }\n" );
	ours.add ( "int lathe_mixed ( ) { mixed x; right_b* p = &x; return p->rf ( ) * 100 + x.rf ( ); }\n" );

	stock::text source_path = stock::path_join ( root, "theirs.cpp" );
	stock::text object_path = stock::path_join ( root, "theirs.obj" );
	stock::text ours_path = stock::path_join ( root, "ours.obj" );
	os::process clang;
	os::spawn_settings settings;
	const char* arguments [ 9 ] = { "--target=x86_64-pc-windows-msvc", "-c", "-O2", "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-stack-protector", "-nostdinc", "-o" };
	code::coff_object made;

	os::file_replace ( source_path, theirs.get ( ), theirs.size ( ) );
	settings.program = tools.clang;

	for ( const char* one : arguments )
		settings.arguments.push ( stock::text ( one ) );

	settings.arguments.push ( object_path );
	settings.arguments.push ( source_path );

	bool compiled = clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0;

	if ( report.expect ( compiled, stock::writer ( ).add ( "clang compiles the other half: " ).add ( clang.error_text ( ) ).take ( ).get ( ) ) && link_compile ( ours.get ( ), "ours.cpp", made, report ) ) {

		stock::list < uint8_t > bytes;
		stock::list < stock::text > paths;
		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		code::coff_write ( made, bytes );
		link_write ( ours_path, bytes );
		paths.push ( object_path );
		paths.push ( ours_path );
		options.output = stock::text ( "mixed.dll" );

		bool linked = code::link_files ( paths, options, image, problems );

		if ( report.expect ( linked, stock::writer ( ).add ( "the two objects link: " ).add ( link_problems_text ( problems ) ).take ( ).get ( ) ) ) {

			stock::text path = stock::path_join ( root, "mixed.dll" );

			link_write ( path, image );

			void* library = os::library_open ( path.get ( ) );

			if ( report.expect ( library != nullptr, "a DLL linked from clang's C++ object and Lathe's loads" ) ) {

				using one = int32_t ( * ) ( int32_t );
				using none = int32_t ( * ) ( );
				one run = reinterpret_cast < one > ( os::library_find ( library, "mixed_run" ) );
				none bases = reinterpret_cast < none > ( os::library_find ( library, "mixed_bases" ) );

				report.expect ( run && run ( 5 ) == 11031, "clang's code calls Lathe's functions in namespaces and by reference, Lathe's calls clang's member and virtual functions, and both share a global, all by their MSVC names" );
				report.expect ( bases && bases ( ) == 23236, "an override of a second base's function takes this at that base, as MSVC has it, whichever compiler made the function or the table" );
				os::library_close ( library );

			}

		}

	}

	os::folder_remove_tree ( root );

}

void tests::link_reads_clang_rtti ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	code::toolset tools;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "clang and lld are not installed" );

		return;

	}

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rtti", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	const char* shared =
		"namespace std { class type_info { public: virtual ~type_info ( ); const char* raw_name ( ) const { return decorated; } private: mutable void* undecorated; char decorated [ 1 ]; }; }\n"
		"struct animal { virtual int legs ( ) const; virtual ~animal ( ) { } };\n"
		"struct bird : animal { int legs ( ) const override; int wings = 2; };\n"
		"struct dog : animal { int legs ( ) const override; };\n"
		"animal* clang_bird ( );\n"
		"const std::type_info* clang_bird_type ( );\n";
	stock::writer theirs;
	stock::writer ours;

	theirs.add ( shared );
	theirs.add ( "int animal::legs ( ) const { return 0; }\nint bird::legs ( ) const { return 2; }\nint dog::legs ( ) const { return 4; }\n" );
	theirs.add ( "bird the_bird;\nanimal* clang_bird ( ) { return &the_bird; }\nconst std::type_info* clang_bird_type ( ) { return &typeid ( bird ); }\n" );
	ours.add ( shared );
	ours.add ( "void operator delete ( void* p, unsigned long long n ) noexcept { }\nextern \"C\" int atexit ( void ( *done ) ( ) ) { return 0; }\n" );
	ours.add ( "extern \"C\" __declspec ( dllexport ) int rtti_mix ( ) { animal* a = clang_bird ( ); bird* b = dynamic_cast < bird* > ( a ); dog* d = dynamic_cast < dog* > ( a ); int same = &typeid ( *a ) == clang_bird_type ( ); return ( b != nullptr ) + ( d == nullptr ) * 10 + same * 100 + b->wings * 1000 + b->legs ( ) * 10000; }\n" );

	stock::text source_path = stock::path_join ( root, "theirs.cpp" );
	stock::text object_path = stock::path_join ( root, "theirs.obj" );
	stock::text ours_path = stock::path_join ( root, "ours.obj" );
	os::process clang;
	os::spawn_settings settings;
	const char* arguments [ 9 ] = { "--target=x86_64-pc-windows-msvc", "-c", "-O2", "-ffreestanding", "-fno-exceptions", "-frtti", "-fno-stack-protector", "-nostdinc", "-o" };
	code::coff_object made;

	os::file_replace ( source_path, theirs.get ( ), theirs.size ( ) );
	settings.program = tools.clang;

	for ( const char* one : arguments )
		settings.arguments.push ( stock::text ( one ) );

	settings.arguments.push ( object_path );
	settings.arguments.push ( source_path );

	bool compiled = clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0;

	if ( report.expect ( compiled, stock::writer ( ).add ( "clang compiles the other half: " ).add ( clang.error_text ( ) ).take ( ).get ( ) ) && link_compile ( ours.get ( ), "ours.cpp", made, report ) ) {

		stock::list < uint8_t > bytes;
		stock::list < stock::text > paths;
		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		code::coff_write ( made, bytes );
		link_write ( ours_path, bytes );
		paths.push ( object_path );
		paths.push ( ours_path );
		options.output = stock::text ( "rtti.dll" );

		bool linked = code::link_files ( paths, options, image, problems );

		if ( report.expect ( linked, stock::writer ( ).add ( "the two objects link: " ).add ( link_problems_text ( problems ) ).take ( ).get ( ) ) ) {

			stock::text path = stock::path_join ( root, "rtti.dll" );

			link_write ( path, image );

			void* library = os::library_open ( path.get ( ) );

			if ( report.expect ( library != nullptr, "a DLL with clang's run-time type information and Lathe's loads" ) ) {

				using none = int32_t ( * ) ( );
				none mix = reinterpret_cast < none > ( os::library_find ( library, "rtti_mix" ) );

				report.expect ( mix && mix ( ) == 22111, "Lathe's dynamic_cast and typeid read the locators, hierarchies and type descriptors clang made, and the descriptors are one object for both" );
				os::library_close ( library );

			}

		}

	}

	os::folder_remove_tree ( root );

}

void tests::link_shares_member_pointers_with_clang ( check& report ) {

	const char* shared =
		"struct one { int a, b; int f ( int k ) { return a + k; } virtual int v ( ) { return 10; } };\n"
		"struct two { long long pad; int c; virtual int w ( int k ) { return c * k; } };\n"
		"struct both : one, two { int d; int h ( ) noexcept { return d; } int v ( ) override { return 20; } int w ( int k ) override { return c * k + 1; } };\n"
		"struct root { int r; virtual int q ( ) { return 5; } };\n"
		"struct left : virtual root { int l; int ml ( ) { return l; } };\n"
		"struct lead { virtual int zz ( ) { return 1; } int e; };\n"
		"struct right : lead, virtual root { int z; int q ( ) override { return 6; } virtual int own ( ) { return z + 1; } };\n"
		"struct joined : right, left { int j; int q ( ) override { return 7; } int own ( ) override { return j + 1; } };\n"
		"typedef int ( one::*single ) ( int );\ntypedef int ( both::*several ) ( );\ntypedef int ( both::*quiet ) ( ) noexcept;\ntypedef int ( joined::*open ) ( );\ntypedef int both::*near;\ntypedef int joined::*far;\n"
		"int MADE_take ( single a, several b, open c, near d, far e, one& x, both& y, joined& z ) {\n\treturn ( x.*a ) ( 3 ) + 10 * ( y.*b ) ( ) + 1000 * ( z.*c ) ( ) + 100000 * ( y.*d ) + 1000000 * ( z.*e );\n}\n"
		"single MADE_single ( ) {\n\treturn &one::f;\n}\nquiet MADE_quiet ( ) {\n\treturn &both::h;\n}\nnear MADE_near ( ) {\n\treturn &both::c;\n}\n"
		"several MADE_several ( int k ) {\n\treturn k ? static_cast < several > ( &one::v ) : &both::h;\n}\n"
		"bool MADE_equal ( open a, open b, far c, far d ) {\n\treturn a == b && c == d;\n}\n"
		"open MADE_open [ 3 ] = { &joined::q, &right::own, &left::ml };\nfar MADE_far [ 3 ] = { &joined::l, &joined::z, nullptr };\n";
	const char* asks =
		"int theirs_take ( single a, several b, open c, near d, far e, one& x, both& y, joined& z );\nsingle theirs_single ( );\nquiet theirs_quiet ( );\nnear theirs_near ( );\nseveral theirs_several ( int k );\nbool theirs_equal ( open a, open b, far c, far d );\n"
		"extern open theirs_open [ 3 ];\nextern far theirs_far [ 3 ];\n"
		"int main ( ) {\n\tone x;\n\tboth y;\n\tjoined z;\n\tx.a = 1;\n\ty.c = 3;\n\ty.d = 4;\n\tz.l = 5;\n\tz.z = 6;\n\tz.j = 7;\n\tint right [ 2 ] = { 5307044, 6308204 };\n\n"
		"\tfor ( int k = 0; k < 2; k++ ) {\n"
		"\t\tif ( ours_take ( theirs_single ( ), theirs_several ( k ), theirs_open [ k ], theirs_near ( ), theirs_far [ k ], x, y, z ) != right [ k ] )\n\t\t\treturn k + 1;\n"
		"\t\tif ( theirs_take ( ours_single ( ), ours_several ( k ), ours_open [ k ], ours_near ( ), ours_far [ k ], x, y, z ) != right [ k ] )\n\t\t\treturn k + 3;\n\t}\n\n"
		"\tfor ( int k = 0; k < 3; k++ )\n\t\tif ( !ours_equal ( ours_open [ k ], theirs_open [ k ], ours_far [ k ], theirs_far [ k ] ) || !theirs_equal ( ours_open [ k ], theirs_open [ k ], ours_far [ k ], theirs_far [ k ] ) )\n\t\t\treturn k + 5;\n\n"
		"\treturn ( y.*theirs_quiet ( ) ) ( ) == 4 && ( z.*theirs_open [ 2 ] ) ( ) == 5 ? 100 : 8;\n}\n";
	code::toolset tools;
	stock::text root;
	stock::text object_path;
	stock::writer ours;
	stock::writer theirs;
	stock::writer why;
	stock::list < uint8_t > bytes;
	stock::list < code::coff_object > objects;

	if ( !link_windows ( report ) )
		return;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "clang and lld are not installed" );

		return;

	}

	if ( !report.expect ( os::folder_temp_make ( "lathe-link", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	for ( const char* at = shared; *at; at++ ) {

		if ( stock::text ( at ).starts ( "MADE" ) ) {

			ours.add ( "ours" );
			theirs.add ( "theirs" );
			at += 3;

		} else {

			ours.letter ( *at );
			theirs.letter ( *at );

		}

	}

	ours.add ( asks );

	if ( link_compile_with_clang ( tools, root, theirs.get ( ), object_path, report ) && report.expect ( os::file_load ( object_path, bytes ) == os::file_error::NONE, "clang's object is there" ) ) {

		bool read = code::coff_read ( bytes.data ( ), bytes.count ( ), "theirs.obj", objects.emplace ( ), why );

		if ( report.expect ( read, why.get ( ) ) && link_compile ( ours.get ( ), "ours.cpp", objects.emplace ( ), report ) )
			link_runs ( report, objects, "shares.exe", 100, "pointers to members made by one compiler work in the other's code" );

	}

	os::folder_remove_tree ( root );

}
void tests::link_reports_missing_and_doubled_symbols ( check& report ) {

	stock::list < code::coff_object > objects;

	if ( !link_compile ( "int h ( );\nint f ( ) {\n\treturn 1;\n}\nextern \"C\" __declspec ( dllexport ) int g ( ) {\n\treturn f ( ) + h ( );\n}\n", "a.cpp", objects.emplace ( ), report ) )
		return;

	if ( !link_compile ( "int f ( ) {\n\treturn 2;\n}\n", "b.cpp", objects.emplace ( ), report ) )
		return;

	code::link_options options;
	code::problems problems;
	stock::list < uint8_t > image;

	report.expect ( !code::link_image ( objects, options, image, problems ), "the link fails" );
	report.expect ( problems.has ( "?f@@YAHXZ is defined in both a.cpp and b.cpp" ), link_problems_text ( problems ).get ( ) );
	report.expect ( problems.has ( "undefined symbol ?h@@YAHXZ, used by a.cpp" ), link_problems_text ( problems ).get ( ) );

	options.exports.push ( stock::text ( "nothing_here" ) );
	objects.pop ( );
	problems.clear ( );
	report.expect ( !code::link_image ( objects, options, image, problems ) && problems.has ( "undefined symbol nothing_here" ), link_problems_text ( problems ).get ( ) );

}

void tests::link_survives_damaged_objects ( check& report ) {

	code::coff_object made;

	if ( !link_compile ( "int table [ 3 ] = { 1, 2, 3 };\nint* middle = &table [ 1 ];\ninline int twice ( int x ) {\n\treturn x * 2;\n}\nextern \"C\" __declspec ( dllexport ) int lathe_value ( int x ) {\n\tint local [ 4 ] = { x, 1, 2, 3 };\n\treturn twice ( local [ x & 3 ] ) + *middle;\n}\n", "damaged.cpp", made, report ) )
		return;

	stock::list < uint8_t > clean;
	stock::random_state random = stock::random_seeded ( 77 );
	int32_t read = 0;
	int32_t linked = 0;

	code::coff_write ( made, clean );

	for ( int32_t round = 0; round < 400; round++ ) {

		stock::list < uint8_t > bytes = clean;
		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( random, 8 ) );

		for ( int32_t c = 0; c < changes; c++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) );

			bytes [ at ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		}

		if ( round % 10 == 9 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		code::coff_object back;
		stock::writer why;

		if ( !code::coff_read ( bytes.data ( ), bytes.count ( ), "damaged.obj", back, why ) )
			continue;

		read++;

		stock::list < code::coff_object > objects;
		code::link_options options;
		code::problems problems;
		stock::list < uint8_t > image;

		objects.push ( back );

		if ( code::link_image ( objects, options, image, problems ) )
			linked++;

	}

	report.expect ( read > 0 && linked > 0, stock::writer ( ).add ( "400 damaged objects end without a crash; " ).number ( read ).add ( " still read and " ).number ( linked ).add ( " still linked" ).get ( ) );

}

void tests::link_keeps_lambdas_of_two_files_apart ( check& report ) {

	const char* shared =
		"template < class type > int run ( type call ) {\n\treturn call ( );\n}\n"
		"template < class type > int count ( type ) {\n\tstatic int calls = 0;\n\treturn ++calls;\n}\n"
		"inline auto counter = [ n = 0 ] ( ) mutable {\n\treturn ++n;\n};\n"
		"template < class type > inline auto tag = [ ] {\n\treturn static_cast < int > ( sizeof ( type ) );\n};\n"
		"struct part {\n\tstatic inline auto kept = [ n = 0 ] ( ) mutable {\n\t\treturn n += 2;\n\t};\n};\n";
	stock::list < code::coff_object > objects;
	stock::writer first;
	stock::writer second;

	first.add ( shared ).add ( "auto own = [ ] {\n\treturn 1;\n};\nint second ( );\nint main ( ) {\n\tint before = counter ( ) + part::kept ( ) + count ( tag < int > );\n\treturn before * 10 + run ( own ) * 100 + second ( );\n}\n" );
	second.add ( shared ).add ( "auto own = [ ] {\n\treturn 2;\n};\nint second ( ) {\n\treturn counter ( ) + part::kept ( ) + count ( tag < int > ) - run ( own );\n}\n" );

	if ( link_compile ( first.get ( ), "first.cpp", objects.emplace ( ), report, os::system_now ( ) ) && link_compile ( second.get ( ), "second.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		link_runs ( report, objects, "lambdas.exe", 146, "a lambda of a plain variable belongs to its file, and one of an inline variable, a static member or a variable template to the program" );

}

void tests::link_keeps_constants_of_two_files_apart ( check& report ) {

	const char* shared = "namespace kit {\n\textern const unsigned char table [ 3 ];\n\textern const int size;\n}\n";
	stock::list < code::coff_object > objects;
	stock::writer first;
	stock::writer second;

	first.add ( shared ).add ( "constexpr int limit = 5;\nint second ( );\nint main ( ) {\n\tconst int* volatile own = &limit;\n\treturn *own + second ( ) * 10 + kit::table [ 2 ] + kit::size;\n}\n" );
	second.add ( shared ).add ( "constexpr unsigned char kit::table [ 3 ] = { 1, 2, 4 };\nconstexpr int kit::size = 3;\nconstexpr int limit = 9;\nint second ( ) {\n\tconst int* volatile own = &limit;\n\treturn *own;\n}\n" );

	if ( link_compile ( first.get ( ), "first.cpp", objects.emplace ( ), report, os::system_now ( ) ) && link_compile ( second.get ( ), "second.cpp", objects.emplace ( ), report, os::system_now ( ) ) )
		link_runs ( report, objects, "constants.exe", 102, "a constexpr variable belongs to its file, and to the program when it was declared extern" );

}

void tests::link_shares_local_statics_across_compilers ( check& report ) {

	if ( !link_windows ( report ) )
		return;

	const char* shared =
		"inline int next ( ) { static int kept = 0; return ++kept; }\n"
		"inline int step ( int x ) { if ( x > 1 ) { static int big = 10; return big++; } for ( int i = 0; i < 1; i++ ) { static int small = 20; x += small++; } return x; }\n"
		"struct box { static int count ( ) { { static int held = 3; held++; return held; } } };\n"
		"extern \"C\" inline int plain ( ) { static int kept = 5; return kept++; }\n"
		"int other ( );\n";
	const char* const halves [ 2 ] = {
		"int other ( ) { next ( ); step ( 2 ); step ( 0 ); box::count ( ); plain ( ); return 0; }\n",
		"int main ( ) { other ( ); other ( ); return next ( ) + step ( 2 ) + step ( 0 ) + box::count ( ) + plain ( ); }\n"
	};

	link_across_compilers ( report, shared, halves, 50, "a static of an inline function is one object, whichever compiler made each file" );

}

void tests::link_names_local_statics_as_windows_does ( check& report ) {

	const char* letters = R"(
		int seed ( int );
		inline int kept ( int x ) {
			static int first = seed ( x );
			int row [ 2 ] = { 1, 2 };
			for ( int one : row ) { static int ranged = 1; x += ranged++ + one; }
			do { static int turned = 1; x += turned++; } while ( x < 9 );
			switch ( x ) { case 1: { static int tenth = 1; x += tenth++; } break; default: { static int other = 1; x += other++; } }
			{ static int last = seed ( x ); x += last; }
			struct inside { int m ( ) { static int deep = 1; return deep++; } };
			return x + first + inside ( ).m ( );
		}
		template < class type > int chosen ( type v ) {
			if constexpr ( sizeof ( type ) == 8 ) { static int wide = 1; v += wide++; } else { static int thin = 1; v += thin++; }
			{ static int after = 1; v += after++; }
			return static_cast < int > ( v );
		}
		inline int plain_choice ( int v ) { if constexpr ( sizeof ( v ) == 4 ) { static int taken = 1; v += taken++; } else { { } } { static int after = 1; v += after++; } return v; }
		extern "C" inline int plain ( ) { static int kept = 1; return kept++; }
		struct held { int n; };
		inline held& single ( held& ) { static held only; return only; }
		int main ( ) { held one { 1 }; return kept ( 1 ) + chosen ( 1 ) + chosen ( 1ll ) + plain_choice ( 1 ) + plain ( ) + single ( one ).n; }
	)";
	const char* names [ ] = {
		"?first@?1??kept@@YAHH@Z@4HA", "?$TSS0@?1??kept@@YAHH@Z@4HA", "?ranged@?5??kept@@YAHH@Z@4HA", "?turned@?7??kept@@YAHH@Z@4HA", "?tenth@?L@??kept@@YAHH@Z@4HA", "?other@?M@??kept@@YAHH@Z@4HA",
		"?last@?N@??kept@@YAHH@Z@4HA", "?$TSS2@?N@??kept@@YAHH@Z@4HA", "?deep@?1??m@inside@?1??kept@@YAHH@Z@QEAAHXZ@4HA", "?thin@?2???$chosen@H@@YAHH@Z@4HA", "?after@?3???$chosen@H@@YAHH@Z@4HA",
		"?wide@?2???$chosen@_J@@YAH_J@Z@4HA", "?after@?3???$chosen@_J@@YAH_J@Z@4HA", "?taken@?4??plain_choice@@YAHH@Z@4HA", "?after@?8??plain_choice@@YAHH@Z@4HA", "?kept@?1??plain@@9@4HA", "?only@?1??single@@YAAEAUheld@@AEAU2@@Z@4U2@A"
	};
	code::unit_settings settings;
	code::problems problems;
	code::coff_object made;

	settings.system = os::system_kind::WINDOWS;
	settings.optimize = false;

	if ( !report.expect ( code::units_compile_text ( "statics.cpp", letters, stock::length ( letters ), settings, made, problems ), link_problems_text ( problems ).get ( ) ) )
		return;

	for ( const char* wanted : names ) {

		bool found = false;

		for ( const code::coff_symbol& one : made.symbols )
			found = found || one.name == wanted;

		report.expect ( found, wanted );

	}

}

void tests::link_names_lambdas_after_their_owner ( check& report ) {

	const char* letters = R"(
		template < class type > int run ( type& call ) { return call ( ); }
		inline auto counter = [ n = 0 ] ( ) mutable { return ++n; };
		template < class type > inline auto sized = [ ] { return static_cast < int > ( sizeof ( type ) ); };
		struct s { static inline auto held = [ ] { return 8; }; int field = [ ] { return 9; } ( ); };
		template < class type > struct part { static inline auto kept = [ ] { return static_cast < int > ( sizeof ( type ) ); }; };
		int main ( ) { s one; return run ( counter ) + run ( sized < char > ) + run ( s::held ) + one.field + run ( part < double >::kept ); }
	)";
	const char* names [ 2 ] [ 5 ] = {
		{ "??$run@V<lambda_1>@counter@@@@YAHAEAV<lambda_1>@counter@@@Z", "??$run@V<lambda_1>@?$sized@D@@@@YAHAEAV<lambda_1>@?$sized@D@@@Z", "??$run@V<lambda_1>@held@s@@@@YAHAEAV<lambda_1>@held@s@@@Z", "??R<lambda_1>@field@s@@QEBA?A?<auto>@@XZ", "??$run@V<lambda_1>@kept@?$part@N@@@@YAHAEAV<lambda_1>@kept@?$part@N@@@Z" },
		{ "_Z3runIN7counterMUlvE_EEiRT_", "_Z3runIN5sizedIcEMUlvE_EEiRT_", "_Z3runIN1s4heldMUlvE_EEiRT_", "_ZNK1s5fieldMUlvE_clEv", "_Z3runIN4partIdE4keptMUlvE_EEiRT_" }
	};
	const os::system_kind systems [ 2 ] = { os::system_kind::WINDOWS, os::system_kind::LINUX };

	for ( int32_t s = 0; s < 2; s++ ) {

		code::unit_settings settings;
		code::problems problems;
		code::coff_object made;

		settings.system = systems [ s ];
		settings.optimize = false;

		if ( !report.expect ( code::units_compile_text ( "owners.cpp", letters, stock::length ( letters ), settings, made, problems ), link_problems_text ( problems ).get ( ) ) )
			return;

		for ( const char* wanted : names [ s ] ) {

			bool found = false;

			for ( const code::coff_symbol& one : made.symbols )
				found = found || one.name == wanted;

			report.expect ( found, wanted );

		}

	}

}

void tests::compile_link_tests ( suite& into ) {

	into.add ( "coff_objects_survive_a_round_trip", coff_objects_survive_a_round_trip );
	into.add ( "coff_big_objects_survive_a_round_trip", coff_big_objects_survive_a_round_trip );
	into.add ( "archives_read_members_and_import_entries", archives_read_members_and_import_entries );
	into.add ( "link_makes_a_dll_the_system_loads", link_makes_a_dll_the_system_loads );
	into.add ( "link_makes_a_program_that_runs", link_makes_a_program_that_runs );
	into.add ( "link_keeps_same_named_types_apart", link_keeps_same_named_types_apart );
	into.add ( "link_ends_main_with_zero", link_ends_main_with_zero );
	into.add ( "link_lets_files_share_one_copy", link_lets_files_share_one_copy );
	into.add ( "link_imports_from_system_libraries", link_imports_from_system_libraries );
	into.add ( "link_reads_clang_objects_and_lld_reads_ours", link_reads_clang_objects_and_lld_reads_ours );
	into.add ( "link_builds_virtual_bases_across_compilers", link_builds_virtual_bases_across_compilers );
	into.add ( "link_deletes_through_a_second_base_across_compilers", link_deletes_through_a_second_base_across_compilers );
	into.add ( "link_joins_clang_cpp_by_msvc_names", link_joins_clang_cpp_by_msvc_names );
	into.add ( "link_reads_clang_rtti", link_reads_clang_rtti );
	into.add ( "link_shares_member_pointers_with_clang", link_shares_member_pointers_with_clang );
	into.add ( "link_reports_missing_and_doubled_symbols", link_reports_missing_and_doubled_symbols );
	into.add ( "link_survives_damaged_objects", link_survives_damaged_objects );
	into.add ( "link_keeps_lambdas_of_two_files_apart", link_keeps_lambdas_of_two_files_apart );
	into.add ( "link_keeps_constants_of_two_files_apart", link_keeps_constants_of_two_files_apart );
	into.add ( "link_shares_local_statics_across_compilers", link_shares_local_statics_across_compilers );
	into.add ( "link_names_local_statics_as_windows_does", link_names_local_statics_as_windows_does );
	into.add ( "link_names_lambdas_after_their_owner", link_names_lambdas_after_their_owner );

}