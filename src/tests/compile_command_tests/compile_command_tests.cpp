#include "tests/compile_command_tests/compile_command_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/link/system/system.h"
#include "code/compile/listing/depends/depends.h"
#include "os/files/folders/folders.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

void tests::compile_command_reads_options_from_a_file ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "options.txt" );
	stock::list < uint8_t > bytes;
	const char* letters = "one.obj \"two words.obj\"\r\n-o\n\tmade.exe --stack 8388608\n-DNAME=\"a b\"\n-std=c++23";

	bytes.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) );
	report.expect ( os::file_replace ( path, bytes ) == os::file_error::NONE, "the file is written" );

	stock::list < stock::text > given;
	code::command_options options;
	stock::writer why;

	given.push ( stock::text ( "lathe" ) );
	given.push ( stock::text ( "cc" ) );
	given.push ( stock::text ( "--target=x86_64-windows" ) );
	given.push ( stock::text ( "--windows" ) );
	given.push ( stock::writer ( ).add ( "@" ).add ( path ).take ( ) );
	given.push ( stock::text ( "last.obj" ) );

	bool fine = code::command_parse ( given, 2, options, why );

	report.expect ( fine && options.windows && options.objects.count ( ) == 3, "options from the command line and the file" );
	report.expect ( fine && options.objects [ 1 ] == "two words.obj" && options.objects [ 2 ] == "last.obj", "quotes keep a space and the order is kept" );
	report.expect ( options.output == "made.exe" && options.stack == 8388608, "the output and the stack" );
	report.expect ( options.defines.count ( ) == 1 && options.defines [ 0 ] == "NAME=a b", "quotes inside a word" );
	report.expect ( stock::text ( options.language ) == "202302L", "the version of the language" );
	files_clean ( report, folder );

}

void tests::compile_command_reads_c_by_name_and_by_option ( check& report ) {

	const char* const words [ 3 ] [ 3 ] = { { "-std=c23", "-std=c++26", "-O2" }, { "-x", "c", "-O2" }, { "-x", "c++", "-std=gnu99" } };
	const bool in_c [ 3 ] [ 2 ] = { { true, false }, { true, true }, { false, false } };
	const char* const versions [ 3 ] = { "202311L", "201710L", "199901L" };

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < stock::text > given;
		code::command_options options;
		stock::writer why;

		for ( const char* word : words [ i ] )
			given.push ( stock::text ( word ) );

		given.push ( stock::text ( "one.c" ) );
		given.push ( stock::text ( "two.cpp" ) );

		if ( !report.expect ( code::command_parse ( given, 0, options, why ), stock::text ( why.get ( ), why.size ( ) ).get ( ) ) )
			continue;

		report.expect ( code::command_written_in_c ( options, options.sources [ 0 ] ) == in_c [ i ] [ 0 ] && code::command_written_in_c ( options, options.sources [ 1 ] ) == in_c [ i ] [ 1 ], "the ending of the file says the language unless -x does" );
		report.same ( options.c_language, versions [ i ], "the version of C" );

	}

}

void tests::compile_command_makes_the_same_program_with_any_number_of_jobs ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < uint8_t > programs [ 2 ];
	const int32_t jobs [ 2 ] = { 1, 7 };
	stock::list < stock::text > sources;

	for ( int32_t i = 0; i < COMPILE_COMMAND_FILES; i++ ) {

		stock::writer letters;

		letters.add ( "template < int n > inline int shared ( ) { return n * 2; } int part_" ).number ( i ).add ( " ( ) { return shared < 3 > ( ) + " ).number ( i ).add ( "; }\n" );

		if ( i == 0 ) {

			for ( int32_t k = 1; k < COMPILE_COMMAND_FILES; k++ )
				letters.add ( "int part_" ).number ( k ).add ( " ( );\n" );

			letters.add ( "extern \"C\" int start ( ) { return part_0 ( )" );

			for ( int32_t k = 1; k < COMPILE_COMMAND_FILES; k++ )
				letters.add ( " + part_" ).number ( k ).add ( " ( )" );

			letters.add ( "; }\n" );

		}

		sources.push ( files_in ( folder, stock::writer ( ).add ( "part_" ).number ( i ).add ( ".cpp" ).get ( ) ) );
		report.expect ( os::file_save ( sources.back ( ), letters.get ( ), letters.size ( ) ) == os::file_error::NONE, "a source is written" );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		code::command_options options;
		stock::writer printed;

		options.sources = sources;
		options.jobs = jobs [ i ];
		options.level = 2;
		options.entry = stock::text ( "start" );
		options.output = files_in ( folder, "made.exe" );
		report.same ( code::command_run ( options, printed ), 0, printed.empty ( ) ? "the files are compiled and linked" : printed.get ( ) );
		report.expect ( os::file_load ( options.output, programs [ i ] ) == os::file_error::NONE, "the program is there" );

	}

	report.expect ( !programs [ 0 ].empty ( ) && programs [ 0 ].count ( ) == programs [ 1 ].count ( ) && stock::bytes_equal ( programs [ 0 ].data ( ), programs [ 1 ].data ( ), programs [ 0 ].count ( ) ), "one job and seven make the same bytes" );
	files_clean ( report, folder );

}

void tests::compile_command_tells_errors_in_the_order_of_the_files ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	code::command_options options;
	stock::writer printed;
	int32_t from = 0;

	for ( int32_t i = 0; i < COMPILE_COMMAND_FILES; i++ ) {

		stock::writer letters;

		letters.add ( "int f ( ) { return missing_" ).number ( i ).add ( "; }\n" );
		options.sources.push ( files_in ( folder, stock::writer ( ).add ( "part_" ).number ( i ).add ( ".cpp" ).get ( ) ) );
		report.expect ( os::file_save ( options.sources.back ( ), letters.get ( ), letters.size ( ) ) == os::file_error::NONE, "a source is written" );

	}

	options.jobs = 7;
	report.same ( code::command_run ( options, printed ), 1, "files with errors make no program" );

	stock::text told = printed.take ( );

	for ( int32_t i = 0; i < COMPILE_COMMAND_FILES; i++ ) {

		int32_t at = told.find ( stock::writer ( ).add ( "missing_" ).number ( i ).add ( " is not declared" ).get ( ), from );

		report.expect ( at >= from, "each file's error comes after the one before" );
		from = at < from ? from : at;

	}

	files_clean ( report, folder );

}

void tests::compile_command_finds_the_headers_of_the_system ( check& report ) {

	const char* const names [ 2 ] = { "one.c", "one.cpp" };
	const char* const letters [ 2 ] = { "#include <stdio.h>\n#include <float.h>\nint used ( void ) { return EOF + ( FLT_RADIX == 2 ); }\n", "#include <vector>\n#include <cstddef>\nstd::size_t used ( const std::vector < int >& list ) { return list.size ( ); }\n" };
	stock::list < stock::text > folders;
	stock::text folder;
	bool there = false;

	if ( os::system_now ( ) == os::system_kind::WINDOWS )
		code::system_include_folders ( folders );
	else
		code::system_linux_include_folders ( false, folders );

	for ( const stock::text& one : folders )
		there = there || os::file_exists ( stock::path_join ( one, "vector" ) );

	if ( !there ) {

		report.skip ( "this needs the headers of a C++ library" );

		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		code::command_options options;
		stock::writer printed;

		options.sources.push ( files_in ( folder, names [ i ] ) );
		options.compile_only = true;
		options.output = files_in ( folder, "one.obj" );
		os::file_save ( options.sources [ 0 ], letters [ i ], stock::length ( letters [ i ] ) );
		report.same ( code::command_run ( options, printed ), 0, printed.empty ( ) ? names [ i ] : printed.get ( ) );

	}

	files_clean ( report, folder );

}

void tests::compile_command_keeps_objects_apart ( check& report ) {

	stock::list < stock::text > given;
	code::command_options options;
	stock::writer why;

	given.push ( stock::text ( "one/part.cpp" ) );
	given.push ( stock::text ( "two/Part.cpp" ) );
	report.expect ( code::command_parse ( given, 0, options, why ), "files with one name can be linked together" );
	given.push ( stock::text ( "--target=x86_64-windows" ) );
	given.push ( stock::text ( "-c" ) );
	report.expect ( !code::command_parse ( given, 0, options, why ) && stock::text ( why.get ( ) ) == "one/part.cpp and two/Part.cpp would both be written to part.obj", "but not written as two objects" );
	why.clear ( );
	given.push ( stock::text ( "--target=x86_64-linux" ) );
	report.expect ( !code::command_parse ( given, 0, options, why ) && stock::text ( why.get ( ) ) == "one/part.cpp and two/Part.cpp would both be written to part.o", "objects for Linux end in .o" );

}

void tests::compile_command_refuses_wrong_options ( check& report ) {

	const char* cases [ 11 ] [ 3 ] = {
		{ "--stack", "8k", "--stack needs a number of bytes, not 8k" },
		{ "--stack", "0", "--stack needs a number of bytes, not 0" },
		{ "a.cpp", "-o", "-o needs a value after it" },
		{ "a.cpp", "--fast", "unknown option --fast" },
		{ "a.cpp", "--target=mips", "the target mips is not one Lathe's compiler writes yet; it writes x86_64-pc-windows-msvc and x86_64-linux-gnu" },
		{ "a.cpp", "-std=c++17", "-std= takes c++20, c++23, c++26, c99, c11, c17 or c23, not c++17" },
		{ "-x", "fortran", "-x takes c or c++, not fortran" },
		{ "a.cpp", "@no such file", "cannot read the options in no such file" },
		{ "--jobs", "0", "--jobs needs a number from 1 to 64, not 0" },
		{ "--jobs", "65", "--jobs needs a number from 1 to 64, not 65" },
		{ "--jobs", "all", "--jobs needs a number from 1 to 64, not all" }
	};

	for ( const char* const ( &one ) [ 3 ] : cases ) {

		stock::list < stock::text > given;
		code::command_options options;
		stock::writer why;

		given.push ( stock::text ( one [ 0 ] ) );
		given.push ( stock::text ( one [ 1 ] ) );
		report.expect ( !code::command_parse ( given, 0, options, why ) && stock::text ( why.get ( ) ) == one [ 2 ], one [ 2 ] );

	}

}

void tests::compile_command_lists_what_the_preprocessor_makes ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	const char* header = "#pragma pack ( push, 1 )\nstruct held { char a; int b; };\n#pragma pack ( pop )\nstruct loose { char a; int b; };\n";
	const char* letters = "#include \"part.h\"\n#define minus -\n#pragma comment ( lib, \"kernel32\" )\nint sum ( int a ) { return - minus a + SIZE; }\nint size = sizeof ( held ) * 100 + sizeof ( loose );\nint line = __LINE__;\n";
	stock::text source = files_in ( folder, "whole.cpp" );
	stock::text listed = files_in ( folder, "listed.cpp" );
	stock::list < uint8_t > objects [ 2 ];

	os::file_save ( files_in ( folder, "part.h" ), header, stock::length ( header ) );
	os::file_save ( source, letters, stock::length ( letters ) );

	code::command_options options;
	stock::writer printed;

	options.sources.push ( source );
	options.defines.push ( stock::text ( "SIZE=sizeof ( held )" ) );
	options.output = listed;
	options.preprocess_only = true;
	report.same ( code::command_run ( options, printed ), 0, "the source is preprocessed" );

	for ( int32_t i = 0; i < 2; i++ ) {

		code::command_options compiling;

		compiling.sources.push ( i == 0 ? source : listed );
		compiling.compile_only = true;
		compiling.output = files_in ( folder, "made.obj" );

		if ( i == 0 )
			compiling.defines = options.defines;

		report.same ( code::command_run ( compiling, printed ), 0, printed.empty ( ) ? "it compiles" : printed.get ( ) );
		os::file_load ( compiling.output, objects [ i ] );

	}

	report.expect ( !objects [ 0 ].empty ( ) && objects [ 0 ].count ( ) == objects [ 1 ].count ( ) && stock::bytes_equal ( objects [ 0 ].data ( ), objects [ 1 ].data ( ), objects [ 0 ].count ( ) ), "the listing makes the same object as the source" );

	const char* small = "#define two 2\nint a = - -two;\n\n\n\nint b = 1;\n";

	os::file_save ( source, small, stock::length ( small ) );
	options.output = stock::text ( );
	options.line_markers = false;
	printed.clear ( );
	report.same ( code::command_run ( options, printed ), 0, "without an output the listing is printed" );
	report.same ( stock::text ( printed.get ( ) ), "int a = - -2;\nint b = 1;\n", "-P leaves out markers and empty lines" );
	files_clean ( report, folder );

}

void tests::compile_command_lists_the_files_a_source_needs ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	const char* letters = "#include \"two words.h\"\n#include <far.h>\n";
	const char* own [ 2 ] = { "-MMD", "-MD" };
	stock::text source = files_in ( folder, "needs.cpp" );
	stock::text beside = files_in ( folder, "two words.h" );
	stock::text apart = files_in ( folder, "system" );
	stock::text far = files_in ( folder, "system/far.h" );
	stock::text rules = files_in ( folder, "needs.d" );

	os::folder_create ( apart );
	os::file_save ( source, letters, stock::length ( letters ) );
	os::file_save ( beside, "int a;\n", 7 );
	os::file_save ( far, "int b;\n", 7 );

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::list < stock::text > given;
		stock::list < uint8_t > bytes;
		code::command_options options;
		stock::writer why;
		stock::writer wanted;
		stock::writer spaced;

		given.push ( source );
		given.push ( stock::text ( "-c" ) );
		given.push ( stock::text ( "-o" ) );
		given.push ( files_in ( folder, "needs.obj" ) );
		given.push ( stock::text ( own [ i ] ) );
		given.push ( stock::text ( "-MP" ) );
		given.push ( stock::text ( "-MT" ) );
		given.push ( stock::text ( "made" ) );
		given.push ( stock::text ( "-isystem" ) );
		given.push ( apart );

		bool fine = code::command_parse ( given, 0, options, why );

		report.expect ( fine && code::command_run ( options, why ) == 0, why.empty ( ) ? "the source is compiled" : why.get ( ) );
		os::file_load ( rules, bytes );
		code::depends_path ( beside, spaced );
		wanted.add ( "made: \\\n  " ).add ( source ).add ( " \\\n  " ).add ( spaced.get ( ), spaced.size ( ) );

		if ( i == 1 )
			wanted.add ( " \\\n  " ).add ( far );

		wanted.letter ( '\n' ).add ( spaced.get ( ), spaced.size ( ) ).add ( ":\n" );

		if ( i == 1 )
			wanted.add ( far ).add ( ":\n" );

		report.same ( stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ), wanted.get ( ), own [ i ] );

	}

	stock::writer escaped;

	code::depends_path ( stock::text ( "a b/#c$d" ), escaped );
	report.same ( stock::text ( escaped.get ( ) ), "a\\ b/\\#c$$d", "make reads the path as one name" );
	files_clean ( report, folder );

}

void tests::compile_command_treats_warnings_as_told ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	const char* letters = "#warning careful\nint a;\n";
	const char* const words [ 3 ] = { "-Wall", "-w", "-Werror" };
	const char* const parts [ 3 ] = { "warning: #warning: careful", "", "error: #warning: careful" };
	stock::text source = files_in ( folder, "warned.cpp" );

	os::file_save ( source, letters, stock::length ( letters ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < stock::text > given;
		code::command_options options;
		stock::writer printed;

		given.push ( source );
		given.push ( stock::text ( "-c" ) );
		given.push ( stock::text ( "-o" ) );
		given.push ( files_in ( folder, "warned.obj" ) );
		given.push ( stock::text ( words [ i ] ) );
		report.expect ( code::command_parse ( given, 0, options, printed ), words [ i ] );
		report.same ( code::command_run ( options, printed ), i == 2 ? 1 : 0, words [ i ] );
		report.expect ( i == 1 ? printed.empty ( ) : stock::text ( printed.get ( ) ).find ( parts [ i ] ) >= 0, words [ i ] );

	}

	files_clean ( report, folder );

}

void tests::compile_command_tests ( suite& into ) {

	into.add ( "compile_command_reads_options_from_a_file", compile_command_reads_options_from_a_file );
	into.add ( "compile_command_reads_c_by_name_and_by_option", compile_command_reads_c_by_name_and_by_option );
	into.add ( "compile_command_makes_the_same_program_with_any_number_of_jobs", compile_command_makes_the_same_program_with_any_number_of_jobs );
	into.add ( "compile_command_tells_errors_in_the_order_of_the_files", compile_command_tells_errors_in_the_order_of_the_files );
	into.add ( "compile_command_keeps_objects_apart", compile_command_keeps_objects_apart );
	into.add ( "compile_command_finds_the_headers_of_the_system", compile_command_finds_the_headers_of_the_system );
	into.add ( "compile_command_refuses_wrong_options", compile_command_refuses_wrong_options );
	into.add ( "compile_command_lists_what_the_preprocessor_makes", compile_command_lists_what_the_preprocessor_makes );
	into.add ( "compile_command_lists_the_files_a_source_needs", compile_command_lists_the_files_a_source_needs );
	into.add ( "compile_command_treats_warnings_as_told", compile_command_treats_warnings_as_told );

}