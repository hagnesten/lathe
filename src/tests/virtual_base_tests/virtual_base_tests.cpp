#include "tests/virtual_base_tests/virtual_base_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/system_layout_tests/system_layout_tests.h"

void tests::virtual_bases_are_reached_while_objects_are_built ( check& report ) {

	language_runs ( R"(
		int score = 0;
		int told ( ) { int now = score; score = 0; return now; }
		struct base {
			int k = 1;
			virtual int f ( ) { return k; }
			virtual int g ( ) { return k + 1; }
			virtual ~base ( ) { score = score * 10 + k; }
		};
		int ask ( base* p ) { return p->f ( ) * 100 + p->g ( ); }
		struct part : virtual base {
			int m = 2;
			part ( ) { score = score * 10 + ask ( this ); }
			int f ( ) override { return m * 10 + k; }
			~part ( ) { score = score * 10 + f ( ); }
		};
		struct whole : part {
			int pad [ 5 ] = { };
			int n = 3;
			whole ( ) { score = score * 10 + ask ( this ); }
			int g ( ) override { return n; }
			~whole ( ) { score = score * 10 + ask ( this ); }
		};
		struct longer : whole { long long more = 7; };
		struct other : virtual base { int w = 6; other ( ) { } int g ( ) override { return w; } };
		struct far : virtual part { int z = 8; far ( ) { } };
		struct both : far, virtual other { both ( ) { } int h = 1; };
		struct plain : virtual base { int m = 4; int f ( ) override { return m; } };
		struct deep : plain { int pad [ 7 ] = { }; };
		int failed ( ) {
			{
				longer one;
				int ( part::*named ) ( ) = &part::f;
				if ( told ( ) != 23123 ) return 1;
				if ( ask ( &one ) != 2103 || one.part::f ( ) != 21 || ( one.*named ) ( ) != 21 ) return 2;
			}
			if ( told ( ) != 210511 ) return 3;
			{
				both one;
				told ( );
				if ( ask ( &one ) != 2106 || one.part::f ( ) != 21 ) return 4;
			}
			if ( told ( ) != 211 ) return 5;
			deep last;
			return ask ( &last ) == 402 && last.plain::f ( ) == 4 ? 0 : 6;
		}
	)", "[class.cdtor] functions of a virtual base called while an object is built or destroyed, directly, and through two virtual bases", report );

}

void tests::virtual_bases_sit_behind_hidden_offsets_on_windows ( check& report ) {

	const char* letters = R"(
		struct base { int k; virtual int f ( ); virtual int g ( ); virtual ~base ( ); };
		struct part : virtual base { int m; part ( ); int f ( ) override; };
		struct whole : part { int n; };
		struct plain : virtual base { int m; int f ( ) override; };
		struct far : virtual part { far ( ); };
		struct alignas ( 32 ) wide : virtual base { int m; wide ( ); int f ( ) override; };
		#pragma vtordisp ( push, 2 )
		struct always : virtual base { long long m; };
		#pragma vtordisp ( off )
		struct never : virtual base { long long m; never ( ); int f ( ) override; };
		#pragma vtordisp ( pop )
		struct again : virtual base { long long m; again ( ); int f ( ) override; };
		static_assert ( sizeof ( part ) == 40 && sizeof ( whole ) == 48 && sizeof ( plain ) == 32 && sizeof ( wide ) == 64 );
		static_assert ( sizeof ( always ) == 40 && sizeof ( never ) == 32 && sizeof ( again ) == 40 );
		int k1 ( whole& one ) { return one.k; }
		whole a; plain b; far c;
	)";
	const char* const tables [ ] [ 2 ] = {
		{ "??_7whole@@6B@", "?f@part@@$4PPPPPPPM@7EAAHXZ ?g@base@@UEAAHXZ ??_Ewhole@@$4PPPPPPPM@A@EAAPEAXI@Z" },
		{ "??_7plain@@6B@", "?f@plain@@UEAAHXZ ?g@base@@UEAAHXZ ??_Eplain@@UEAAPEAXI@Z" }
	};
	code::coff_object made;

	if ( !link_compile ( letters, "hidden.cpp", made, report ) )
		return;

	for ( const auto& table : tables ) {

		stock::writer got;

		system_layout_table ( made, table [ 0 ], got );
		report.expect ( stock::equal ( got.get ( ), table [ 1 ] ), stock::writer ( ).add ( table [ 0 ] ).add ( " is " ).add ( got.get ( ) ).get ( ) );

	}

	conform_refused ( "#pragma vtordisp ( 3 )\nint x;\n", "#pragma vtordisp takes 0, 1, 2, on or off", 1, 20, report );

}

void tests::overloaded_virtuals_share_a_place_on_windows ( check& report ) {

	const char* letters = R"(
		struct a { virtual void f ( int ); void h ( ); virtual void g ( ); virtual void f ( char ); virtual void h ( int ); virtual void f ( long ); };
		struct b { virtual void f ( int ); virtual void f ( char ); };
		struct c { virtual void h ( int ); };
		struct d : b, c { void f ( char ) override; virtual void h ( long ); virtual void h ( short ); void h ( int ) override; };
		a aa; d dd;
	)";
	const char* const tables [ ] [ 2 ] = {
		{ "??_7a@@6B@", "?f@a@@UEAAXJ@Z ?f@a@@UEAAXD@Z ?f@a@@UEAAXH@Z ?h@a@@UEAAXH@Z ?g@a@@UEAAXXZ" },
		{ "??_7d@@6Bb@@@", "?f@d@@UEAAXD@Z ?f@b@@UEAAXH@Z ?h@d@@UEAAXF@Z ?h@d@@UEAAXJ@Z" },
		{ "??_7d@@6Bc@@@", "?h@d@@UEAAXH@Z" }
	};
	code::coff_object made;

	if ( !link_compile ( letters, "overloads.cpp", made, report ) )
		return;

	for ( const auto& table : tables ) {

		stock::writer got;

		system_layout_table ( made, table [ 0 ], got );
		report.expect ( stock::equal ( got.get ( ), table [ 1 ] ), stock::writer ( ).add ( table [ 0 ] ).add ( " is " ).add ( got.get ( ) ).get ( ) );

	}

}

void tests::destructors_are_called_by_class_name ( check& report ) {

	language_runs ( R"(
		template < class type > struct held { int* count; ~held ( ) { ++*count; } };
		template < class type > void end ( type* one ) { one->type::~type ( ); }
		struct base { int* count; virtual ~base ( ) { *count += 10; } };
		struct part : virtual base { ~part ( ) { *count += 100; } };
		struct whole : part { ~whole ( ) { *count += 1000; } };
		struct none { int k; };
		using named = part;
		int failed ( ) {
			int count = 0;
			union room { char bytes; held < int > first; whole second; part third; room ( ) { } ~room ( ) { } } at, next;
			at.first.count = &count;
			at.first.held < int >::~held ( );
			end ( &at.first );
			if ( count != 2 ) return 1;
			whole one;
			one.count = &count;
			count = 0;
			{
				part two;
				two.count = &count;
				two.named::~part ( );
				if ( count != 110 ) return 2;
			}
			none last;
			last.none::~none ( );
			return count == 220 ? 0 : 3;
		}
	)", "[class.dtor] a destructor named through its class, a template argument or another name, with the virtual bases of the whole object", report );

}

void tests::virtual_base_tests ( suite& into ) {

	into.add ( "virtual_bases_are_reached_while_objects_are_built", virtual_bases_are_reached_while_objects_are_built );
	into.add ( "virtual_bases_sit_behind_hidden_offsets_on_windows", virtual_bases_sit_behind_hidden_offsets_on_windows );
	into.add ( "overloaded_virtuals_share_a_place_on_windows", overloaded_virtuals_share_a_place_on_windows );
	into.add ( "destructors_are_called_by_class_name", destructors_are_called_by_class_name );

}