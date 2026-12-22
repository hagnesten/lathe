#include "tests/trait_tests/trait_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::traits_name_what_a_type_is ( check& report ) {

	language_runs ( R"(
		struct none { }; struct pod { int a; double b; }; struct tight { int a, b; }; struct root { virtual void f ( ) = 0; virtual ~root ( ) = default; };
		struct last final : pod { }; union either { int a; float b; }; enum plain { one }; enum class strict : char { two }; class hidden { int a; public: int b; };
		static_assert ( __is_empty ( none ) && !__is_empty ( pod ) && __is_class ( pod ) && !__is_class ( either ) && __is_union ( either ) && __is_enum ( strict ) && !__is_enum ( int ) );
		static_assert ( __is_abstract ( root ) && __is_polymorphic ( root ) && __has_virtual_destructor ( root ) && !__is_polymorphic ( pod ) && __is_final ( last ) && !__is_final ( pod ) );
		static_assert ( __is_aggregate ( last ) && __is_aggregate ( int [ 2 ] ) && !__is_aggregate ( root ) && !__is_aggregate ( hidden ) );
		static_assert ( __is_standard_layout ( pod ) && !__is_standard_layout ( hidden ) && !__is_standard_layout ( root ) );
		static_assert ( __is_base_of ( pod, last ) && __is_base_of ( pod, const pod ) && !__is_base_of ( last, pod ) && !__is_base_of ( int, int ) );
		static_assert ( __is_member_object_pointer ( int pod::* ) && __is_member_function_pointer ( void ( pod::* ) ( ) const ) && !__is_member_object_pointer ( int* ) && __is_member_pointer ( int pod::* const ) );
		static_assert ( __is_function ( int ( int ) ) && !__is_object ( int ( int ) ) && __is_object ( int* ) && !__is_object ( int& ) && __is_reference ( int&& ) && __is_array ( int [ ] ) );
		static_assert ( __is_signed ( int ) && __is_signed ( double ) && __is_unsigned ( bool ) && !__is_signed ( strict ) && __is_scalar ( strict ) && __is_fundamental ( decltype ( nullptr ) ) );
		static_assert ( __has_unique_object_representations ( tight ) && !__has_unique_object_representations ( pod ) && !__has_unique_object_representations ( double ) && __has_unique_object_representations ( int* ) );
		static_assert ( __is_same ( int, signed ) && !__is_same ( int, const int ) && __is_const ( const int ) && !__is_const ( const int& ) && __is_volatile ( int volatile ) );
		int failed ( ) { return 0; }
	)", "[meta.unary] what the built-in traits answer about a type", report );

}

void tests::traits_know_how_a_class_is_copied ( check& report ) {

	language_runs ( R"(
		struct plain { int a; }; struct owner { owner ( ) = default; owner ( owner&& ) noexcept; owner& operator= ( owner&& ) noexcept; ~owner ( ); };
		struct deep { deep ( const deep& ); deep& operator= ( const deep& ); }; struct holds { deep d; }; struct fixed { const int a; int& b; };
		struct loud { ~loud ( ) noexcept ( false ); }; struct stuck { ~stuck ( ) = delete; }; union mixed { int a; deep d; }; struct takes { takes ( int ) noexcept; explicit takes ( const char* ); };
		static_assert ( __is_trivially_copyable ( plain ) && !__is_trivially_copyable ( holds ) && !__is_trivially_copyable ( mixed ) && __is_trivially_copyable ( const int [ 3 ] ) && !__is_trivially_copyable ( int& ) );
		static_assert ( __is_constructible ( owner, owner ) && !__is_constructible ( owner, const owner& ) && !__is_constructible ( owner, owner& ) && __is_nothrow_constructible ( owner, owner ) && !__is_trivially_constructible ( owner, owner ) );
		static_assert ( __is_constructible ( holds, const holds& ) && !__is_nothrow_constructible ( holds, const holds& ) && !__is_constructible ( mixed, const mixed& ) && __is_trivially_constructible ( plain, const plain& ) );
		static_assert ( __is_assignable ( plain&, plain ) && !__is_assignable ( plain, int ) && !__is_assignable ( const plain&, plain ) && !__is_assignable ( fixed&, fixed ) && __is_trivially_assignable ( plain&, const plain& ) );
		static_assert ( __is_constructible ( takes, int ) && __is_nothrow_constructible ( takes, int ) && !__is_nothrow_constructible ( takes, const char* ) && !__is_constructible ( takes ) && !__is_constructible ( takes, plain ) );
		static_assert ( __is_destructible ( loud ) && !__is_nothrow_destructible ( loud ) && !__is_destructible ( stuck ) && !__is_constructible ( stuck ) && __is_trivially_destructible ( plain ) && !__is_trivially_destructible ( owner ) );
		static_assert ( __is_trivial ( plain ) && !__is_trivial ( takes ) && __is_literal_type ( plain ) && !__is_literal_type ( owner ) && __is_literal_type ( int& ) );
		int failed ( ) { return 0; }
	)", "[meta.unary.prop] construction, assignment and destruction asked of a type", report );

}

void tests::traits_convert_as_the_language_does ( check& report ) {

	language_runs ( R"(
		struct base { }; struct next : base { }; struct takes { takes ( int ); explicit takes ( const char* ); }; struct gives { operator int ( ) const; explicit operator base ( ); };
		static_assert ( __is_convertible_to ( next, base ) && !__is_convertible_to ( base, next ) && __is_convertible_to ( next*, base* ) && !__is_convertible_to ( base*, next* ) );
		static_assert ( __is_convertible_to ( int, takes ) && !__is_convertible_to ( const char*, takes ) && __is_constructible ( takes, const char* ) );
		static_assert ( __is_convertible_to ( gives, int ) && !__is_convertible_to ( gives, base ) && __is_convertible_to ( gives, double ) && __is_constructible ( base, gives ) );
		static_assert ( __is_convertible_to ( void, void ) && !__is_convertible_to ( int, void ) && !__is_convertible_to ( int, int ( ) ) && !__is_convertible_to ( int, int [ 1 ] ) );
		static_assert ( __is_convertible_to ( decltype ( nullptr ), int* ) && !__is_convertible_to ( int, int* ) && __is_convertible_to ( int*, bool ) && !__is_convertible_to ( double, int& ) && __is_convertible_to ( double, const int& ) );
		int failed ( ) { decltype ( nullptr ) none = nullptr; int* a = none; int base::* b = none; return a == nullptr && b == nullptr ? 0 : 1; }
	)", "[meta.rel] conversions asked of two types", report );

}

void tests::traits_report_what_they_cannot_answer ( check& report ) {

	conform_refused ( "struct later;\nbool x = __is_empty ( later );\n", "the type later is declared but not defined", 2, 10, report );
	conform_refused ( "bool x = __is_same ( int );\n", "__is_same takes two types", 1, 10, report );
	conform_refused ( "using x = __underlying_type ( int );\n", "__underlying_type needs an enumeration", 1, 29, report );
	conform_refused ( "using x = __type_pack_element < 2, int, char >;\n", "the index of __type_pack_element is past the end of its types", 1, 11, report );

}

void tests::parentheses_fill_aggregates ( check& report ) {

	language_runs ( R"(
		int made = 0; int gone = 0; struct counted { int v; counted ( int a ) : v ( a ) { made = made * 10 + a; } counted ( const counted& o ) : v ( o.v ) { made = made * 10 + 9; } ~counted ( ) { gone = gone * 10 + v; } };
		struct pod { int a; double b = 7; int c; }; struct next : pod { int d; }; struct pair { counted x, y; }; union either { int i; float f; };
		struct holder { pod p; int list [ 3 ]; holder ( ) : p ( 1, 2.5 ), list ( 4, 5 ) { } };
		pod whole ( 1, 2, 3 ); constexpr pod known ( 4 ); static_assert ( known.a == 4 && known.b == 7 && known.c == 0 ); int listed [ 3 ] ( 9, 8 );
		template < class t, class... a > t build ( a... x ) { return t ( x... ); }
		static_assert ( __is_constructible ( pod, int, float ) && !__is_constructible ( pod, int, int, int, int ) && __is_constructible ( next, pod, int ) );
		int failed ( ) {
			pod one ( 1 ), narrowed ( 2, 3, 4.9 ); next two ( pod ( 5, 6 ), 7 ); either u ( 3 ); holder h;
			if ( one.b != 7 || one.c != 0 || narrowed.c != 4 || two.a != 5 || two.b != 6 || two.d != 7 || u.i != 3 ) return 1;
			if ( h.p.b != 2.5 || h.p.c != 0 || h.list [ 1 ] != 5 || h.list [ 2 ] != 0 || whole.c != 3 || listed [ 1 ] != 8 || listed [ 2 ] != 0 ) return 2;
			if ( build < pod > ( 1, 2.0, 3 ).c != 3 || static_cast < pod > ( 3.7 ).a != 3 ) return 3;
			{ pair p ( 1, 2 ); pair q ( p.y, 3 ); if ( q.x.v != 2 ) return 4; }
			return made == 1293 && gone == 3221 ? 0 : 5;
		}
	)", "[dcl.init.general] aggregates filled by values in parentheses", report );

}

void tests::traits_compare_layouts ( check& report ) {

	language_runs ( R"(
		struct a { int x; char c; }; struct b { int y; char d; }; struct c { int y; signed char d; }; struct e : a { }; struct f : a { int z; }; struct em { }; struct g : em { int k; };
		union u { int a; float b; }; union v { float b; int a; }; enum p : char { }; enum class q : char { }; struct h { int k : 3; }; struct i { int k : 4; };
		static_assert ( __is_layout_compatible ( a, const b ) && !__is_layout_compatible ( a, c ) && __is_layout_compatible ( u, v ) && __is_layout_compatible ( p, q ) );
		static_assert ( !__is_layout_compatible ( h, i ) && !__is_layout_compatible ( int, unsigned ) && __is_layout_compatible ( a, e ) && !__is_layout_compatible ( a, f ) );
		static_assert ( __is_pointer_interconvertible_base_of ( a, e ) && !__is_pointer_interconvertible_base_of ( a, f ) && __is_pointer_interconvertible_base_of ( em, g ) );
		static_assert ( __is_pointer_interconvertible_base_of ( a, const a ) && !__is_pointer_interconvertible_base_of ( int, int ) && !__is_pointer_interconvertible_base_of ( e, a ) );
		int failed ( ) { return 0; }
	)", "[basic.types.general] classes, unions and enums with the same members in the same order share a layout", report );

}

void tests::sequences_and_elements_come_from_packs ( check& report ) {

	language_runs ( R"(
		template < class t, t... v > struct row { static constexpr int count = sizeof... ( v ); static constexpr int sum = ( 0 + ... + static_cast < int > ( v ) ); };
		template < unsigned n > using upto = __make_integer_seq < row, unsigned, n >; template < unsigned i, class... t > using pick = __type_pack_element < i, t... >;
		static_assert ( upto < 0 >::count == 0 && upto < 5 >::sum == 10 && upto < 100 >::sum == 4950 && __is_same ( upto < 2 >, row < unsigned, 0, 1 > ) );
		static_assert ( __is_same ( pick < 0, char, short >, char ) && __is_same ( pick < 1, char, short >, short ) );
		template < class... t > struct sizes { template < unsigned... i > static constexpr int each ( row < unsigned, i... > ) { return ( 0 + ... + static_cast < int > ( sizeof ( pick < i, t... > ) * ( i + 1 ) ) ); } };
		static_assert ( sizes < char, short, double >::each ( upto < 3 > { } ) == 1 + 4 + 24 );
		enum small : unsigned char { a }; enum class strict { b }; template < class t > struct under { using type = __underlying_type ( t ); };
		static_assert ( __is_same ( under < small >::type, unsigned char ) && __is_same ( __underlying_type ( strict ), int ) );
		int failed ( ) { return 0; }
	)", "integer sequences, elements of packs and the type under an enumeration", report );

}

void tests::trait_tests ( suite& into ) {

	into.add ( "traits_name_what_a_type_is", traits_name_what_a_type_is );
	into.add ( "traits_know_how_a_class_is_copied", traits_know_how_a_class_is_copied );
	into.add ( "traits_convert_as_the_language_does", traits_convert_as_the_language_does );
	into.add ( "traits_report_what_they_cannot_answer", traits_report_what_they_cannot_answer );
	into.add ( "parentheses_fill_aggregates", parentheses_fill_aggregates );
	into.add ( "traits_compare_layouts", traits_compare_layouts );
	into.add ( "sequences_and_elements_come_from_packs", sequences_and_elements_come_from_packs );

}