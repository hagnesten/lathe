#include "tests/function_name_tests/function_name_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::function_names_say_where_they_stand ( check& report ) {

	language_runs ( R"--(
		constexpr bool same ( const char* a, const char* b ) { while ( *a && *a == *b ) a++, b++; return *a == *b; }
		namespace n { struct box { int v = 0; bool f ( int, char* ) const { return same ( __func__, "f" ) && same ( __FUNCTION__, "n::box::f" ) && same ( __PRETTY_FUNCTION__, "bool n::box::f(int, char *) const" ) && same ( __FUNCSIG__, "bool __cdecl n::box::f(int, char *) const" ); }
			static bool s ( ) { return same ( __PRETTY_FUNCTION__, "static bool n::box::s()" ) && same ( __FUNCSIG__, "static bool __cdecl n::box::s(void)" ); }
			box ( ) { v = same ( __func__, "box" ) && same ( __PRETTY_FUNCTION__, "n::box::box()" ); } }; }
		namespace { bool hidden ( ) { return same ( __PRETTY_FUNCTION__, "bool (anonymous namespace)::hidden()" ); } }
		inline namespace shown { bool open ( ... ) { return same ( __PRETTY_FUNCTION__, "bool open(...)" ); } }
		const char* plain ( int ) { return ""; } const char* ( *rf ( ) ) ( int ) { return same ( __PRETTY_FUNCTION__, "const char *(*rf())(int)" ) ? nullptr : plain; }
		bool takes ( int ( & ) [ 2 ], const char* const*, int n::box::*, void ( n::box::* ) ( ) const ) { return same ( __PRETTY_FUNCTION__, "bool takes(int (&)[2], const char *const *, int n::box::*, void (n::box::*)() const)" ); }
		bool asked ( const char* by = __builtin_FUNCSIG ( ) ) { return same ( by, "int __cdecl failed(void)" ); }
		int failed ( ) {
			if ( !asked ( ) ) return 3;
			static_assert ( sizeof ( __func__ ) == 7 && same ( __func__, "failed" ) );
			constexpr char third = __func__ [ 2 ];
			struct inner { bool f ( ) { return same ( __PRETTY_FUNCTION__, "bool failed()::inner::f()" ); } };
			auto closure = [ ] ( int ) { return same ( __PRETTY_FUNCTION__, "auto failed()::(anonymous class)::operator()(int) const" ); };
			int two [ 2 ] = { }; n::box b;
			if ( !b.v || !b.f ( 1, nullptr ) || !n::box::s ( ) || !hidden ( ) || !open ( ) || rf ( ) ) return 1;
			return third == 'i' && inner ( ).f ( ) && closure ( 1 ) && takes ( two, nullptr, nullptr, nullptr ) ? 0 : 2;
		}
	)--", "[dcl.fct.def.general] __func__ is the function's own name, and __FUNCTION__, __PRETTY_FUNCTION__ and __FUNCSIG__ say its place and type; __builtin_FUNCSIG ( ) as a default argument tells of the caller", report );

	conform_refused ( "int a;\nconst char* b = __func__;\n", "__func__ names the function it is written in, and there is none here", 2, 17, report );

}

void tests::function_names_spell_template_arguments ( check& report ) {

	language_runs ( R"--(
		constexpr bool same ( const char* a, const char* b ) { while ( *a && *a == *b ) a++, b++; return *a == *b; }
		namespace n { enum class e : unsigned char { a, b }; enum u { u0, u1 }; template < class t > struct box { }; }
		template < class t > bool of ( const char* w ) { return same ( __PRETTY_FUNCTION__, w ); }
		template < auto v > bool at ( const char* w ) { return same ( __PRETTY_FUNCTION__, w ); }
		template < class t, class... r > bool all ( const char* w, const t*, r&&... ) { return same ( __PRETTY_FUNCTION__, w ); }
		template < class t > struct out { template < int k > static bool f ( const char* w ) { return same ( __PRETTY_FUNCTION__, w ); } };
		template < class t > bool own ( t ) { return false; } template < > bool own < char > ( char ) { return same ( __PRETTY_FUNCTION__, "bool own(char)" ); }
		int failed ( ) {
			if ( !of < int ( * ) [ 3 ] > ( "bool of(const char *) [t = int (*)[3]]" ) || !of < const n::box < n::e >& > ( "bool of(const char *) [t = const n::box<n::e> &]" ) ) return 1;
			if ( !of < void ( int, ... ) > ( "bool of(const char *) [t = void (int, ...)]" ) || !of < volatile int* const > ( "bool of(const char *) [t = volatile int *const]" ) ) return 2;
			if ( !at < n::e::b > ( "bool at(const char *) [v = n::e::b]" ) || !at < n::u1 > ( "bool at(const char *) [v = n::u1]" ) || !at < static_cast < n::e > ( 200 ) > ( "bool at(const char *) [v = (n::e)200]" ) ) return 3;
			if ( !at < -3 > ( "bool at(const char *) [v = -3]" ) || !at < 4u > ( "bool at(const char *) [v = 4U]" ) || !at < 5ll > ( "bool at(const char *) [v = 5LL]" ) || !at < true > ( "bool at(const char *) [v = true]" ) || !at < nullptr > ( "bool at(const char *) [v = nullptr]" ) ) return 4;
			if ( !at < 'a' > ( "bool at(const char *) [v = 'a']" ) || !at < '\n' > ( "bool at(const char *) [v = '\\n']" ) || !at < '\'' > ( "bool at(const char *) [v = '\\'']" ) || !at < '\x01' > ( "bool at(const char *) [v = '\\x01']" ) || !at < static_cast < short > ( 6 ) > ( "bool at(const char *) [v = (short)6]" ) ) return 5;
			int k = 0; char c = 0;
			if ( !all ( "bool all(const char *, const t *, r &&...) [t = int, r = <char &, double>]", &k, c, 1.5 ) || !all ( "bool all(const char *, const t *, r &&...) [t = int, r = <>]", &k ) ) return 6;
			return out < int >::f < 4 > ( "static bool out<int>::f(const char *) [t = int, k = 4]" ) && own ( 'c' ) ? 0 : 7;
		}
	)--", "__PRETTY_FUNCTION__ lists what each template parameter stands for, enumerators by name", report );

}

void tests::function_name_tests ( suite& into ) {

	into.add ( "function_names_say_where_they_stand", function_names_say_where_they_stand );
	into.add ( "function_names_spell_template_arguments", function_names_spell_template_arguments );

}