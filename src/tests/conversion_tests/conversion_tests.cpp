#include "tests/conversion_tests/conversion_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::conversions_bind_references ( check& report ) {

	language_runs ( R"(
		struct a { int x = 1; a ( ) = default; a ( const a& o ) : x ( o.x + 100 ) { } }; struct b : a { int y = 2; };
		b kept; int num = 4;
		struct gives { operator b& ( ) const { return kept; } operator int& ( ) const { return num; } };
		struct makes { operator b ( ) const { b k; k.x = 5; return k; } };
		struct both { operator const a& ( ) const { return kept; } operator a ( ) const { return a { }; } };
		int raise ( a& v ) { return ++v.x; } int reads ( const a& v ) { return v.x; } int copies ( a v ) { return v.x; }
		bool is_num ( const int& v ) { return &v == &num; } void more ( int& v ) { v++; }
		int failed ( ) {
			gives k; a& r = k; r.x = 9; int& n = k; more ( k ); n++;
			if ( &r != &kept || raise ( k ) != 10 || num != 6 || !is_num ( k ) ) return 1;
			if ( reads ( makes { } ) != 5 || reads ( both { } ) != 10 ) return 2;
			a&& taken = makes { }; a copied ( k );
			return taken.x == 5 && copied.x == 110 && copies ( k ) == 110 && copies ( makes { } ) == 105 ? 0 : 3;
		}
	)", "[dcl.init.ref] a conversion function that gives a class, or one derived from it, is bound without a copy", report );

}

void tests::conversions_look_at_their_object ( check& report ) {

	language_runs ( R"(
		struct pick { operator int ( ) { return 1; } operator int ( ) const { return 2; } };
		struct moved { operator int ( ) & { return 3; } operator int ( ) && { return 4; } };
		struct gains { operator int ( ) const { return 5; } operator double ( ) { return 6.5; } };
		struct child : pick { operator int ( ) const { return 7; } };
		int failed ( ) {
			pick p; const pick c; moved m; gains g; const gains h; const child d;
			int a = p, b = c, e = m, f = moved { }, i = g, j = h, k = d;
			return a == 1 && b == 2 && e == 3 && f == 4 && i == 6 && j == 5 && k == 7 ? 0 : 1;
		}
	)", "[over.match.conv] conversion functions rank by the object they are called on first, then by what they give", report );

	conform_refused ( "struct s { operator int ( ); };\nint f ( const s& v ) { int k = v; return k; }\n", "cannot convert s to int", 2, 28, report );
	conform_refused ( "struct s { operator int ( ) const; };\nint& f ( s& v ) { int& k = v; return k; }\n", "a reference that is not const needs a value of its own type", 2, 24, report );

}

void tests::conversions_make_null_pointers ( check& report ) {

	language_runs ( R"(
		using null = decltype ( nullptr );
		int which ( null ) { return 1; } int which ( const char*, int ) { return 2; }
		null gives ( ) { return 0; }
		int failed ( ) { null a = 0; int* p = a; return which ( 0 ) == 1 && p == nullptr && gives ( ) == nullptr ? 0 : 1; }
	)", "[conv.ptr] a literal zero becomes a nullptr_t", report );

	conform_refused ( "using null = decltype ( nullptr );\nnull f ( ) { return 1; }\n", "cannot convert int to decltype(nullptr)", 2, 21, report );

}

void tests::conversions_reach_copies_a_class_defaults ( check& report ) {

	language_runs ( R"(
		struct in { int n = 1; in ( ) = default; in ( const in& o ) : n ( o.n + 1 ) { } in& operator= ( const in& o ) { n = o.n + 10; return *this; } };
		struct a { in x; int y = 2; a ( ) = default; a ( const a& ) = default; a& operator= ( const a& ) = default; a& operator= ( int k ) { y = k; return *this; } };
		struct top { virtual ~top ( ) = default; int q = 4; }; struct b : top, a { };
		struct gives { operator a ( ) const { a r; r.y = 50; return r; } };
		template < class t > struct view { t n; view ( ) : n ( 0 ) { } view ( const view& ) = default; view& operator= ( const view& ) = default; };
		struct holds { int k = 7; operator view < int > ( ) const { view < int > r; r.n = k; return r; } };
		int failed ( ) {
			a x, y; x.y = 7; y = x;
			if ( y.x.n != 11 || y.y != 7 ) return 1;
			y = 3; y = gives { };
			if ( y.x.n != 11 || y.y != 50 ) return 2;
			( y = x ) = 5; y.operator= ( x );
			if ( y.x.n != 11 || y.y != 7 ) return 3;
			b v, w; v.y = 90; v.q = 5; w = v; w.a::operator= ( x );
			if ( w.x.n != 11 || w.y != 7 || w.q != 5 ) return 4;
			holds h; view < int > m = h, n ( h ), o; o = h;
			return m.n == 7 && n.n == 7 && o.n == 7 ? 0 : 5;
		}
	)", "[class.copy.assign] a defaulted copy or assignment copies the converted value, not the object it comes from", report );

}

void tests::conversion_tests ( suite& into ) {

	into.add ( "conversions_bind_references", conversions_bind_references );
	into.add ( "conversions_look_at_their_object", conversions_look_at_their_object );
	into.add ( "conversions_make_null_pointers", conversions_make_null_pointers );
	into.add ( "conversions_reach_copies_a_class_defaults", conversions_reach_copies_a_class_defaults );

}