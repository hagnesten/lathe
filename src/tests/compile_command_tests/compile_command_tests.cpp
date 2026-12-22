#include "tests/compile_command_tests/compile_command_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "os/files/files/files.h"

void tests::compile_command_reads_options_from_a_file ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "options.txt" );
	stock::list < uint8_t > bytes;
	const char* letters = "one.obj \"two words.obj\"\r\n-o\n\tmade.exe --stack 8388608\n-DNAME=\"a b\"";

	bytes.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) );
	report.expect ( os::file_replace ( path, bytes ) == os::file_error::NONE, "the file is written" );

	stock::list < stock::text > given;
	code::command_options options;
	stock::writer why;

	given.push ( stock::text ( "lathe" ) );
	given.push ( stock::text ( "cc" ) );
	given.push ( stock::text ( "--windows" ) );
	given.push ( stock::writer ( ).add ( "@" ).add ( path ).take ( ) );
	given.push ( stock::text ( "last.obj" ) );

	bool fine = code::command_parse ( given, 2, options, why );

	report.expect ( fine && options.windows && options.objects.count ( ) == 3, "options from the command line and the file" );
	report.expect ( fine && options.objects [ 1 ] == "two words.obj" && options.objects [ 2 ] == "last.obj", "quotes keep a space and the order is kept" );
	report.expect ( options.output == "made.exe" && options.stack == 8388608, "the output and the stack" );
	report.expect ( options.defines.count ( ) == 1 && options.defines [ 0 ] == "NAME=a b", "quotes inside a word" );
	files_clean ( report, folder );

}

void tests::compile_command_refuses_wrong_options ( check& report ) {

	const char* cases [ 6 ] [ 3 ] = {
		{ "--stack", "8k", "--stack needs a number of bytes, not 8k" },
		{ "--stack", "0", "--stack needs a number of bytes, not 0" },
		{ "a.cpp", "-o", "-o needs a value after it" },
		{ "a.cpp", "--fast", "unknown option --fast" },
		{ "a.cpp", "--target=mips", "the target mips is not one Lathe's compiler writes yet; it writes x86_64-pc-windows-msvc" },
		{ "a.cpp", "@no such file", "cannot read the options in no such file" }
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

void tests::compile_command_tests ( suite& into ) {

	into.add ( "compile_command_reads_options_from_a_file", compile_command_reads_options_from_a_file );
	into.add ( "compile_command_refuses_wrong_options", compile_command_refuses_wrong_options );

}