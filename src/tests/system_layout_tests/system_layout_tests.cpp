#include "tests/system_layout_tests/system_layout_tests.h"
#include "tests/compile_front_tests/compile_front_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/files_tests/files_tests.h"
#include "tests/linux_object_tests/linux_object_tests.h"
#include "code/build/tools/tools.h"
#include "code/compile/command/command.h"
#include "code/compile/front/translate/translate.h"
#include "os/files/files/files.h"
#include "os/process/spawn/spawn.h"
#include "stock/memory/allocator/allocator.h"

stock::text tests::system_layout_problem ( const char* letters ) {

	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	code::unit_settings settings;

	settings.system = os::system_kind::LINUX;
	code::translate_text ( "layout.cpp", letters, stock::length ( letters ), settings, *unit, problems );
	stock::destroy ( unit );

	return front_first_problem ( problems );

}

void tests::system_layout_table ( const code::coff_object& made, const char* name, stock::writer& out ) {

	for ( const code::coff_symbol& one : made.symbols ) {

		if ( one.section <= 0 || one.name != name )
			continue;

		const code::coff_section& owner = made.sections [ one.section - 1 ];

		for ( int64_t at = one.value; at + 8 <= owner.bytes.count ( ); at += 8 ) {

			int64_t number = static_cast < int64_t > ( code::coff_get64 ( owner.bytes.data ( ) + at ) );
			const char* aimed = nullptr;

			for ( const code::coff_relocation& moved : owner.relocations )
				if ( moved.offset == static_cast < uint32_t > ( at ) )
					aimed = made.symbols [ static_cast < int32_t > ( moved.symbol ) ].name.get ( );

			if ( at > one.value )
				out.letter ( ' ' );

			if ( aimed )
				out.add ( aimed );

			if ( aimed && number != 0 )
				out.letter ( '+' );

			if ( !aimed || number != 0 )
				out.number ( number );

		}

		return;

	}

	out.add ( "nothing" );

}

void tests::system_layout_places_members_and_bases ( check& report ) {

	const char* letters = R"(
		struct empty { };
		struct other { };
		struct plain { int i; char c; };
		struct built { built ( ); int i; char c; };
		struct after_plain : plain { char q; };
		struct after_built : built { char q; };
		struct tagged : empty, other { empty e; char k; };
		struct hidden { [[no_unique_address]] empty e; int i; [[no_unique_address]] built b; char t; };
		struct packed_bits { int p : 3; long long q : 40; char r : 4; short s : 9; unsigned u : 31; };
		struct first { virtual int f ( ); int x; char c; };
		struct second { virtual int g ( ); int y; };
		struct both : first, second { char d; };
		struct root { virtual int v ( ); int r; };
		struct left : virtual root { int a; };
		struct right : virtual root { int b; };
		struct joined : left, right { int c; };
		struct bare { virtual int v ( ); };
		struct leads : virtual bare { int a; };
		static_assert ( sizeof ( after_plain ) == 12 && __builtin_offsetof ( after_plain, q ) == 8 );
		static_assert ( sizeof ( after_built ) == 8 && __builtin_offsetof ( after_built, q ) == 5 );
		static_assert ( sizeof ( tagged ) == 3 && __builtin_offsetof ( tagged, e ) == 1 && __builtin_offsetof ( tagged, k ) == 2 );
		static_assert ( sizeof ( hidden ) == 12 && __builtin_offsetof ( hidden, i ) == 0 && __builtin_offsetof ( hidden, b ) == 4 && __builtin_offsetof ( hidden, t ) == 9 );
		static_assert ( sizeof ( packed_bits ) == 16 && alignof ( packed_bits ) == 8 );
		static_assert ( sizeof ( first ) == 16 && sizeof ( second ) == 16 );
		static_assert ( sizeof ( both ) == 32 && __builtin_offsetof ( both, d ) == 28 );
		static_assert ( sizeof ( left ) == 32 && __builtin_offsetof ( left, a ) == 8 );
		static_assert ( sizeof ( joined ) == 48 && __builtin_offsetof ( joined, c ) == 28 );
		static_assert ( sizeof ( leads ) == 16 && __builtin_offsetof ( leads, a ) == 8 );
		static_assert ( sizeof ( int plain::* ) == 8 && sizeof ( int ( plain::* ) ( ) ) == 16 );
	)";
	code::coff_object made;

	link_compile ( letters, "places.cpp", made, report, os::system_kind::LINUX );

}

void tests::system_layout_writes_tables ( check& report ) {

	const char* letters = R"(
		struct first { virtual int f ( ); virtual ~first ( ); int x; };
		struct second { virtual int g ( ); virtual int h ( ) = 0; int y; };
		struct both : first, second { int f ( ) override; int g ( ) override; int h ( ) override; };
		int both::f ( ) { return 1; }
		int both::g ( ) { return 2; }
		int both::h ( ) { return 3; }
		struct root { virtual int v ( ); int r; };
		struct left : virtual root { virtual int l ( ); int a; };
		struct right : virtual root { int v ( ) override; int b; };
		struct joined : left, right { int l ( ) override; int c; };
		int joined::l ( ) { return 4; }
	)";
	const char* const tables [ 7 ] [ 2 ] = {
		{ "_ZTV4both", "0 _ZTI4both _ZN4both1fEv _ZN4bothD1Ev _ZN4bothD0Ev _ZN4both1gEv _ZN4both1hEv -16 _ZTI4both _ZThn16_N4both1gEv _ZThn16_N4both1hEv" },
		{ "_ZTI4both", "_ZTVN10__cxxabiv121__vmi_class_type_infoE+16 _ZTS4both 8589934592 _ZTI5first 2 _ZTI6second 4098" },
		{ "_ZTV6joined", "32 0 _ZTI6joined _ZN6joined1lEv 16 -16 _ZTI6joined _ZN5right1vEv -16 -32 _ZTI6joined _ZTv0_n24_N5right1vEv" },
		{ "_ZTT6joined", "_ZTV6joined+24 _ZTC6joined0_4left+24 _ZTC6joined0_4left+56 _ZTC6joined16_5right+24 _ZTC6joined16_5right+56 _ZTV6joined+88 _ZTV6joined+56" },
		{ "_ZTC6joined0_4left", "32 0 _ZTI4left _ZN4left1lEv 0 -32 _ZTI4left _ZN4root1vEv" },
		{ "_ZTC6joined16_5right", "16 0 _ZTI5right _ZN5right1vEv -16 -16 _ZTI5right _ZTv0_n24_N5right1vEv" },
		{ "_ZTI6joined", "_ZTVN10__cxxabiv121__vmi_class_type_infoE+16 _ZTS6joined 8589934594 _ZTI4left 2 _ZTI5right 4098" }
	};
	code::coff_object made;

	if ( !link_compile ( letters, "tables.cpp", made, report, os::system_kind::LINUX ) )
		return;

	for ( const auto& table : tables ) {

		stock::writer got;

		system_layout_table ( made, table [ 0 ], got );
		report.expect ( stock::equal ( got.get ( ), table [ 1 ] ), stock::writer ( ).add ( table [ 0 ] ).add ( " is " ).add ( got.get ( ) ).get ( ) );

	}

}

void tests::system_layout_keeps_tables_with_the_key_function ( check& report ) {

	const char* classes =
		"struct keyed { virtual int f ( ); virtual int g ( ) { return 2; } };\n"
		"struct loose { virtual int f ( ) { return 1; } };\n"
		"namespace { struct own { virtual int f ( ) { return 3; } }; }\n"
		"int use ( ) { keyed a; loose b; own c; keyed* p = &a; loose* q = &b; own* r = &c; return p->g ( ) + q->f ( ) + r->f ( ); }\n";
	const char* const names [ 3 ] = { "_ZTV5keyed", "_ZTV5loose", "_ZTVN12_GLOBAL__N_13ownE" };

	for ( int32_t i = 0; i < 2; i++ ) {

		code::coff_object made;
		stock::writer letters;

		letters.add ( classes ).add ( i == 0 ? "" : "int keyed::f ( ) { return 0; }\n" );

		if ( !link_compile ( letters.get ( ), "key.cpp", made, report, os::system_kind::LINUX ) )
			return;

		for ( const code::coff_symbol& one : made.symbols ) {

			const code::coff_section* owner = one.section > 0 ? &made.sections [ one.section - 1 ] : nullptr;
			bool shared = owner && ( owner->flags & COFF_LINK_COMDAT ) != 0;

			if ( one.name == names [ 0 ] )
				report.expect ( i == 0 ? owner == nullptr : owner && !shared, "the table is only in the file that defines the first ordinary virtual function" );

			if ( one.name == names [ 1 ] )
				report.expect ( shared, "a class with only inline functions has its table wherever it is used" );

			if ( one.name == names [ 2 ] )
				report.expect ( owner && !code::coff_is_global ( one ), "the table of a class in an unnamed namespace stays in its file" );

		}

	}

}

void tests::system_layout_refuses_two_last_overriders ( check& report ) {

	const char* classes =
		"struct root { virtual int f ( ); };\n"
		"struct left : virtual root { int f ( ) override; };\n"
		"struct right : virtual root { int f ( ) override; };\n";
	stock::writer fine;
	stock::writer bad;

	fine.add ( classes ).add ( "struct joined : left, right { int f ( ) override; };\n" );
	bad.add ( classes ).add ( "struct joined : left, right { };\n" );
	report.expect ( system_layout_problem ( fine.get ( ) ) == "no problems", "a class that overrides the function itself is fine" );
	report.expect ( system_layout_problem ( bad.get ( ) ).find ( "two bases override f" ) >= 0, "a class that leaves the choice open is refused" );

}

void tests::system_layout_mixes_with_clang ( check& report ) {

	code::toolset tools;

	if ( os::system_now ( ) != os::system_kind::LINUX || !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "this needs Linux with clang" );
		return;

	}

	const char* classes = R"(
		struct root { int r; root ( int n ); virtual int v ( ); virtual ~root ( ); };
		struct left : virtual root { int a = 2; left ( ); int v ( ) override; virtual int l ( ); };
		struct right : virtual root { int b = 3; right ( ); virtual int w ( ); };
		struct joined : left, right { int c = 4; joined ( int n ); int v ( ) override; int w ( ) override; joined ( const joined& ) = default; ~joined ( ); };
		struct copied { virtual copied* self ( ); int z = 5; };
		struct part { virtual ~part ( ) { } int y = 6; };
		struct moved : part, copied { moved* self ( ) override; };
		inline int once ( ) { static int count = root ( 40 ).r; return ++count; }
		int call ( root* one, right* two, int ( root::*three ) ( ) );
		int cast ( root* one );
		copied* around ( copied* one );
		extern int ended;
	)";
	const char* const halves [ 2 ] = {
		R"(
		int ended;
		root::root ( int n ) : r ( n ) { }
		int root::v ( ) { return r; }
		root::~root ( ) { ended = ended * 10 + v ( ); }
		left::left ( ) : root ( 100 ) { r += static_cast < root* > ( this )->v ( ); }
		int left::l ( ) { return a + r; }
		joined::~joined ( ) { ended = ended * 10 + w ( ) % 7; }
		moved* moved::self ( ) { y++; return this; }
		int cast ( root* one ) { joined* whole = dynamic_cast < joined* > ( one ); right* side = dynamic_cast < right* > ( one ); return ( whole ? whole->c : 50 ) + ( side ? side->b : 60 ); }
		)",
		R"(
		int left::v ( ) { return a + r; }
		right::right ( ) : root ( 200 ) { r += static_cast < root* > ( this )->v ( ); }
		int right::w ( ) { return b; }
		joined::joined ( int n ) : root ( n ) { r += static_cast < root* > ( this )->v ( ); }
		int joined::v ( ) { return a + b + c + r; }
		int joined::w ( ) { return b * 10 + r; }
		copied* copied::self ( ) { return this; }
		int call ( root* one, right* two, int ( root::*three ) ( ) ) { return one->v ( ) + two->w ( ) + ( one->*three ) ( ) + once ( ); }
		copied* around ( copied* one ) { return one->self ( ); }
		)"
	};
	const char* check_all = R"(
		extern "C" int main ( ) {
			moved other;
			copied* middle = &other;
			root* kept = new joined ( 1 );
			joined copy ( *static_cast < joined* > ( dynamic_cast < void* > ( kept ) ) );
			left alone;
			if ( copy.r != 25 || alone.r != 202 )
				return 1;
			if ( call ( kept, static_cast < joined* > ( &copy ), &root::v ) != 34 + 55 + 34 + 41 || once ( ) != 42 )
				return 2;
			if ( cast ( kept ) != 7 || cast ( &alone ) != 110 || around ( middle ) != middle || other.y != 7 )
				return 3;
			ended = 0;
			delete kept;
			return ended == 6 * 10 + 25 ? 74 : 4;
		}
	)";
	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	for ( int32_t round = 0; round < 2; round++ ) {

		code::command_options options;
		code::command_options linking;
		stock::text source = files_in ( folder, "ours.cpp" );
		stock::text object;
		stock::writer ours;
		stock::writer theirs;
		stock::writer printed;
		os::process clang;
		os::spawn_settings settings;

		ours.add ( classes ).add ( halves [ round ] ).add ( round == 0 ? check_all : "" );
		theirs.add ( classes ).add ( halves [ 1 - round ] ).add ( round == 0 ? "" : check_all );
		os::file_save ( source, ours.get ( ), ours.size ( ) );
		options.sources.push ( source );
		options.output = files_in ( folder, "ours.o" );
		options.compile_only = true;

		if ( !link_compile_with_clang ( tools, folder, theirs.get ( ), object, report, os::system_kind::LINUX ) || !report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) )
			break;

		settings.program = tools.clang;
		settings.arguments.push ( options.output );
		settings.arguments.push ( object );
		settings.arguments.push ( stock::text ( "-lstdc++" ) );
		settings.arguments.push ( stock::text ( "-o" ) );
		settings.arguments.push ( files_in ( folder, "by_system" ) );

		if ( report.expect ( clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0, clang.error_text ( ).get ( ) ) )
			linux_object_run ( files_in ( folder, "by_system" ), 74, report );

	}

	files_clean ( report, folder );

}

void tests::system_layout_sizes_enums_by_their_values ( check& report ) {

	const char* letters = R"(
		enum plain { left, right = 2 }; enum below { minus = -1, none }; enum large { big = 0x80000000u, more }; enum wide { far = 1ll << 40 }; enum both { low = -5, high = 0x90000000ll };
		static_assert ( __is_same ( __underlying_type ( plain ), unsigned ) && __is_same ( __underlying_type ( below ), int ) && __is_same ( __underlying_type ( large ), unsigned ) );
		static_assert ( __is_same ( __underlying_type ( wide ), unsigned long ) && __is_same ( __underlying_type ( both ), long ) && sizeof ( wide ) == 8 && sizeof ( both ) == 8 );
		static_assert ( __is_same ( decltype ( left + 0 ), int ) && __is_same ( decltype ( -right ), int ) && __is_same ( decltype ( big + 0 ), unsigned ) && __is_same ( decltype ( far + 0 ), unsigned long ) );
		static_assert ( more == 0x80000001u && far > 5 && low < 0 );
		struct packed { plain one : 2; below two : 2; }; constexpr packed made { right, minus }; static_assert ( made.one == right && made.two == minus );
	)";

	report.expect ( system_layout_problem ( letters ) == "no problems", system_layout_problem ( letters ).get ( ) );
	report.expect ( system_layout_problem ( "enum class one { a }; int b = -one::a;" ) != "no problems", "an enum class has no minus" );

}

void tests::system_layout_tests ( suite& into ) {

	into.add ( "system_layout_places_members_and_bases", system_layout_places_members_and_bases );
	into.add ( "system_layout_writes_tables", system_layout_writes_tables );
	into.add ( "system_layout_keeps_tables_with_the_key_function", system_layout_keeps_tables_with_the_key_function );
	into.add ( "system_layout_refuses_two_last_overriders", system_layout_refuses_two_last_overriders );
	into.add ( "system_layout_mixes_with_clang", system_layout_mixes_with_clang );
	into.add ( "system_layout_sizes_enums_by_their_values", system_layout_sizes_enums_by_their_values );

}