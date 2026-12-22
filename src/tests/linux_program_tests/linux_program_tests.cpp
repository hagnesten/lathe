#include "tests/linux_program_tests/linux_program_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/link/elf_image/elf_image.h"
#include "os/files/files/files.h"
#include "os/process/spawn/spawn.h"

bool tests::linux_program_make ( const char* letters, const stock::text& path, check& report ) {

	code::command_options options;
	stock::writer printed;
	stock::text source = stock::writer ( ).add ( path ).add ( ".cpp" ).take ( );

	options.system = os::system_kind::LINUX;
	options.sources.push ( source );
	options.output = path;

	if ( !report.expect ( os::file_save ( source, letters, stock::length ( letters ) ) == os::file_error::NONE, "the source is written" ) )
		return false;

	return report.expect ( code::command_run ( options, printed ) == 0, printed.empty ( ) ? "the program is made" : printed.get ( ) );

}

void tests::linux_programs_have_sound_headers ( check& report ) {

	stock::text folder;
	stock::list < uint8_t > bytes;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "small" );
	const char* letters =
		"const int first = 3;\n"
		"extern const int* const table [ 2 ] = { &first, &first };\n"
		"int changed = 4;\n"
		"int zeroed [ 5000 ];\n"
		"alignas ( 64 ) thread_local int own = 5;\n"
		"int main ( ) { return *table [ 1 ] + changed + zeroed [ 9 ] + own; }\n";

	if ( linux_program_make ( letters, path, report ) && report.expect ( os::file_load ( path, bytes ) == os::file_error::NONE && bytes.count ( ) > ELF_IMAGE_HEADER, "the program is there" ) ) {

		const uint8_t* at = bytes.data ( );
		int32_t count = code::coff_get16 ( at + 56 );
		uint64_t entry = code::coff_get64 ( at + 24 );
		int32_t loads = 0;
		int32_t seen [ 8 ] = { };
		bool starts = false;

		report.expect ( code::coff_get32 ( at ) == 0x464C457Fu && at [ 4 ] == 2 && at [ 5 ] == 1, "a 64-bit little-endian ELF file" );
		report.expect ( code::coff_get16 ( at + 16 ) == ELF_IMAGE_MOVABLE && code::coff_get16 ( at + 18 ) == ELF_IMAGE_AMD64, "that can be loaded anywhere on x86-64" );
		report.expect ( ELF_IMAGE_HEADER + count * ELF_IMAGE_SEGMENT <= LINK_SECTION_ALIGN, "the segments are listed in the first page" );

		for ( int32_t i = 0; i < count; i++ ) {

			const uint8_t* one = at + ELF_IMAGE_HEADER + i * ELF_IMAGE_SEGMENT;
			uint32_t kind = code::coff_get32 ( one );
			uint32_t rights = code::coff_get32 ( one + 4 );
			uint64_t file_at = code::coff_get64 ( one + 8 );
			uint64_t address = code::coff_get64 ( one + 16 );
			uint64_t filled = code::coff_get64 ( one + 32 );
			uint64_t size = code::coff_get64 ( one + 40 );
			uint64_t align = code::coff_get64 ( one + 48 );

			report.expect ( file_at + filled <= static_cast < uint64_t > ( bytes.count ( ) ) && filled <= size, "every segment lies in the file" );
			report.expect ( file_at % align == address % align, "and is as aligned there as in memory" );
			report.expect ( ( rights & ELF_IMAGE_WRITE ) == 0 || ( rights & ELF_IMAGE_EXECUTE ) == 0, "nothing can be both written and run" );

			if ( kind < 8 )
				seen [ kind ]++;

			if ( kind == ELF_IMAGE_LOAD ) {

				loads++;
				starts = starts || ( ( rights & ELF_IMAGE_EXECUTE ) != 0 && entry >= address && entry < address + filled );

			}

			if ( kind == ELF_IMAGE_THREADS )
				report.expect ( size == 4 && align == 64 && at [ file_at ] == 5, "the thread variable's first value and its alignment" );

			if ( kind == ELF_IMAGE_INTERPRETER )
				report.expect ( loads == 0 && stock::text ( reinterpret_cast < const char* > ( at + file_at ) ) == ELF_IMAGE_LOADER, "the system's loader is named before anything to load" );

			if ( kind == ELF_IMAGE_SEALED )
				report.expect ( address % LINK_SECTION_ALIGN == 0 && size % LINK_SECTION_ALIGN == 0, "whole pages become read-only once the addresses in them are set" );

		}

		report.expect ( starts, "the entry point is in the code" );
		report.expect ( seen [ ELF_IMAGE_DYNAMIC ] == 1 && seen [ ELF_IMAGE_INTERPRETER ] == 1 && seen [ ELF_IMAGE_HEADERS ] == 1 && seen [ ELF_IMAGE_THREADS ] == 1, "each special segment is there once" );

	}

	files_clean ( report, folder );

}

void tests::linux_programs_start_run_and_end ( check& report ) {

	if ( os::system_now ( ) != os::system_kind::LINUX ) {

		report.skip ( "this system does not run programs for Linux" );

		return;

	}

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "whole" );
	const char* letters = R"(
		void write ( const char* what ) {
			long size = 0;
			while ( what [ size ] ) size++;
			long result;
			__asm__ volatile ( "syscall" : "=a" ( result ) : "a" ( 1L ), "D" ( 1L ), "S" ( what ), "d" ( size ) : "rcx", "r11", "memory" );
		}
		struct told {
			const char* name;
			told ( const char* given ) : name ( given ) { write ( "+" ); write ( name ); }
			~told ( ) { write ( "-" ); write ( name ); }
		};
		told first ( "first " );
		told second ( "second " );
		struct quiet { ~quiet ( ) { } };
		quiet many [ 100 ];
		thread_local int counted = 40;
		alignas ( 64 ) thread_local int aligned [ 3 ] = { 1, 2, 3 };
		thread_local int empty [ 100 ];
		int zeroed [ 5000 ];
		int ( *steps [ 2 ] ) ( int ) = { [ ] ( int a ) { return a + 1; }, [ ] ( int a ) { return a * 2; } };
		struct shape { virtual int sides ( ) { return 0; } };
		struct square : shape { int sides ( ) override { return 4; } };
		shape* made ( ) { static square one; return &one; }
		int main ( int count, char** words, char** environment ) {
			static told third ( "third " );
			if ( count != 3 || words [ 1 ] [ 0 ] != 'a' || words [ 2 ] [ 1 ] != 'c' || words [ 3 ] || !environment ) return 1;
			if ( ( reinterpret_cast < unsigned long > ( aligned ) & 63 ) != 0 || aligned [ 2 ] != 3 || empty [ 99 ] != 0 || zeroed [ 4999 ] != 0 ) return 2;
			if ( made ( )->sides ( ) != 4 ) return 3;
			counted += steps [ 0 ] ( 0 ) + steps [ 1 ] ( 0 );
			return counted + aligned [ 0 ];
		}
	)";

	if ( linux_program_make ( letters, path, report ) ) {

		os::process child;
		os::spawn_settings settings;

		settings.program = path;
		settings.arguments.push ( stock::text ( "ab" ) );
		settings.arguments.push ( stock::text ( "cc" ) );

		if ( report.expect ( child.start ( settings ) && child.wait ( 30000000000ll ), "the program runs and ends" ) ) {

			report.same ( child.exit_code ( ), 42, "the arguments, the thread variables and the tables are right" );
			report.expect ( child.output_text ( ) == "+first +second +third -third -second -first ", "globals start in order and end in reverse" );

		}

	}

	files_clean ( report, folder );

}

void tests::linux_program_tests ( suite& into ) {

	into.add ( "linux_programs_have_sound_headers", linux_programs_have_sound_headers );
	into.add ( "linux_programs_start_run_and_end", linux_programs_start_run_and_end );

}