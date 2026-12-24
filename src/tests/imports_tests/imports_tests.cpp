#include "tests/imports_tests/imports_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "code/compile/units/units.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

bool tests::imports_write ( const stock::text& root, const module_file* files, int32_t count, check& report ) {

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < uint8_t > bytes;

		bytes.add ( reinterpret_cast < const uint8_t* > ( files [ i ].letters ), stock::length ( files [ i ].letters ) );

		if ( !report.expect ( link_write ( stock::path_join ( root, files [ i ].name ), bytes ), "a source file is written" ) )
			return false;

	}

	return true;

}

bool tests::imports_compile ( const stock::text& root, const char* name, os::system_kind system, code::coff_object& out, code::problems& problems ) {

	code::unit_settings settings;
	stock::list < stock::text > read;

	settings.system = system;
	settings.starts_globals = true;

	return code::units_compile_file ( stock::path_join ( root, name ), settings, out, read, problems );

}

void tests::imports_run ( check& report, const module_file* files, int32_t count, int32_t expected, const char* what ) {

	stock::list < code::coff_object > objects;
	stock::text root;
	bool fine = true;

	if ( !report.expect ( os::folder_temp_make ( "lathe-modules", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	fine = imports_write ( root, files, count, report );

	for ( int32_t i = 0; i < count && fine; i++ ) {

		code::problems problems;

		if ( stock::text ( files [ i ].name ).ends ( ".h" ) )
			continue;

		fine = imports_compile ( root, files [ i ].name, os::system_now ( ), objects.emplace ( ), problems );
		report.expect ( fine, fine ? "the unit compiles" : link_problems_text ( problems ).get ( ) );

	}

	if ( fine )
		link_runs ( report, objects, "modules.exe", expected, what );

	os::folder_remove_tree ( root );

}

void tests::imports_refused ( check& report, const module_file* files, int32_t count, const char* letters, const char* message, int32_t line, int32_t column ) {

	const module_file given = { "given.cpp", letters };
	code::coff_object made;
	code::problems problems;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-modules", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	if ( imports_write ( root, files, count, report ) && imports_write ( root, &given, 1, report ) ) {

		bool compiled = imports_compile ( root, given.name, os::system_now ( ), made, problems );
		bool found = false;

		for ( const code::problem& one : problems.items )
			found = found || ( one.level == code::problem_level::ERROR && one.message.find ( message ) >= 0 && one.line == line && one.column == column );

		report.expect ( !compiled && found, stock::writer ( ).add ( "refused with \"" ).add ( message ).add ( "\"; saw: " ).add ( link_problems_text ( problems ) ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::imports_share_names_between_files ( check& report ) {

	const module_file files [ ] = {
		{ "store.ixx", R"(
			export module store;
			export import :kinds;
			import :inside;
			int hidden ( int a ) { return a + 100; }
			int runs = 0;
			export int add ( int a, int b );
			export inline int inlined ( int a ) { return hidden ( a ) + secret ( ); }
			export template < typename T > T larger ( T a, T b ) { runs++; return hidden ( 0 ) == 100 && a > b ? a : b; }
			export int count ( ) { return runs; }
			export namespace deep {
				struct item { int v = 3; int twice ( ) { return v * 2; } int out ( ); static int all; };
				int plain ( ) { return 11; }
			}
			int deep::item::out ( ) { return v + 40; }
			int deep::item::all = 77;
			export struct shape { virtual ~shape ( ) { } virtual int sides ( ) const; int tag = 1; };
			int shape::sides ( ) const { return 4; }
			export { int one ( ) { return 1; } int two ( ) { return 2; } }
			export using wide = long long;
			export template < typename T > struct pair_of { T a; T b; T sum ( ) const { return a + b + hidden ( 0 ) - 100; } };
			export constexpr int fixed = 12;
			export const int constant = 13;
			export auto worked_out ( int a ) { return hidden ( a ) * 2ll; }
		)" },
		{ "store-kinds.ixx", "export module store:kinds;\nexport enum class kind { SMALL, LARGE };\nexport int kind_size ( kind k ) { return k == kind::SMALL ? 1 : 1000; }\n" },
		{ "store-inside.ixx", "module store:inside;\nint secret ( ) { return 5000; }\n" },
		{ "body.cpp", "module store;\nint add ( int a, int b ) { runs += 10; return hidden ( a ) + b - 100 + secret ( ) - 5000; }\n" },
		{ "main.cpp", R"(
			import store;
			struct three : shape { int sides ( ) const override { return 3; } };
			int main ( ) {
				if ( add ( 2, 3 ) != 5 || inlined ( 1 ) != 5101 || larger ( 3, 8 ) != 8 || larger ( 2.5, 1.5 ) != 2.5 ) return 1;
				if ( count ( ) != 12 ) return 2;
				deep::item one;
				if ( one.twice ( ) != 6 || one.out ( ) != 43 || deep::item::all != 77 || deep::plain ( ) != 11 ) return 3;
				three t;
				shape s;
				const shape& seen = t;
				if ( seen.sides ( ) != 3 || s.sides ( ) != 4 || seen.tag != 1 ) return 4;
				if ( ::one ( ) + ::two ( ) != 3 || wide ( 6 ) != 6 || kind_size ( kind::LARGE ) != 1000 ) return 5;
				if ( pair_of < int > { 4, 5 }.sum ( ) != 9 || worked_out ( 1 ) != 202 ) return 6;
				static_assert ( fixed == 12 && constant == 13 );
				return 30 + fixed;
			}
		)" }
	};

	imports_run ( report, files, 5, 42, "[module.unit] an interface, its partitions, its implementation and an importer are one program" );

}

void tests::imports_see_a_header_once ( check& report ) {

	const module_file files [ ] = {
		{ "both.h", "#pragma once\nstruct both { int n; both ( int a ) : n ( a ) { } int get ( ) const { return n; } };\ninline int doubled ( const both& b ) { return b.n * 2; }\n#define SHARED 7\n" },
		{ "guarded.h", "#ifndef GUARDED_H\n#define GUARDED_H\nenum class level { LOW = 1, HIGH = 5 };\n#endif\n" },
		{ "makes.ixx", "module;\n#include \"both.h\"\n#include \"guarded.h\"\nexport module makes;\nexport both make ( int a ) { return both ( a ); }\nexport level most ( ) { return level::HIGH; }\n" },
		{ "main.cpp", "import makes;\n#include \"guarded.h\"\n#include \"both.h\"\nint main ( ) {\n\tboth b = make ( 15 );\n\treturn b.get ( ) + doubled ( b ) + SHARED - ( most ( ) == level::HIGH ? 10 : 0 );\n}\n" }
	};

	imports_run ( report, files, 4, 42, "a class of a header that the module and its importer both read is one class" );

}

void tests::imports_keep_macros_and_helpers_inside ( check& report ) {

	const module_file files [ ] = {
		{ "quiet.ixx", "module;\n#define LEAK 5\nexport module quiet;\n#define LATER 6\nint helper ( int a ) { return a + LEAK + LATER; }\nint runs = 1;\nexport int open ( int a ) { runs++; return helper ( a ); }\nexport template < typename T > T each ( T a ) { return a + helper ( 0 ) + runs; }\n" },
		{ "main.cpp", "import quiet;\n#if defined ( LEAK ) || defined ( LATER )\n#error a macro came out of the module\n#endif\nint helper ( int a ) { return a * 2; }\nint runs = 7;\nint main ( ) {\n\treturn open ( 1 ) + helper ( 3 ) + runs + each ( 4 );\n}\n" }
	};

	imports_run ( report, files, 2, 42, "a file and a module it imports each have their own helper and runs" );

}

void tests::imports_share_lambdas_and_statics ( check& report ) {

	const module_file files [ ] = {
		{ "keep.ixx", R"(
			export module keep;
			int three ( ) { return 3; }
			export int step ( ) { static int n = three ( ); return n++; }
			export inline int glide ( ) { static int m = three ( ); return m++; }
			export template < typename T > T tick ( T a ) { static T held = a; return held += 1; }
			export auto lam = [ ] ( int a ) { return a + 1; };
			export inline auto both = [ ] ( int a ) { return a + 2; };
		)" },
		{ "other.cpp", "import keep;\nint other ( ) { return glide ( ) + tick ( 10 ) + step ( ); }\n" },
		{ "main.cpp", R"(
			auto mine = [ ] ( int a ) { return a * 2; };
			import keep;
			int other ( );
			int main ( ) {
				if ( other ( ) != 17 || glide ( ) != 4 || tick ( 10 ) != 12 || step ( ) != 4 ) return 1;
				return lam ( 1 ) + both ( 1 ) + mine ( 1 );
			}
		)" }
	};

	imports_run ( report, files, 3, 7, "a module's lambdas and the statics of its functions are one object in every file" );

}

void tests::imports_refuse_names_that_are_not_exported ( check& report ) {

	const module_file files [ ] = {
		{ "a.ixx", "export module a;\nint secret ( int x ) { return x; }\nstruct inner { int v; };\nexport inner give ( ) { return { 4 }; }\ntemplate < typename T > T quiet ( T x ) { return x; }\nint loose = 3;\nmodule :private;\nint behind ( ) { return 2; }\n" }
	};

	imports_refused ( report, files, 1, "import a;\nint f ( ) {\n\treturn secret ( 1 );\n}\n", "secret is not declared", 3, 16 );
	imports_refused ( report, files, 1, "import a;\nint f ( ) {\n\treturn loose;\n}\n", "loose is not declared", 3, 9 );
	imports_refused ( report, files, 1, "import a;\ninner one;\n", "unknown type name inner", 2, 1 );
	imports_refused ( report, files, 1, "import a;\nint f ( ) {\n\treturn quiet ( 1 );\n}\n", "quiet is not declared", 3, 15 );
	imports_refused ( report, files, 1, "import a;\nint f ( ) {\n\treturn behind ( );\n}\n", "behind is not declared", 3, 16 );
	imports_refused ( report, files, 1, "import a;\nexport int g ( );\n", "export belongs in a module interface", 2, 1 );

}

void tests::imports_refuse_imports_that_cannot_be ( check& report ) {

	const module_file files [ ] = {
		{ "one.ixx", "export module one;\nimport two;\n" },
		{ "two.ixx", "export module two;\nimport one;\n" },
		{ "wrong.ixx", "export module other;\n" }
	};

	imports_refused ( report, files, 3, "import nothing;\n", "cannot find the interface of module nothing", 1, 1 );
	imports_refused ( report, files, 3, "import one;\n", "module one imports itself", 2, 1 );
	imports_refused ( report, files, 3, "import wrong;\n", "does not declare module wrong", 1, 1 );

}

void tests::imports_start_before_their_importers ( check& report ) {

	if ( os::system_now ( ) != os::system_kind::LINUX ) {

		report.skip ( "files of a program for Windows start in the order they are linked in, as with cl" );

		return;

	}

	const module_file files [ ] = {
		{ "main.cpp", "import upper;\nint start = level ( ) + 1;\nint main ( ) {\n\treturn start;\n}\n" },
		{ "upper.ixx", "export module upper;\nimport lower;\nint kept = base_level ( ) * 2;\nexport int level ( ) { return kept; }\n" },
		{ "lower.ixx", "export module lower;\nint twenty ( ) { return 20; }\nint first = twenty ( );\nint second = first / 2;\nexport int base_level ( ) { return first + second / 20; }\n" }
	};
	const module_file later [ ] = {
		{ "main.cpp", "import counts;\nint a = next ( );\nint b = next ( );\nint main ( ) {\n\treturn a * 10 + b;\n}\n" },
		{ "counts.ixx", "export module counts;\nint four ( ) { return 4; }\nint now = four ( );\nexport int next ( ) { return now++; }\n" }
	};

	imports_run ( report, files, 3, 41, "[basic.start.dynamic] what a module holds is ready before its importers start" );
	imports_run ( report, later, 2, 45, "a module starts once" );

}

void tests::imports_name_their_functions_as_other_compilers_do ( check& report ) {

	const module_file files [ ] = {
		{ "core.ixx", "export module shape.core;\nint hidden ( int a ) { return a; }\nexport int counter = 4;\nexport struct box { int w; int size ( ); };\nint box::size ( ) { return w; }\nstruct inner { int v; };\nexport int takes ( box& a, inner* b, box* c ) { return a.w; }\nexport namespace room { int door ( ) { return 1; } }\nexport template < typename T > __declspec ( noinline ) T larger ( T a, T b ) { return a > b ? a : b; }\nexport int uses ( ) { return larger ( 1, 2 ); }\nexport extern \"C\" int plain ( int a ) { return a; }\n" }
	};
	const char* windows [ ] = { "?hidden@@YAHH@Z::<!shape.core>", "?counter@@3HA::<!shape.core>", "?size@box@@QEAAHXZ::<!shape.core>", "?takes@@YAHAEAUbox@@PEAUinner@@PEAU1@@Z::<!shape.core>", "?door@room@@YAHXZ::<!shape.core>", "??$larger@H@@YAHHH@Z::<!shape.core>", "plain" };
	const char* linux [ ] = { "_ZW5shapeW4core6hiddeni", "_ZW5shapeW4core7counter", "_ZNW5shapeW4core3box4sizeEv", "_ZW5shapeW4core5takesRS0_3boxPS0_5innerPS1_", "_ZN4roomW5shapeW4core4doorEv", "_ZW5shapeW4core6largerIiET_S2_S2_", "plain", "_ZGIW5shapeW4core" };
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-modules", root ) == os::file_error::NONE, "a temporary folder" ) )
		return;

	if ( imports_write ( root, files, 1, report ) ) {

		for ( int32_t k = 0; k < 2; k++ ) {

			code::coff_object made;
			code::problems problems;
			bool fine = imports_compile ( root, "core.ixx", k == 0 ? os::system_kind::WINDOWS : os::system_kind::LINUX, made, problems );

			if ( !report.expect ( fine, fine ? "the interface compiles" : link_problems_text ( problems ).get ( ) ) )
				continue;

			for ( int32_t i = 0; i < ( k == 0 ? 7 : 8 ); i++ ) {

				const char* wanted = k == 0 ? windows [ i ] : linux [ i ];
				bool found = false;

				for ( const code::coff_symbol& one : made.symbols )
					found = found || one.name == wanted;

				report.expect ( found, stock::writer ( ).add ( "the object names " ).add ( wanted ).get ( ) );

			}

		}

	}

	os::folder_remove_tree ( root );

}

void tests::imports_tests ( suite& into ) {

	into.add ( "imports_share_names_between_files", imports_share_names_between_files );
	into.add ( "imports_see_a_header_once", imports_see_a_header_once );
	into.add ( "imports_keep_macros_and_helpers_inside", imports_keep_macros_and_helpers_inside );
	into.add ( "imports_share_lambdas_and_statics", imports_share_lambdas_and_statics );
	into.add ( "imports_refuse_names_that_are_not_exported", imports_refuse_names_that_are_not_exported );
	into.add ( "imports_refuse_imports_that_cannot_be", imports_refuse_imports_that_cannot_be );
	into.add ( "imports_start_before_their_importers", imports_start_before_their_importers );
	into.add ( "imports_name_their_functions_as_other_compilers_do", imports_name_their_functions_as_other_compilers_do );

}