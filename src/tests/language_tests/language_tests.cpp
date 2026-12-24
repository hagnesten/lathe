#include "tests/language_tests/language_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

#define LANGUAGE_WALK R"(
	int lives = 0, copies = 0, moves = 0;
	struct part {
		int id;
		explicit part ( int n ) : id ( n ) { lives++; }
		part ( const part& one ) : id ( one.id ) { lives++; copies++; }
		part ( part&& one ) : id ( one.id ) { lives++; moves++; one.id = 0; }
		part& operator= ( const part& one ) { id = one.id; copies++; return *this; }
		part& operator= ( part&& one ) { id = one.id; moves++; one.id = 0; return *this; }
		~part ( ) { lives--; }
	};
	struct walk {
		part at;
		explicit walk ( const int& n ) : at ( n ) { }
		walk ( const walk& ) = default;
		walk ( walk&& ) = default;
		walk& operator= ( const walk& ) = default;
		walk& operator= ( walk&& ) = default;
		~walk ( ) = default;
		int& operator* ( ) { return at.id; }
		walk& operator++ ( ) { at.id--; return *this; }
		bool operator!= ( const walk& other ) const { return at.id != other.at.id; }
	};
	walk begin ( walk from ) { return from; }
	walk end ( walk ) { return walk ( 0 ); }
)"

void tests::language_runs ( const char* letters, const char* what, check& report ) {

	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using none = int32_t ( * ) ( );

		report.same ( reinterpret_cast < none > ( back_function ( program, "failed()" ) ) ( ), 0, what );

	}

	back_release ( program );

}

void tests::templates_defined_after_their_declaration ( check& report ) {

	language_runs ( R"(
		namespace box {
			template < typename type, typename... parts > type* make ( void* at, parts&&... given );
			template < typename type > void clear ( type* at );
			template < typename type > int early ( type value, int extra = 7 );
			struct holder { template < typename type > type twice ( type value ) const; };
		}
		inline void* operator new ( decltype ( sizeof ( 0 ) ), void* at ) noexcept { return at; }
		int before ( ) { return box::early ( 5 ) + box::early ( 1.5 ); }
		template < typename made, typename... pieces > made* box::make ( void* at, pieces&&... given ) { return new ( at ) made ( static_cast < pieces&& > ( given )... ); }
		template < typename item > void box::clear ( item* at ) { at->~item ( ); }
		template < typename whole > int box::early ( whole value, int extra ) { return static_cast < int > ( value ) * 10 + extra; }
		template < typename number > number box::holder::twice ( number value ) const { return value + value; }
		struct pair { int a; int b; pair ( int x, int y ) : a ( x ), b ( y ) { } ~pair ( ) { a = -1; } };
		int failed ( ) {
			unsigned long long room = 0;
			pair* made = box::make < pair > ( &room, 3, 4 );
			if ( made->a != 3 || made->b != 4 ) return 1;
			box::clear ( made );
			if ( made->a != -1 ) return 2;
			int count = 3;
			box::clear ( &count );
			if ( count != 3 ) return 3;
			box::holder h;
			if ( h.twice ( 21 ) != 42 || h.twice ( 1.5 ) != 3.0 ) return 4;
			return before ( ) == 74 ? 0 : 5;
		}
	)", "[temp.fct] templates called before their definition, defined under other parameter names, with packs and default arguments", report );

}

void tests::atomics_and_built_in_functions_give_known_values ( check& report ) {

	language_runs ( R"(
		typedef unsigned int u32; typedef unsigned long long u64; typedef long long i64;
		u32 seed = 0x00F01234u; u64 wide = 0x0000F0F012345678ull; u32 held = 5; u64 held64 = 9; unsigned char held8 = 250;
		constexpr int counted ( unsigned value ) { return __builtin_clz ( value ) * 100 + __builtin_popcount ( value ); }
		static_assert ( counted ( 0xFF ) == 2408 );
		static_assert ( __builtin_ctzll ( 0x100000000ull ) == 32 && __builtin_bswap16 ( 0x1234 ) == 0x3412 && __builtin_bitreverse8 ( 1 ) == 128 );
		static_assert ( __builtin_bit_cast ( unsigned, 1.0f ) == 0x3F800000u && __builtin_inf ( ) > 1e300 && __builtin_nanf ( "" ) != __builtin_nanf ( "" ) );
		constexpr bool overflows ( int a, int b ) { int made = 0; return __builtin_mul_overflow ( a, b, &made ); }
		static_assert ( overflows ( 65536, 65536 ) && !overflows ( 46340, 46340 ) );
		template < typename a, typename b, typename c > bool add ( a x, b y, c* out ) { return __builtin_add_overflow ( x, y, out ); }
		template < typename a, typename b, typename c > bool sub ( a x, b y, c* out ) { return __builtin_sub_overflow ( x, y, out ); }
		template < typename a, typename b, typename c > bool mul ( a x, b y, c* out ) { return __builtin_mul_overflow ( x, y, out ); }
		int failed ( ) {
			if ( __builtin_clz ( seed ) != 8 || __builtin_ctz ( seed ) != 2 || __builtin_popcount ( seed ) != 9 ) return 1;
			if ( __builtin_clzll ( wide ) != 16 || __builtin_ctzll ( wide ) != 3 || __builtin_popcountll ( wide ) != 21 ) return 2;
			if ( __builtin_bswap32 ( seed ) != 0x3412F000u || __builtin_bswap64 ( wide ) != 0x78563412F0F00000ull ) return 3;
			if ( __builtin_bitreverse32 ( seed ) != 0x2C480F00u || __builtin_bitreverse64 ( 1ull << ( seed & 7 ) ) != 1ull << 59 ) return 4;
			i64 s64 = 0; u64 r64 = 0; int s32 = 0; u32 r32 = 0; short s16 = 0;
			if ( mul ( wide, 65536ull, &r64 ) || r64 != 0xF0F0123456780000ull || !mul ( wide, 131074ull, &r64 ) ) return 5;
			if ( mul ( -3ll, 5ull, &s64 ) || s64 != -15 || !mul ( -3ll, 5ull, &r64 ) || !mul ( -9223372036854775807ll, 2ll, &s64 ) ) return 6;
			if ( !add ( 0xFFFFFFFFFFFFFFFFull, 1ull, &r64 ) || r64 != 0 || add ( 0xFFFFFFFFFFFFFFFFull, -1ll, &r64 ) || r64 != 0xFFFFFFFFFFFFFFFEull ) return 7;
			if ( !sub ( 3u, 5u, &r32 ) || r32 != 0xFFFFFFFEu || sub ( 3u, 5u, &s32 ) || s32 != -2 ) return 8;
			if ( mul ( 0xFFFFFFFFu, 0xFFFFFFFFu, &r64 ) || r64 != 0xFFFFFFFE00000001ull || !mul ( 0xFFFFFFFFu, 0xFFFFFFFFu, &s64 ) ) return 9;
			if ( !add ( 32767, 1, &s16 ) || s16 != -32768 ) return 10;
			if ( __atomic_fetch_or ( &held, 8u, __ATOMIC_SEQ_CST ) != 5 || held != 13 || __atomic_fetch_and ( &held, 9u, __ATOMIC_SEQ_CST ) != 13 || held != 9 ) return 11;
			if ( __atomic_add_fetch ( &held8, 10, __ATOMIC_SEQ_CST ) != 4 || held8 != 4 ) return 12;
			if ( __atomic_sub_fetch ( &held64, 10ull, __ATOMIC_SEQ_CST ) != 0xFFFFFFFFFFFFFFFFull || __atomic_exchange_n ( &held64, 6ull, __ATOMIC_SEQ_CST ) != 0xFFFFFFFFFFFFFFFFull ) return 13;
			u64 want = 5;
			if ( __atomic_compare_exchange_n ( &held64, &want, 1ull, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST ) || want != 6 ) return 14;
			if ( !__atomic_compare_exchange_n ( &held64, &want, 1ull, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST ) || held64 != 1 ) return 15;
			__atomic_store_n ( &held64, 77ull, __ATOMIC_RELEASE );
			if ( __atomic_load_n ( &held64, __ATOMIC_ACQUIRE ) != 77 ) return 16;
			__builtin_ia32_pause ( );
			__atomic_thread_fence ( __ATOMIC_SEQ_CST );
			#ifdef _WIN32
			if ( *reinterpret_cast < u64* > ( __readgsqword ( 0x30 ) + 0x30 ) != __readgsqword ( 0x30 ) ) return 17;
			#endif
			struct both { u32 low; u32 high; };
			both split = __builtin_bit_cast ( both, wide );
			return split.low == 0x12345678u && split.high == 0xF0F0u && __builtin_bit_cast ( u64, split ) == wide ? 0 : 18;
		}
	)", "bit counting, byte order, checked arithmetic, atomics, the thread block and bit casts", report );

}

void tests::references_live_in_fields_and_globals ( check& report ) {

	language_runs ( R"(
		int g = 3; int& alias = g; const int& fixed = g; extern int& later;
		struct view { int& target; const int& reading; int add ( ) { return target += reading; } };
		struct base { int a; }; struct derived : base { int b; derived ( int x, int y ) : b ( y ) { a = x; } };
		struct holder { derived& d; int& c = g; holder ( derived& given ) : d ( given ) { } int sum ( ) const { return d.a + d.b + c; } };
		struct seen { mutable int reads; int value; int read ( ) const { reads++; return value * 10 + reads; } };
		view shared = { g, g };
		view make ( int& x ) { return { x, g }; }
		int failed ( ) {
			alias = 4;
			if ( g != 4 || fixed != 4 || later != 9 ) return 1;
			if ( shared.add ( ) != 8 || g != 8 ) return 2;
			int mine = 10;
			view v = make ( mine );
			if ( v.add ( ) != 18 || mine != 18 ) return 3;
			view w { .target = mine, .reading = 5 };
			if ( w.add ( ) != 23 ) return 4;
			derived d ( 1, 2 );
			holder h ( d );
			d.b = 7;
			if ( h.sum ( ) != 16 ) return 5;
			base& up = d;
			if ( static_cast < derived& > ( up ).b != 7 || static_cast < base& > ( d ).a != 1 ) return 6;
			const seen once = { 0, 4 };
			return once.read ( ) == 41 && once.read ( ) == 42 ? 0 : 7;
		}
		int nine = 9;
		int& later = nine;
	)", "[dcl.ref] references as fields and globals follow what they name, and a mutable field changes in a const object", report );
	conform_refused ( "struct view { int& at; };\nview f ( const int& x ) {\n\treturn { x };\n}\n", "this reference would drop const", 3, 9, report );

}

void tests::temporaries_are_built_and_destroyed_once ( check& report ) {

	language_runs ( R"(
		int trace [ 32 ]; int used = 0;
		struct part {
			int tag;
			part ( int given ) : tag ( given ) { trace [ used++ ] = tag; }
			part ( const part& other ) : tag ( other.tag + 100 ) { trace [ used++ ] = tag; }
			part ( part&& other ) : tag ( other.tag + 1000 ) { other.tag = 50; trace [ used++ ] = tag; }
			~part ( ) { trace [ used++ ] = -tag; }
		};
		int take ( const part& one ) { return one.tag; }
		int follows ( const int* wanted, int count ) {
			bool same = used == count;
			for ( int i = 0; i < count && same; i++ ) same = trace [ i ] == wanted [ i ];
			used = 0;
			return same;
		}
		int failed ( ) {
			for ( int i = 0; i < 2; i++ ) {
				{
					part a ( 1 );
					part b = i == 0 ? a : part ( 2 );
				}
				const int copied [ 4 ] = { 1, 101, -101, -1 }; const int built [ 4 ] = { 1, 2, -2, -1 };
				if ( !follows ( i == 0 ? copied : built, 4 ) ) return 10 + i;
				bool both = i == 0 && take ( part ( 3 ) ) == 3;
				const int three [ 2 ] = { 3, -3 };
				if ( both != ( i == 0 ) || !follows ( three, i == 0 ? 2 : 0 ) ) return 20 + i;
				if ( take ( i == 0 ? part ( 4 ) : part ( 5 ) ) != 4 + i ) return 30 + i;
				const int chosen [ 2 ] = { 4 + i, -4 - i };
				if ( !follows ( chosen, 2 ) ) return 40 + i;
			}
			{ part a ( 6 ); part b = static_cast < part&& > ( a ); }
			const int moved [ 4 ] = { 6, 1006, -1006, -50 };
			return follows ( moved, 4 ) ? 0 : 50;
		}
	)", "[class.temporary] a temporary made on one path is destroyed on that path only, and one that starts a variable becomes it", report );
	conform_refused ( "struct a { };\nstruct b { };\nvoid f ( bool x ) {\n\tx ? a ( ) : b ( );\n}\n", "the two sides of ?: have types that do not mix: a and b", 4, 4, report );

}

void tests::temporaries_end_with_their_full_expression ( check& report ) {

	language_runs ( R"(
		int live = 0; int most = 0; int sum = 0;
		struct item {
			int value = 1;
			item ( ) { live++; most = live > most ? live : most; }
			item ( const item& other ) : value ( other.value ) { live++; most = live > most ? live : most; }
			~item ( ) { live--; }
			int read ( ) const { return value; }
		};
		struct three { item held; int at [ 3 ] = { 1, 2, 3 }; const int* begin ( ) const { return at; } const int* end ( ) const { return at + 3; } three copy ( ) const { return *this; } };
		three numbers ( ) { return { }; }
		item give ( ) { return { }; }
		bool ended ( ) { bool fine = live == 0 && most == 1; live = 0; most = 0; return fine; }
		void leaves ( ) { for ( int one : numbers ( ) ) if ( one == 2 ) return; }
		struct whole { int a = give ( ).value; int b; whole ( ) : b ( give ( ).value ) { } whole ( int x ) : b ( give ( ).value + x + give ( ).read ( ) * 0 ) { } whole ( int x, int y ) : whole ( x + y + give ( ).value ) { } };
		struct over : item { int c; over ( ) : item ( give ( ) ), c ( give ( ).value ) { } };
		int failed ( ) {
			for ( int one : numbers ( ) ) { sum += one * 10 + live; if ( one == 2 ) break; }
			if ( sum != 32 || !ended ( ) ) return 1;
			leaves ( );
			if ( !ended ( ) ) return 2;
			for ( int one : numbers ( ).copy ( ) ) sum += one;
			if ( sum != 38 || live != 0 ) return 3;
			most = 0;
			int i = 0;
			for ( give ( ).read ( ); i < give ( ).value * 3; give ( ).read ( ), i++ ) sum += live;
			if ( sum != 38 || i != 3 || live != 0 ) return 4;
			most = 0;
			switch ( give ( ).value ) { case 1: sum += live + 1; }
			switch ( int one = give ( ).value; one + give ( ).value ) { case 2: sum += live + 1; }
			if ( sum != 40 || !ended ( ) ) return 5;
			whole plain;
			if ( plain.a + plain.b != 2 || !ended ( ) ) return 6;
			whole handed ( 2, 3 );
			if ( handed.b != 7 || live != 0 ) return 7;
			{ over one; if ( one.c != 1 || live != 1 ) return 8; }
			return live == 0 ? 0 : 9;
		}
	)", "[class.temporary] the temporaries of a range live as long as the loop, all others until their expression ends", report );

}

void tests::returned_locals_are_built_in_place ( check& report ) {

	language_runs ( R"(
		int copies = 0; int moves = 0; int live = 0;
		struct big {
			int at [ 8 ]; big* self;
			big ( int x ) : self ( this ) { at [ 0 ] = x; live++; }
			big ( const big& o ) : self ( this ) { at [ 0 ] = o.at [ 0 ]; copies++; live++; }
			big ( big&& o ) : self ( this ) { at [ 0 ] = o.at [ 0 ]; o.at [ 0 ] = -1; moves++; live++; }
			~big ( ) { live--; }
		};
		big named ( int x ) { big made ( x ); made.at [ 0 ]++; return made; }
		big early ( int x ) { if ( x < 0 ) return big ( 0 ); big made ( x ); if ( x > 10 ) return made; made.at [ 0 ] = 7; return made; }
		big either ( int x ) { big a ( 1 ); big b ( 2 ); if ( x ) return a; return b; }
		struct owner { big held; owner ( ) : held ( 5 ) { } big give ( ) { return static_cast < big&& > ( held ); } big show ( ) { return held; } };
		big passed ( big given ) { return given; }
		auto deduced ( int x ) { big made ( x ); return made; }
		int failed ( ) {
			{
				big a = named ( 3 );
				if ( a.at [ 0 ] != 4 || a.self != &a || copies + moves != 0 ) return 1;
				big b = early ( 20 ); big c = early ( 2 ); big d = early ( -1 );
				if ( b.at [ 0 ] != 20 || c.at [ 0 ] != 7 || d.at [ 0 ] != 0 || b.self != &b || c.self != &c || copies + moves != 0 ) return 2;
				big e = either ( 1 ); big f = either ( 0 );
				if ( e.at [ 0 ] != 1 || f.at [ 0 ] != 2 || copies != 0 || moves == 0 || e.self != &e || f.self != &f ) return 3;
				moves = 0;
				owner o; big g = o.show ( );
				if ( copies != 1 || moves != 0 || o.held.at [ 0 ] != 5 ) return 4;
				big h = o.give ( );
				if ( copies != 1 || moves != 1 || o.held.at [ 0 ] != -1 || h.at [ 0 ] != 5 ) return 5;
				big i = passed ( big ( 9 ) );
				if ( copies != 1 || moves != 2 || i.at [ 0 ] != 9 ) return 6;
				big j = deduced ( 11 );
				auto maker = [ ] ( int x ) { big made ( x * 2 ); return made; };
				big k = maker ( 4 );
				if ( j.at [ 0 ] != 11 || k.at [ 0 ] != 8 || k.self != &k || moves != 2 ) return 7;
			}
			return live == 0 ? 0 : 8;
		}
	)", "[class.copy.elision] a local returned by name is built in the caller's object when no other return can see it, and is moved otherwise", report );
	conform_refused ( "struct a { };\nstruct b { };\na f ( ) {\n\treturn b ( );\n}\n", "cannot return b from a function that returns a", 4, 9, report );

}

void tests::variadic_functions_read_their_arguments ( check& report ) {

	language_runs ( R"(
		typedef __builtin_va_list list;
		struct small { int a; int b; }; struct large { int at [ 5 ]; };
		int sum ( int count, ... ) {
			list all; int total = 0;
			__builtin_va_start ( all, count );
			for ( int i = 0; i < count; i++ ) total += __builtin_va_arg ( all, int );
			__builtin_va_end ( all );
			return total;
		}
		double mixed ( const char* kinds, ... ) {
			list all; list again; double total = 0;
			__builtin_va_start ( all, kinds );
			__builtin_va_copy ( again, all );
			for ( int pass = 0; pass < 2; pass++ )
				for ( const char* at = kinds; *at; at++ ) {
					list& from = pass ? again : all;
					if ( *at == 'f' ) total += __builtin_va_arg ( from, double );
					else if ( *at == 'l' ) total += static_cast < double > ( __builtin_va_arg ( from, long long ) );
					else if ( *at == 's' ) { small one = __builtin_va_arg ( from, small ); total += one.a * one.b; }
					else if ( *at == 'b' ) total += __builtin_va_arg ( from, large ).at [ 4 ];
					else total += __builtin_va_arg ( from, int );
				}
			return total;
		}
		int which ( int ) { return 1; } int which ( ... ) { return 2; }
		int failed ( ) {
			if ( sum ( 0 ) != 0 || sum ( 2, 40, 2 ) != 42 || sum ( 6, 1, 2, 3, 4, 5, 6 ) != 21 ) return 1;
			large four = { { 0, 0, 0, 0, 400 } }; char letter = 3; float half = 0.5f;
			if ( mixed ( "iflsbf", letter, half, 10000000000ll, small { 6, 7 }, four, 0.25 ) != 2 * ( 3 + 0.5 + 10000000000.0 + 42 + 400 + 0.25 ) ) return 2;
			int ( *through ) ( int, ... ) = sum;
			if ( through ( 5, 1, 1, 1, 1, 1 ) != 5 ) return 3;
			return which ( 3 ) == 1 && which ( 2.0 ) == 1 && which ( "x" ) == 2 && which ( ) == 2 ? 0 : 4;
		}
	)", "[expr.call] arguments for ... are promoted and read back in order from registers and the stack", report );
	conform_refused ( "void f ( int x ) {\n\tchar* all;\n\t__builtin_va_start ( all, x );\n}\n", "only a function whose parameters end with ... can start a va_list", 3, 2, report );
	conform_refused ( "void f ( int x, ... );\nvoid g ( ) {\n\tf ( 1, { 2 } );\n}\n", "an argument for ... needs a type of its own", 3, 4, report );

}

void tests::globals_are_filled_by_constexpr_functions ( check& report ) {

	language_runs ( R"(
		struct rows { unsigned int at [ 256 ]; const char* name; const int* first; };
		constexpr int counts [ 3 ] = { 5, 6, 7 };
		constexpr rows make ( unsigned int poly ) {
			rows out = { };
			for ( unsigned int i = 0; i < 256; i++ ) {
				unsigned int c = i;
				for ( int k = 0; k < 8; k++ ) c = c & 1 ? ( c >> 1 ) ^ poly : c >> 1;
				out.at [ i ] = c;
			}
			out.name = "crc";
			out.first = counts + 1;
			return out;
		}
		constinit const rows table = make ( 0xEDB88320u );
		struct point { int x; int y; constexpr point ( int a, int b ) : x ( a * 2 ), y ( b + 1 ) { } constexpr int area ( ) const { return x * y; } };
		constexpr point corner ( 3, 4 );
		point moving = { 5, 6 };
		int areas [ corner.area ( ) ];
		const int three ( 3 ); extern int unused ( const point& given ); point centered ( point ( 1, 1 ) ); int* where ( &moving.y ); int spare [ three ];
		static_assert ( sizeof ( areas ) == 30 * sizeof ( int ) );
		constexpr unsigned int mark ( const char* text ) { unsigned int made = 0; for ( int i = 0; text [ i ]; i++ ) made |= static_cast < unsigned int > ( text [ i ] ) << ( i * 8 ); return made; }
		int pick ( unsigned int which ) { switch ( which ) { case mark ( "*" ): return 1; case mark ( "<<" ): return 2; default: return 0; } }
		int failed ( ) {
			if ( table.at [ 1 ] != 0x77073096u || table.at [ 255 ] != 0x2D02EF8Du || table.name [ 1 ] != 'r' || table.first [ 0 ] != 6 ) return 1;
			if ( moving.x != 10 || moving.y != 7 || ++moving.x != 11 ) return 2;
			if ( centered.x != 2 || centered.y != 2 || where != &moving.y || sizeof ( spare ) != 12 ) return 4;
			return pick ( '*' ) == 1 && pick ( 0x3C3C ) == 2 && pick ( 0 ) == 0 ? 0 : 3;
		}
	)", "[expr.const] constexpr functions and constructors fill globals, with addresses in them, and make case labels and array sizes", report );
	conform_refused ( "int now ( );\nstruct box { int a; };\nbox make ( ) { return { now ( ) }; }\nbox made = make ( );\n", "a global needs a constant initializer; no code runs when a module loads: the initializer calls", 4, 5, report );
	conform_refused ( "struct at { const int* here; };\nconstexpr at make ( ) { int x = 3; at out = { &x }; return out; }\nat made = make ( );\n", "keeps the address of something that ends with the evaluation", 3, 4, report );

}

void tests::lambdas_copy_what_they_capture ( check& report ) {

	language_runs ( R"(
		int alive = 0;
		int copies = 0;
		struct counted {
			int value;
			counted ( int given ) : value ( given ) { alive++; }
			counted ( const counted& other ) : value ( other.value ) { alive++; copies++; }
			~counted ( ) { alive--; }
		};
		struct flags { unsigned low : 4; unsigned high : 28; };
		int twice ( int x ) { return x * 2; }
		int through ( int& number, counted& one, int ( &call ) ( int ), int ( &list ) [ 3 ] ) {
			auto named = [ number, one, call, list ] { return number + one.value + call ( 4 ) + list [ 1 ]; };
			auto all = [ = ] { return number * 10 + one.value + list [ 2 ]; };
			auto seen = [ & ] { return number * 10 + one.value + list [ 2 ]; };
			if ( copies != 2 || alive != 3 ) return 1;
			number = 50;
			one.value = 7;
			list [ 1 ] = 90;
			list [ 2 ] = 70;
			return named ( ) == 17 && all ( ) == 19 && seen ( ) == 577 ? 0 : 2;
		}
		int failed ( ) {
			int number = 1;
			int list [ 3 ] = { 4, 5, 6 };
			{
				counted one ( 3 );
				if ( int wrong = through ( number, one, twice, list ) ) return wrong;
				if ( alive != 1 ) return 3;
			}
			if ( alive != 0 ) return 4;
			auto counts = [ number ] ( ) mutable { return ++number; };
			auto adds = [ number ] ( auto step ) mutable { return number += step; };
			counts ( );
			adds ( 5 );
			if ( counts ( ) != 52 || adds ( 5 ) != 60 || number != 50 ) return 5;
			flags bits { 9, 1 };
			auto [ low, high ] = bits;
			return [ low, high ] { return low * 10 + high; } ( ) == 91 ? 0 : 6;
		}
	)", "[expr.prim.lambda.capture] a copy takes the value a reference stands for, copies and destroys classes and arrays, and changes only in a mutable lambda", report );
	conform_refused ( "void f ( int y ) {\n\tauto g = [ y ] { y = 2; };\n}\n", "cannot assign to a const value", 2, 21, report );
	conform_refused ( "struct s { int a : 3; };\nvoid f ( s& one ) {\n\tauto& [ a ] = one;\n\tauto g = [ &a ] { return a; };\n}\n", "a bit-field cannot be captured by reference", 4, 14, report );

}

void tests::lambdas_become_function_pointers ( check& report ) {

	language_runs ( R"(
		int run ( int ( *f ) ( int ), int x ) { return f ( x ); }
		struct big { long long a, b, c; }; struct pair { float x, y; };
		int failed ( ) {
			if ( run ( [ ] ( int x ) { return x + 5; }, 1 ) != 6 || run ( [ ] ( auto x ) { return x + 6; }, 1 ) != 7 ) return 1;
			big ( *f ) ( long long ) = [ ] ( long long x ) { return big { x, x + 1, x + 2 }; };
			pair ( *g ) ( float ) = [ ] ( float x ) { return pair { x, x * 2 }; };
			if ( f ( 4 ).c != 6 || g ( 4 ).y != 8 ) return 2;
			auto down = + [ ] ( int x ) { return x - 1; };
			return down ( 3 ) == 2 && down == down ? 0 : 3;
		}
	)", "[expr.prim.lambda.closure] a lambda without captures converts to a pointer to a plain function, results in memory and registers included", report );
	conform_refused ( "void f ( int y ) {\n\tint ( *p ) ( int ) = [ y ] ( int x ) { return x + y; };\n}\n", "cannot convert lambda_0 to int(int)*", 2, 9, report );

}

void tests::function_names_stand_for_pointers ( check& report ) {

	language_runs ( R"(
		int twice ( int x ) { return x * 2; } int thrice ( int x ) { return x * 3; }
		long scaled ( long x ) { return x; } double scaled ( double x ) { return x / 2; }
		template < typename t > t half ( t x ) { return x / 2; }
		template < typename f > int call ( f given, int x ) { return given ( x ); }
		int run ( int ( *f ) ( int ), int x ) { return f ( x ); }
		int failed ( ) {
			volatile int three = 3;
			int ( *chosen ) ( int ) = three > 2 ? twice : thrice;
			int ( *none ) ( int ) = three > 5 ? twice : nullptr;
			if ( chosen ( 3 ) != 6 || chosen == thrice || chosen != twice || none ) return 1;
			if ( run ( half < int >, 8 ) != 4 || run ( half, 6 ) != 3 || call ( half < int >, 10 ) != 5 || call ( thrice, 2 ) != 6 ) return 2;
			double ( *whole ) ( double ) = scaled;
			if ( whole ( 5 ) != 2.5 ) return 3;
			auto number = reinterpret_cast < unsigned long long > ( twice );
			if ( reinterpret_cast < int ( * ) ( int ) > ( number ) ( 4 ) != 8 || ( unsigned long long ) half < int > == number ) return 4;
			return ( void* ) twice == reinterpret_cast < void* > ( &twice ) && static_cast < bool > ( thrice ) ? 0 : 5;
		}
	)", "[over.over] a function name or template is the pointer its use asks for", report );
	conform_refused ( "int f ( int );\nint f ( long );\nfloat ( *p ) ( ) = f;\n", "no f has the type float()", 3, 10, report );

}

void tests::braced_arguments_choose_overloads ( check& report ) {

	language_runs ( R"(
		struct two { float x, y; }; struct three { float x, y, z; };
		struct made { int kind; made ( const char* ) : kind ( 1 ) { } made ( int, int ) : kind ( 2 ) { } };
		int cross ( two, two ) { return 2; } int cross ( three, three ) { return 3; }
		int take ( const made& one ) { return one.kind; } int take ( const three& ) { return 3; }
		struct nested { two a; two b; int c; };
		int spread ( nested given ) { return static_cast < int > ( given.b.y ) * 10 + given.c; }
		int failed ( ) {
			if ( cross ( { 1, 2, 3 }, { 3, 4, 5 } ) != 3 ) return 1;
			if ( take ( { "x" } ) != 1 || take ( { 1, 2, 3 } ) != 3 ) return 2;
			return spread ( { 1, 2, 3, 4, 5 } ) == 45 && spread ( { { 1, 2 }, { 3, 6 }, 7 } ) == 67 ? 0 : 3;
		}
	)", "[over.ics.list] a braced argument fits a class when its fields or a constructor take the values", report );
	conform_refused ( "struct two { float x, y; };\nstruct three { float x, y, z; };\nvoid f ( two );\nvoid f ( three );\nvoid g ( ) {\n\tf ( { 1, 2 } );\n}\n", "the call to f is ambiguous", 6, 4, report );

}

void tests::overloads_follow_the_ranking_rules ( check& report ) {

	language_runs ( R"(
		struct top { int a; }; struct middle : top { }; struct low : middle { };
		int by ( const top* ) { return 1; } int by ( const middle* ) { return 2; } int by ( const void* ) { return 3; }
		int held ( int& ) { return 1; } int held ( const int& ) { return 2; } int held ( int&& ) { return 3; }
		int wide ( long long ) { return 1; } int wide ( int ) { return 2; } int wide ( double ) { return 3; }
		template < typename t > int kind ( t ) { return 1; } template < typename t > int kind ( t* ) { return 2; } int kind ( char* ) { return 3; }
		struct self { int on ( ) & { return 1; } int on ( ) const & { return 2; } int on ( ) && { return 3; } };
		struct number { int v; }; number operator+ ( number a, number b ) { return { a.v + b.v }; }
		struct target { int v; operator int ( ) const { return v; } };
		namespace far { struct thing { int v; }; int find ( thing t ) { return t.v; } thing operator* ( thing a, int by ) { return { a.v * by }; } }
		const char* const* words ( const char* const* given ) { return given; }
		int failed ( ) {
			low l; middle m; int x = 0; const int y = 0; char letter = 'a'; short s = 0;
			if ( by ( &l ) != 2 || by ( &m ) != 2 || by ( &x ) != 3 ) return 1;
			if ( held ( x ) != 1 || held ( y ) != 2 || held ( 5 ) != 3 ) return 2;
			if ( wide ( letter ) != 2 || wide ( 1.0f ) != 3 || wide ( s ) != 2 ) return 3;
			if ( kind ( x ) != 1 || kind ( &x ) != 2 || kind ( &letter ) != 3 ) return 4;
			self one; const self two { };
			if ( one.on ( ) != 1 || two.on ( ) != 2 || self ( ).on ( ) != 3 ) return 5;
			if ( ( number { 3 } + number { 4 } ).v != 7 || target { 5 } * 2 != 10 ) return 6;
			far::thing t { 6 };
			if ( find ( t * 2 ) != 12 ) return 7;
			char first [ 2 ] = "q"; char* list [ 1 ] = { first };
			return words ( list ) [ 0 ] [ 0 ] == 'q' ? 0 : 8;
		}
	)", "[over.ics.rank] bases by distance, references by what they bind, promotions before conversions, the more special template, and functions found through their arguments' namespaces", report );
	conform_refused ( "void f ( long );\nvoid f ( float );\nvoid g ( ) {\n\tf ( 1 );\n}\n", "the call to f is ambiguous", 4, 4, report );
	conform_refused ( "const char** f ( char** x ) {\n\treturn x;\n}\n", "cannot convert char** to const char**", 2, 9, report );

}

void tests::declarations_keep_their_scope ( check& report ) {

	language_runs ( R"(
		namespace wide {
			extern const int list [ ]; enum class one { A = 3 }; extern const one ones [ 2 ];
			enum flags { LOW = 1, HIGH = LOW << 4, BOTH = LOW | HIGH };
			struct text { int size; text ( int x ) : size ( x ) { } text ( const text& other ); };
			template < typename t > t most ( t a, t b ) { return a < b ? b : a; } float most ( float a, float b );
		}
		const int wide::list [ ] = { 1, 2, 3 };
		const wide::one wide::ones [ 2 ] = { one::A, one::A };
		wide::text::text ( const text& other ) : size ( other.size + 1 ) { }
		int plus ( int x ) { return x + 1; }
		int failed ( ) {
			if ( sizeof ( wide::list ) != 12 || wide::list [ 2 ] != 3 || static_cast < int > ( wide::ones [ 1 ] ) != 3 ) return 1;
			if ( wide::BOTH != 17 ) return 2;
			wide::text a ( 4 ); wide::text b = a;
			if ( b.size != 5 || wide::most < long long > ( 4, ( b.size + 3 ) & ~1ll ) != 8 ) return 3;
			int ( __stdcall* called ) ( int ) = plus;
			const char* pairs [ ] [ 2 ] = { { "a", "b" }, { "c", "d" } };
			int sum = 0;
			for ( const auto& pair : pairs ) sum += pair [ 1 ] [ 0 ];
			return called ( 2 ) == 3 && sum == 'b' + 'd' ? 0 : 4;
		}
	)", "[basic.lookup.unqual] what follows a qualified name is looked up in its scope, arrays take their size from the definition, and enumerators name earlier ones", report );

}

void tests::small_classes_return_as_msvc_returns_them ( check& report ) {

	const char* letters = R"(
		struct plain { int a; int b; }; struct built { int a; built ( int x ) : a ( x ) { } }; struct hidden { int sum ( ) { return a; } private: int a = 3; };
		struct root { }; struct grown : root { int a; }; struct odd { char a [ 3 ]; };
		plain one ( ) { return { 1, 2 }; } built two ( ) { return built ( 5 ); } hidden three ( ) { return hidden ( ); } grown four ( ) { return grown ( ); } odd five ( ) { return odd ( ); }
	)";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		const char* names [ 5 ] = { "one()", "two()", "three()", "four()", "five()" };
		bool windows = program.unit->module.system == os::system_kind::WINDOWS;
		const int32_t hidden [ 5 ] = { 0, windows, windows, windows, windows };

		for ( int32_t i = 0; i < 5; i++ ) {

			int32_t symbol = code::ir_symbol_find_shown ( program.unit->module, names [ i ], stock::length ( names [ i ] ) );

			report.same ( symbol < 0 ? -1 : program.unit->module.functions [ program.unit->module.symbols [ symbol ].function ].parameters.count ( ), hidden [ i ], names [ i ] );

		}

	}

	back_release ( program );

}

void tests::imported_functions_are_called_through_their_slot ( check& report ) {

	int32_t exit_code = 0;

	if ( link_windows ( report ) && conform_program ( "extern \"C\" __declspec ( dllimport ) unsigned long WaitForSingleObject ( void* thing, unsigned long time );\nint main ( ) {\n\tunsigned long ( *also ) ( void*, unsigned long ) = WaitForSingleObject;\n\treturn WaitForSingleObject ( nullptr, 0 ) == 0xFFFFFFFFu && also ( nullptr, 0 ) == 0xFFFFFFFFu ? 7 : 1;\n}\n", exit_code, report ) )
		report.same ( exit_code, 7, "a dllimport function is called, and its address taken, through the import table" );

}

void tests::crowded_loops_keep_their_values ( check& report ) {

	language_runs ( R"(
		char out [ 128 ]; int size = 0;
		void write ( const char* format, ... ) {
			__builtin_va_list list; char text [ 64 ]; int used = 0;
			__builtin_va_start ( list, format );
			for ( const char* at = format; *at; at++ ) {
				if ( *at != '%' ) { text [ used++ ] = *at; continue; }
				at++;
				long long number = *at == 'f' ? static_cast < long long > ( __builtin_va_arg ( list, double ) * 100.0 ) : static_cast < long long > ( __builtin_va_arg ( list, int ) );
				char digits [ 24 ]; int count = 0; bool negative = number < 0;
				number = negative ? -number : number;
				do { digits [ count++ ] = static_cast < char > ( '0' + number % 10 ); number /= 10; } while ( number );
				if ( negative ) text [ used++ ] = '-';
				while ( count ) text [ used++ ] = digits [ --count ];
			}
			for ( int i = 0; i < used; i++ ) out [ size++ ] = text [ i ];
		}
		int failed ( ) {
			write ( "a%d;", 7 );
			write ( "bc%dd%d %d;", 71, 5, 123 );
			write ( "%d %f %d;", 7, 1.25f, -40 );
			const char* wanted = "a7;bc71d5 123;7 125 -40;";
			for ( int i = 0; i < size; i++ ) if ( out [ i ] != wanted [ i ] ) return 1 + i;
			return size == 24 ? 0 : 100;
		}
	)", "values that meet at the start of a block with nothing else in it, more of them than there are registers", report );
	language_runs ( R"(
		int grid ( int* a, int* b, int* c, int* d, long long i, long long j, long long k, long long l, int m, int n, int o, int p, int q, int r ) {
			for ( int turn = 0; turn < 3; turn++ ) {
				a [ i + turn ] += b [ j ] * m + n; b [ j ] += c [ k ] * o + p; c [ k ] += d [ l ] * q + r; d [ l ] += a [ i ] ^ turn;
				i ^= turn & 0; j += turn & 0; k -= turn & 0; l |= turn & 0; m++; n += o; o += p; p += q; q += r; r += m;
			}
			return a [ i ] + b [ j ] * 3 + c [ k ] * 5 + d [ l ] * 7 + m + n + o + p + q + r;
		}
		int failed ( ) {
			int a [ 4 ] = { 1, 1, 1, 1 }; int b [ 1 ] = { 2 }; int c [ 1 ] = { 3 }; int d [ 1 ] = { 4 };
			return grid ( a, b, c, d, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6 ) == 9536 ? 0 : 1;
		}
	)", "a loop that indexes four arrays with every register taken", report );

}

void tests::consteval_calls_need_values_known_while_compiling ( check& report ) {

	const char* const wrong [ ] = { "twice ( r )", "twice ( r + 1 )", "twice ( z )", "twice ( 2 * z - 1 )" };

	language_runs ( R"(
		consteval int twice ( int a ) { return a * 2; }
		struct pair { int a; int b; };
		template < class T > constexpr int through ( T a ) { return twice ( a ); }
		constexpr int maybe ( int a ) { if consteval { return twice ( a ); } else { return a + 1; } }
		constexpr int other ( int a ) { if ! consteval { return a + 2; } else { return twice ( a ); } }
		consteval int inner ( int a ) { return twice ( a ) + twice ( a + 1 ); }

		int failed ( ) {

			constexpr int k = 3;
			const int m = 4;
			int r = 5;

			if ( twice ( k ) != 6 || twice ( m ) != 8 || twice ( sizeof r ) != 8 || twice ( pair { 1, 2 }.b + 1 ) != 6 || twice ( inner ( 2 ) ) != 20 )
				return 1;

			return through ( 2 ) == 4 && maybe ( r ) == 6 && other ( r ) == 7 ? 0 : 2;

		}
	)", "[expr.const] calls with values known while compiling, and those only reached while compiling, stay allowed", report );

	for ( const char* call : wrong ) {

		stock::writer letters;

		letters.add ( "consteval int twice ( int a ) { return a * 2; }\nint f ( int r ) {\n\tint z = 4;\n\treturn " ).add ( call ).add ( ";\n}\n" );
		conform_refused ( letters.get ( ), "twice is consteval, but argument 1 is only known at run time", 4, 15, report );

	}

}

void tests::static_casts_only_do_what_they_may ( check& report ) {

	const char* const wrong [ ] [ 2 ] = {
		{ "static_cast < int > ( p )", "int* into int" },
		{ "static_cast < int* > ( n )", "int into int*" },
		{ "static_cast < float* > ( p )", "int* into float*" },
		{ "static_cast < int* > ( c )", "const int* into int*" },
		{ "static_cast < b* > ( z )", "z* into b*" }
	};

	language_runs ( R"(
		struct a { int x = 1; };
		struct b : a { int y = 2; };
		enum class color { red, green };

		int failed ( ) {

			b one;
			a* up = &one;
			void* any = up;
			long long wide = 7;
			int whole = 3;
			const float& real = static_cast < const float& > ( whole );
			int&& kept = static_cast < int&& > ( wide );

			if ( static_cast < b* > ( up )->y != 2 || static_cast < a* > ( any )->x != 1 || static_cast < const b* > ( up )->y != 2 )
				return 1;

			kept = 9;

			if ( real != 3.0f || wide != 7 || kept != 9 || ( const float& ) whole != 3.0f )
				return 2;

			return static_cast < color > ( 1 ) == color::green && static_cast < bool > ( any ) && static_cast < int* > ( nullptr ) == nullptr && static_cast < int a::* > ( &b::x ) != nullptr ? 0 : 3;

		}
	)", "[expr.static.cast] a cast goes down to a derived class, back from void*, and to a reference through a value of its own", report );

	for ( const auto& one : wrong ) {

		stock::writer letters;

		letters.add ( "struct a { }; struct b : a { }; struct z { };\nvoid f ( int* p, const int* c, int n, z* z ) {\n\t( void ) " ).add ( one [ 0 ] ).add ( ";\n}\n" );
		conform_refused ( letters.get ( ), stock::writer ( ).add ( "static_cast cannot turn " ).add ( one [ 1 ] ).get ( ), 3, 11, report );

	}

}

void tests::conversions_that_tie_are_refused ( check& report ) {

	language_runs ( R"(
		struct base { operator int ( ) const { return 1; } };
		struct hides : base { operator int ( ) const { return 2; } };
		struct exact { operator int ( ) const { return 3; } operator double ( ) const { return 4.5; } };
		struct picks { operator int ( ) { return 5; } operator int ( ) const { return 6; } };

		int failed ( ) {

			hides h;
			exact e;
			picks p;
			const picks q;
			double d = e;
			int i = e;

			return static_cast < double > ( h ) == 2 && d == 4.5 && i == 3 && static_cast < double > ( p ) == 5 && static_cast < double > ( q ) == 6 ? 0 : 1;

		}
	)", "[over.match.best] a better conversion, a hidden one and a const pair do not tie", report );

	conform_refused ( "struct one { operator int ( ) const; operator long ( ) const; };\ndouble f ( one a ) {\n\treturn a;\n}\n", "one has more than one conversion that leads to double", 3, 9, report );

}

void tests::consteval_calls_run_while_compiling ( check& report ) {

	language_runs ( R"(
		void never ( );
		struct zero { template < class t > consteval zero ( t v ) { if ( v != 0 ) never ( ); } }; bool equal ( int a, zero ) { return a == 0; }
		struct point { int x; const char* s; const int* p; }; constexpr int held [ 2 ] = { 4, 5 };
		consteval point make ( int a ) { return { a, "abc" + 1, held + 1 }; }
		consteval const char* tail ( const char* s ) { return s + 2; }
		struct view { const char* s; int n; template < int c > consteval view ( const char ( &t ) [ c ] ) : s ( t ), n ( c - 1 ) { } };
		int length ( view v ) { return v.n; } constexpr int thrice ( int n ) { return n * [ ] ( ) consteval { return 3; } ( ); }
		int failed ( ) {
			point k = make ( 3 ); int n = 2;
			if ( !equal ( 0, 0 ) || equal ( 1, 0 ) || k.x != 3 || k.s [ 0 ] != 'b' || *k.p != 5 ) return 1;
			return tail ( "xyz" ) [ 0 ] == 'z' && length ( "hello" ) == 5 && thrice ( n ) == 6 ? 0 : 2;
		}
	)", "[expr.const] a consteval function or constructor leaves only its value behind, addresses included", report );

	conform_refused ( "void never ( );\nstruct zero { consteval zero ( int v ) { if ( v != 0 ) never ( ); } }; bool same ( int, zero );\nbool f ( ) { return same ( 1, 2 ); }\n", "this call has to be worked out while compiling, but it calls never(), which is not constexpr", 3, 26, report );

}

void tests::constant_evaluation_makes_and_deletes_objects ( check& report ) {

	language_runs ( R"(
		alignas ( 16 ) char heap [ 1024 ]; int used = 0; int live = 0; void* take ( unsigned long long size ) { void* made = heap + used; used += static_cast < int > ( size + 15 ) / 16 * 16; live++; return made; }
		void* operator new ( decltype ( sizeof ( 0 ) ) size ) { return take ( size ); } void* operator new[] ( decltype ( sizeof ( 0 ) ) size ) { return take ( size ); }
		void operator delete ( void* p ) noexcept { live -= p != nullptr; } void operator delete[] ( void* p ) noexcept { live -= p != nullptr; }
		void operator delete ( void* p, decltype ( sizeof ( 0 ) ) ) noexcept { live -= p != nullptr; } void operator delete[] ( void* p, decltype ( sizeof ( 0 ) ) ) noexcept { live -= p != nullptr; }
		struct shape { virtual constexpr ~shape ( ) = default; virtual constexpr int area ( ) const = 0; }; struct box : shape { int w; constexpr box ( int w ) : w ( w ) { } constexpr int area ( ) const override { return w * w; } };
		constexpr int areas ( int first ) { shape* all [ 3 ] { new box ( first ), new box ( 3 ), new box ( 4 ) }; int sum = 0; for ( shape* one : all ) { sum += one->area ( ); delete one; } return sum; }
		struct row { int* data; int count; constexpr row ( int n ) : data ( new int [ n ] ), count ( n ) { for ( int i = 0; i < n; i++ ) data [ i ] = i * i; } constexpr ~row ( ) { delete [ ] data; } constexpr int sum ( ) const { int all = 0; for ( int i = 0; i < count; i++ ) all += data [ i ]; return all; } };
		constexpr int doubled ( int first ) { row* two = new row [ 2 ] { first, 5 }; int sum = two [ 0 ].sum ( ) * 100 + two [ 1 ].sum ( ); delete [ ] two; int* none = nullptr; delete none; return sum; }
		constexpr int where ( ) { if consteval { return 1; } else { return 2; } } constexpr int other ( ) { if ! consteval { return 3; } return 4; }
		int failed ( ) {
			volatile int two = 2;
			static_assert ( areas ( 2 ) == 29 && doubled ( 3 ) == 530 && row ( 4 ).sum ( ) == 14 && where ( ) == 1 && other ( ) == 4 );
			return areas ( two ) == 29 && doubled ( two + 1 ) == 530 && live == 0 && used > 0 && where ( ) == 2 && other ( ) == 3 ? 0 : 1; }
	)", "[expr.const]/5 new, delete, virtual calls and if consteval, the same while compiling and at run time", report );

	const char* cases [ 5 ] [ 2 ] = {
		{ "return * new int ( 3 );", "expected an integer constant; evaluating the call leaves an object from new that nothing deletes" },
		{ "int* p = new int ( 3 ); delete p; return *p;", "expected an integer constant; evaluating the call reads or writes memory after delete" },
		{ "int* p = new int ( 3 ); delete p; delete p; return 1;", "expected an integer constant; evaluating the call deletes the same object twice" },
		{ "int* p = new int [ 2 ] { }; delete p; return 1;", "expected an integer constant; evaluating the call mixes new and delete with new [ ] and delete [ ]" },
		{ "int k = 1; delete &k; return 1;", "expected an integer constant; evaluating the call deletes something that new did not make" }
	};

	for ( const char* const ( &one ) [ 2 ] : cases ) {

		stock::writer letters;

		letters.add ( "constexpr int f ( ) { " ).add ( one [ 0 ] ).add ( " }\nstatic_assert ( f ( ) == 1 );\n" );
		conform_refused ( letters.get ( ), one [ 1 ], 2, 17, report );

	}

}

void tests::constant_arrays_come_from_variable_templates ( check& report ) {

	language_runs ( R"(
		struct row { const char* name; int offset; int count; }; template < class t > extern const row rows [ ]; struct a { }; struct b { };
		template < class t > consteval int total ( ) { int n = 0; for ( const row& one : rows < t > ) n += one.count; return n; }
		consteval row field ( const char* name, int offset ) { return { name, offset, 2 }; }
		template < > inline constexpr row rows < a > [ ] = { { "x", 0, 1 }, field ( "y", 4 ) }; template < > inline constexpr row rows < b > [ ] = { field ( "z", 8 ) };
		template < class t > consteval row whole ( ) { constexpr int n = total < t > ( ); static_assert ( n > 1 ); return { rows < t > [ 0 ].name, n, sizeof ( rows < t > ) / sizeof ( row ) }; }
		template < int n > constexpr int powers [ ] = { n, n * n, n * n * n };
		constinit const row all [ ] = { whole < a > ( ), whole < b > ( ) };
		int failed ( ) {
			static_assert ( powers < 3 > [ 2 ] == 27 && sizeof ( powers < 3 > ) == 12 );
			if ( all [ 0 ].offset != 3 || all [ 0 ].count != 2 || all [ 1 ].offset != 2 || all [ 1 ].count != 1 ) return 1;
			return all [ 0 ].name [ 0 ] == 'x' && all [ 1 ].name [ 0 ] == 'z' ? 0 : 2;
		}
	)", "[temp.expl.spec] constexpr arrays made from variable templates are const, take their length from the initializer and can be read while compiling", report );

}

void tests::constant_locals_are_values ( check& report ) {

	language_runs ( R"(
		template < int number > struct holds { static constexpr int value = number; };
		int read ( const int& given ) { return given; }
		struct pair { int first; float second; };
		int filled ( ) { static constexpr int table [ ] = { 3, 1, 4, 1, 5 }; int sum = 0; for ( int one : table ) sum = sum * 10 + one; return sum + static_cast < int > ( sizeof ( table ) ); }
		int& kept ( ) { static int count = 5; static int& name = count; return name; }
		const int& lasting ( ) { static const int& made = 40 + 2; return made; }
		int failed ( ) {
			constexpr int twelve = 3 * 4;
			const int next = twelve + 1;
			int room [ next ];
			constexpr float half = 0.5f;
			constexpr pair two { 7, half };
			constexpr int odd [ 3 ] = { 1, 3, 5 };
			static_assert ( two.first == 7 && half < 1 && odd [ 2 ] == 5 );
			if ( sizeof ( room ) != 52 || holds < two.first + twelve >::value != 19 ) return 1;
			if ( read ( twelve ) != 12 || &twelve != &twelve || *&next != 13 ) return 2;
			if ( filled ( ) != 31435 ) return 3;
			kept ( ) = 9;
			if ( kept ( ) != 9 || &kept ( ) != &kept ( ) ) return 4;
			return lasting ( ) == 42 && &lasting ( ) == &lasting ( ) ? 0 : 5;
		}
	)", "[expr.const] const and constexpr locals in constant expressions, and static locals that are arrays and references", report );

}

void tests::local_declarations_reach_their_namespace ( check& report ) {

	language_runs ( R"(
		namespace deep { int answer ( ) { int later ( int given ); extern int far; return later ( 2 ) + far; } int later ( int given ) { return given * 20; } int far = 2; }
		int failed ( ) { int deeper ( ); return deep::answer ( ) == 42 && deeper ( ) == 3 ? 0 : 1; }
		int deeper ( ) { return 3; }
	)", "[basic.link] functions and extern variables declared inside a function", report );

}

void tests::switches_take_ranges_and_initializers ( check& report ) {

	language_runs ( R"(
		int chosen ( int given ) {
			switch ( int twice = given * 2; twice ) {
				case -6 ... -2: return 1;
				case 2: return 2;
				case 4 ... 6: return 3;
				default: break;
			}
			if ( const int* at = &given; *at > 5 ) [[likely]] return 4;
			else if ( int more = *at + 1; more == 1 ) return more + 4;
			return 6;
		}
		int letter ( char given ) { switch ( given ) { case '0' ... '9': return given - '0'; case 'a' ... 'f': return given - 'a' + 10; } return -1; }
		int failed ( ) {
			if ( chosen ( -3 ) != 1 || chosen ( -1 ) != 1 || chosen ( -4 ) != 6 || chosen ( 1 ) != 2 || chosen ( 2 ) != 3 || chosen ( 3 ) != 3 ) return 1;
			if ( chosen ( 9 ) != 4 || chosen ( 0 ) != 5 || chosen ( 4 ) != 6 ) return 2;
			return letter ( '7' ) == 7 && letter ( 'c' ) == 12 && letter ( 'g' ) == -1 && letter ( '/' ) == -1 ? 0 : 3;
		}
	)", "[stmt.select] initializers in if and switch, and case ranges", report );

}

void tests::assignments_evaluate_their_right_side_first ( check& report ) {

	language_runs ( R"(
		int order = 0;
		int values [ 4 ];
		int note ( int given ) { order = order * 10 + given; return given; }
		int* table ( ) { note ( 7 ); return values; }
		struct list { int* items; int count; int& operator[] ( int at ) { return items [ at ]; } int grow ( ) { for ( int i = 0; i < count; i++ ) items [ i + 4 ] = items [ i ]; items += 4; return 50; } };
		int failed ( ) {
			values [ note ( 1 ) ] = note ( 2 );
			if ( order != 21 || values [ 1 ] != 2 ) return 1;
			order = 0;
			values [ note ( 1 ) ? note ( 2 ) : note ( 3 ) ] = note ( 4 ) && note ( 5 );
			if ( order != 4512 || values [ 2 ] != 1 ) return 2;
			order = 0;
			table ( ) [ note ( 3 ) ] += note ( 6 );
			if ( order != 673 || values [ 3 ] != 6 ) return 3;
			int at = 0;
			int plain [ 3 ] = { };
			plain [ at ] = at = 2;
			if ( plain [ 2 ] != 2 || plain [ 0 ] != 0 ) return 4;
			order = 0;
			values [ note ( 1 ) && values [ 3 ] ] = values [ 0 ] = note ( 8 ) ? 9 : 5;
			if ( order != 81 || values [ 1 ] != 9 || values [ 0 ] != 9 ) return 5;
			int room [ 8 ] = { 1, 2, 3, 4 };
			list moving { room, 4 };
			moving.items [ 1 ] = moving.grow ( );
			return room [ 5 ] == 50 && room [ 1 ] == 2 ? 0 : 6;
		}
	)", "[expr.ass] the right operand is sequenced before the left, across branches on both sides", report );

}

void tests::braces_keep_every_value ( check& report ) {

	language_runs ( R"(
		enum byte_like : unsigned char { none };
		enum class wide : long long { };
		constexpr int five ( ) { return 5; }
		struct part { char a; float b; unsigned c; double d; };
		int failed ( ) {
			const int seven = 7;
			int three = 3;
			short s = 4;
			wide a { 5 };
			wide b = wide { seven };
			wide c { three };
			byte_like d { 255 };
			char e { five ( ) };
			part f { five ( ), 16777216, seven, 1.5f };
			float g { 0.1 };
			int h { s };
			bool i { 1 };
			if ( static_cast < int > ( a ) != 5 || static_cast < int > ( b ) != 7 || static_cast < int > ( c ) != 3 || d != 255 ) return 1;
			if ( e != 5 || f.a != 5 || f.b != 16777216.0f || f.c != 7 || f.d != 1.5 ) return 2;
			return g == 0.1f && h == 4 && i ? 0 : 3;
		}
	)", "[dcl.init.list] braces take constants that fit, and a value for an enum with a fixed type", report );

}

void tests::braces_refuse_lost_values ( check& report ) {

	conform_refused ( "char a { 300 };\n", "300 does not fit char, so { } refuses it without a cast", 1, 10, report );
	conform_refused ( "unsigned a { -1 };\n", "-1 does not fit unsigned int, so { } refuses it without a cast", 1, 14, report );
	conform_refused ( "float a { 16777217 };\n", "16777217 does not fit float, so { } refuses it without a cast", 1, 11, report );
	conform_refused ( "unsigned char a [ ] = { 1, 256 };\n", "256 does not fit unsigned char, so { } refuses it without a cast", 1, 28, report );
	conform_refused ( "int a = int { 2.0 };\n", "double does not always fit int, so { } refuses it without a cast", 1, 15, report );
	conform_refused ( "struct s { double d; };\ns f ( short x ) { return { x }; }\n", "short does not always fit double, so { } refuses it without a cast", 2, 28, report );
	conform_refused ( "enum e : unsigned char { };\ne x { 256 };\n", "256 does not fit e, so { } refuses it without a cast", 2, 7, report );
	conform_refused ( "enum e : unsigned char { };\ne x = { 1 };\n", "cannot convert int to e without a cast", 2, 3, report );

}

void tests::linkage_blocks_and_attributes_reach_only_their_names ( check& report ) {

	language_runs ( R"(
		template < class t > struct sized { static constexpr int value = sizeof ( t ); static int more ( ) { return value + 1; } };
		template < class t > int next ( t given ) { return given + 1; }
		extern "C" {
			struct held { char a [ sized < int >::value ]; char b [ sized < double >::value ]; static int five ( ) { return 5; } };
			int called ( ) { return next ( 3 ) + next ( short ( 4 ) ) + sized < char >::more ( ) + sized < short >::more ( ); }
		}
		template < class t > struct less { t value; };
		namespace ranks { struct less; struct less { int value = 9; }; }
		namespace [[ deprecated ( "old" ) ]] old { int f ( ) { return 1; } }
		namespace deep::inline newest { int g ( ) { return 2; } }
		template < class t > struct inside { using type = t; };
		template < class t > using plain = typename inside<t>::type;
		template < class t > using twice = typename inside<plain<t>>::type;
		int failed ( ) {
			struct less { int value = 4; };
			twice < int > given = 6;
			if ( sizeof ( held ) != 12 || called ( ) != 14 || held::five ( ) != 5 ) return 1;
			return less ( ).value == 4 && ranks::less ( ).value == 9 && old::f ( ) == 1 && deep::g ( ) == 2 && deep::newest::g ( ) == 2 && given == 6 ? 0 : 2;
		}
	)", "[dcl.link] templates and members keep C++ linkage inside extern \"C\", and a class may reuse an outer template's name", report );

	conform_refused ( "static_assert ( 1 == 2, \"one \"\n\t\"two\" );\n", "static_assert failed: one two", 1, 1, report );

}

void tests::final_and_override_are_checked ( check& report ) {

	language_runs ( R"(
		struct shape { virtual int sides ( ) const { return 0; } virtual int area ( ) { return 1; } };
		struct square final : shape { int sides ( ) const override { return 4; } int area ( ) final { return 9; } };
		template < class t > struct box final { t value; };
		template < class t > struct box < t* > final { t* value; };
		int failed ( ) {
			square made;
			shape& seen = made;
			int final = 2;
			int override = 3;
			return seen.sides ( ) == 4 && seen.area ( ) == 9 && final * override == 6 && box < int > { 7 }.value == 7 && *box < int* > { &final }.value == 2 ? 0 : 1;
		}
	)", "[class.virtual] final and override end a class head or a declarator and are names elsewhere", report );

	conform_refused ( "struct a final { };\nstruct b : a { };\n", "this class is final, so nothing can derive from it", 2, 12, report );
	conform_refused ( "struct a { virtual void f ( ) final; };\nstruct b : a {\n\tvoid f ( );\n};\n", "f is final in a base, so it cannot be overridden", 3, 7, report );
	conform_refused ( "struct a { virtual void f ( ) const; };\nstruct b : a {\n\tvoid f ( ) override;\n};\n", "f is marked override, but no base has a virtual function with this name and type", 3, 7, report );
	conform_refused ( "struct a {\n\tvoid f ( ) final;\n};\n", "f is marked final, but it is not virtual", 2, 7, report );

}

void tests::literal_operators_are_called ( check& report ) {

	language_runs ( R"x(
		typedef decltype ( sizeof ( 0 ) ) size_type;
		constexpr unsigned long long operator"" _k ( unsigned long long v ) { return v * 1024; }
		constexpr long double operator""_half ( long double v ) { return v / 2; }
		constexpr int operator""_size ( const char*, size_type n ) { return int ( n ); }
		constexpr int operator""_size ( const wchar_t*, size_type n ) { return 100 + int ( n ); }
		constexpr int operator""_size ( const char16_t*, size_type n ) { return 200 + int ( n ); }
		constexpr int operator""_code ( char c ) { return c; }
		constexpr int operator""_code ( wchar_t c ) { return 1000 + c; }
		constexpr int operator""_raw ( const char* s ) { int n = 0; while ( s [ n ] ) n++; return n * 10 + ( s [ 0 ] - '0' ); }
		template < char... c > constexpr int operator""_digits ( ) { return ( ( c - '0' ) + ... + 0 ) * 100 + sizeof... ( c ); }
		struct span { const char* at; size_type size; };
		namespace lib { inline namespace literals {
			constexpr span operator""sv ( const char* a, size_type n ) noexcept { return { a, n }; }
			constexpr int operator""ms ( unsigned long long n ) { return int ( n ); }
			constexpr int operator""s ( unsigned long long n ) { return int ( n ) * 1000; }
			constexpr double operator""i ( long double n ) { return double ( n ) + 0.5; }
		} }
		template < class t > constexpr int in_template ( t a ) { using namespace lib; return int ( a + "xyz"sv.size + 5_k ); }
		namespace part { using lib::literals::operator""sv; constexpr int two = int ( "ab"sv.size ); }
		static_assert ( 4_k == 4096 && 0x10_k == 16384 && 1'000_k == 1024000 && 3.0_half == 1.5L && operator""_k ( 2 ) == 2048 );
		static_assert ( "abc" "de"_size == 5 && L"ab"_size == 102 && u"a"_size == 201 && 'a'_code == 97 && L'a'_code == 1097 );
		static_assert ( 123_raw == 31 && 1.5e3_raw == 51 && 0x1F_raw == 40 && 99999999999999999999_raw == 209 && 123_digits == 603 );
		static_assert ( in_template ( 1 ) == 5124 && part::two == 2 && sizeof ( L"a" "bc" ) == 4 * sizeof ( wchar_t ) && sizeof ( "ab"L"c" ) == 4 * sizeof ( wchar_t ) );
		int failed ( ) {
			using namespace lib::literals;
			static_assert ( 5ms + 2s == 2005 && 2.0i == 2.5 );
			return "he\0lo"sv.size == 5 && R"(q")"sv.at [ 1 ] == '"' ? 0 : 1;
		}
	)x", "[lex.ext] a suffix calls its literal operator with the value, the letters or a pack of characters", report );

	conform_refused ( "int x = 5_none;\n", "operator\"\"_none is not declared", 1, 9, report );
	conform_refused ( "int operator\"\"_k ( unsigned long long );\nint x = 99999999999999999999_k;\n", "this number is too large for any integer type", 2, 9, report );
	conform_refused ( "int operator\"\"_k ( unsigned long long );\nint x = \"a\"_k;\n", "no operator\"\"_k takes these arguments: (const char[2], unsigned long long)", 2, 9, report );
	conform_refused ( "int operator\"\"_a ( const char*, unsigned long long );\nint x = \"a\"_a \"b\"_b;\n", "strings with different suffixes cannot be joined", 2, 15, report );
	conform_refused ( "int operator\"x\"_k ( unsigned long long );\n", "a literal operator is named by \"\" and a suffix", 1, 13, report );

}

void tests::characters_have_the_type_of_their_spelling ( check& report ) {

	language_runs ( R"x(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		static_assert ( same < decltype ( 'a' ), char > && same < decltype ( '\x41' ), char > && same < decltype ( '\'' ), char > && same < decltype ( '\\' ), char > );
		static_assert ( same < decltype ( 'ab' ), int > && same < decltype ( '\n1' ), int > && same < decltype ( 'abcd' ), int > && same < decltype ( L'a' ), wchar_t > );
		static_assert ( 'ab' == 0x6162 && '\n1' == 0x0A31 && 'abcd' == 0x61626364 );
		int failed ( ) { return 0; }
	)x", "[lex.ccon] one character is a char and several are an int", report );

}

void tests::operators_and_defaults_take_classes ( check& report ) {

	language_runs ( R"(
		struct in { int v; }; struct inner { in* i; in* operator-> ( ) { return i; } }; struct outer { inner a; inner operator-> ( ) const { return a; } };
		struct maker { in* i; template < class t = in > t* operator-> ( ) const { return i; } };
		struct slot { int* p; const slot& operator= ( int k ) const { *p = k; return *this; } }; struct plain { int v; };
		int sum ( plain a = { }, plain b = { 4 } ) { return a.v * 10 + b.v; } plain made ( ) { return { 3 }; }
		int text ( char* ) { return 1; } int text ( const char* ) { return 2; }
		int failed ( ) {
			in k { 3 }; int n = 0; const slot s { &n };
			inner { &k }->v++; outer { { &k } }->v++; maker { &k }->v++; s = 8;
			return k.v == 6 && n == 8 && ( made ( ) = plain { 9 } ).v == 9 && sum ( ) == 4 && sum ( { 2 } ) == 24 && text ( "a" ) == 2 ? 0 : 1;
		}
	)", "[over.ref] -> is asked again until it gives a pointer; const and temporary classes are assigned by their own operator", report );

	conform_refused ( "struct s { int v; s& operator-> ( ) { return *this; } };\nint f ( s a ) { return a->v; }\n", "-> needs a pointer", 2, 25, report );

}

void tests::enums_may_be_defined_later ( check& report ) {

	language_runs ( R"(
		enum class kind : char; struct holds { kind k; enum side : short; side s; }; enum class kind : char { none, some = 5 }; enum holds::side : short { up = 7, down };
		enum plain { one }; namespace inner { enum plain { one = 3 }; enum plain twice = one; }
		struct base { struct part { int a = 1; }; }; struct next : base { struct part : base::part { int b = 2; }; part own; };
		int failed ( ) {
			holds h { kind::some, { } };
			return sizeof ( h ) == 4 && static_cast < int > ( h.k ) == 5 && holds::down == 8 && holds::side::up == 7 && inner::twice == 3 && one == 0 && next { }.own.a + next { }.own.b == 3 ? 0 : 1;
		}
	)", "[dcl.enum] an enum with a base type is named first and defined later, and a nested name hides the one around it", report );

	conform_refused ( "enum class e : int { a };\nenum class e : int { b };\n", "this enum is defined twice", 2, 12, report );
	conform_refused ( "struct s { };\nenum s::e : int { a };\n", "e is not declared in s", 2, 9, report );
	conform_refused ( "enum class e : int;\nenum class e : char { a };\n", "this enum was declared before with another base type", 2, 12, report );

}

void tests::spellings_of_other_compilers_mean_the_same ( check& report ) {

	language_runs ( R"(
		static __inline int doubled ( int given ) { return given * 2; }
		static __forceinline int tripled ( int given ) { return given * 3; }
		static_assert ( __alignof__ ( double ) == 8 && _Alignof ( short ) == 2 );
		static_assert ( sizeof ( 1i8 ) == 1 && sizeof ( 1ui16 ) == 2 && sizeof ( 1i64 ) == 8 && 0xFFui8 == 255 && 0xFFFFFFFFFFFFFFFFui64 == ~0ull );
		int failed ( ) { int* __restrict none = __nullptr; return none == nullptr && doubled ( 4 ) + tripled ( 5 ) == 23 ? 0 : 1; }
	)", "keywords and number suffixes that system headers spell their own way", report );

}

void tests::packs_are_read_by_index ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false; template < class a > constexpr bool same < a, a > = true;
		struct near { using inner = short; static constexpr int size = 7; }; struct far { using inner = double; static constexpr int size = 9; };
		template < class... T > using last = T...[ sizeof... ( T ) - 1 ]; template < int I, class... T > struct at { using type = T...[ I ]; using inside = typename T...[ I ]::inner; static constexpr int size = T...[ I ]::size; };
		template < int... N > constexpr int second = N...[ 1 ]; template < int I, class... T > constexpr decltype ( auto ) give ( T&&... k ) { return static_cast < T...[ I ]&& > ( k...[ I ] ); }
		template < class... T > int mixed ( T... k ) { return ( ( k * k...[ 0 ] ) + ... ); }
		template < class... T > int beside ( T...[ 0 ] a, T... b ) { return static_cast < int > ( a + ( b + ... ) ); }
		template < class... T > struct from_last : T...[ sizeof... ( T ) - 1 ] { T...[ 0 ] first; from_last ( T...[ 0 ] k ) : T...[ sizeof... ( T ) - 1 ] ( ), first ( k ) { } };
		int failed ( ) {
			static_assert ( same < last < char, int*, far >, far > && same < at < 0, near, far >::inside, short > && at < 1, near, far >::size == 9 && second < 4, 5, 6 > == 5 );
			int x = 3; long y = 4; give < 1 > ( x, y ) = 8; static_assert ( same < decltype ( give < 0 > ( x, 2 ) ), int& > && same < decltype ( give < 1 > ( x, 2 ) ), int&& > );
			from_last < int, near > made ( 6 ); return y == 8 && mixed ( 2, 3, 4 ) == 18 && beside < int, long > ( 1, 2, 3 ) == 6 && made.first == 6 && made.size == 7 ? 0 : 1; }
	)", "[expr.prim.pack.index] and [dcl.type.pack.index] one element of a pack is a value or a type", report );
	conform_refused ( "template < int I, class... T > struct at { using type = T...[ I ]; };\nat < 2, int, char > one;\n", "the pack T has 2 elements, so it has none at 2", 1, 63, report );

}

void tests::auto_copies_a_value ( check& report ) {

	language_runs ( R"(
		int copies = 0; int gone = 0; struct kept { int n; kept ( int k ) : n ( k ) { } kept ( const kept& k ) : n ( k.n ) { copies++; } ~kept ( ) { gone++; } };
		template < class a, class b > constexpr bool same = false; template < class a > constexpr bool same < a, a > = true;
		template < class T > int without ( T& all, const T& value ) { int left = 0; for ( auto& one : all ) left += one != auto ( value ) ? 1 : 0; return left; }
		int by_move ( kept&& k ) { return k.n; } int row [ 3 ] = { 1, 2, 3 }; int twice ( int k ) { return k * 2; }
		int failed ( ) {
			const int fixed = 5; const kept one ( 4 ); static_assert ( same < decltype ( auto ( fixed ) ), int > && same < decltype ( auto { row } ), int* > && same < decltype ( auto ( twice ) ), int ( * ) ( int ) > );
			int seen = by_move ( auto ( one ) ) + by_move ( auto { one } ); if ( seen != 8 || copies != 2 || gone != 2 ) return 1;
			int plain = auto ( kept ( 9 ) ).n; return plain == 9 && copies == 2 && gone == 3 && auto ( row ) [ 1 ] == 2 && auto ( twice ) ( 4 ) == 8 ? 0 : 2; }
	)", "[expr.type.conv]/1 auto ( x ) and auto { x } are a copy of the decayed value", report );
	conform_refused ( "int f ( ) { return auto ( 1, 2 ); }\n", "expected )", 1, 28, report );

}

void tests::deleted_functions_give_their_reason ( check& report ) {

	conform_refused ( "void f ( char ) = delete ( \"give \" \"an int\" );\nvoid g ( ) { f ( 'a' ); }\n", "this function is deleted: give an int", 2, 16, report );
	conform_refused ( "template < class T > struct a { a ( const a& ) = delete ( \"share it\" ); a ( ) { } };\nvoid g ( a < int >& k ) { a < int > two ( k ); }\n", "this function is deleted: share it", 2, 37, report );
	conform_refused ( "void f ( char ) = delete;\nvoid g ( ) { f ( 'a' ); }\n", "this function is deleted", 2, 16, report );

}

void tests::escapes_take_their_digits_in_braces ( check& report ) {

	const char* const wrong [ ] = { "'\\x{}'", "'\\x{41'", "'\\o{18}'", "'\\o101'", "U'\\u{110000}'" };

	language_runs ( R"(
		int failed ( ) {

			const char* text = "\x{41}1\o{102}2\u{e9}";
			const wchar_t* wide = L"\x{0263a}";

			if ( '\x{41}' != 65 || '\o{101}' != 65 || U'\u{1F600}' != 0x1F600 || u'\u{00263A}' != 0x263A || wide [ 0 ] != 0x263A )
				return 1;

			return text [ 0 ] == 'A' && text [ 1 ] == '1' && text [ 2 ] == 'B' && text [ 3 ] == '2' && ( unsigned char ) text [ 4 ] == 0xC3 && ( unsigned char ) text [ 5 ] == 0xA9 && text [ 6 ] == 0 ? 0 : 2;

		}
	)", "[lex.ccon] the braces end the digits, whatever follows", report );

	for ( const char* one : wrong )
		conform_refused ( stock::writer ( ).add ( "int f = " ).add ( one ).add ( ";\n" ).get ( ), "this character cannot be read", 1, 9, report );

}

void tests::ranges_take_an_init_statement ( check& report ) {

	language_runs ( R"(
		struct three { int d [ 3 ]; int* begin ( ) { return d; } int* end ( ) { return d + 3; } };
		struct two { int d [ 2 ]; int* begin ( ) { return d; } int* end ( ) { return d + 2; } };
		struct one { int d [ 1 ]; int* begin ( ) { return d; } int* end ( ) { return d + 1; } };
		struct ends { int* gone; ~ends ( ) { ++*gone; } };

		int failed ( ) {

			int sum = 0;
			int gone = 0;

			for ( int k = 10; int v : three { { 1, 2, 3 } } )
				sum += v * k++;

			for ( ends last { &gone }; int v : two { { 4, 5 } } )
				sum += gone == 0 ? v : 1000;

			for ( sum++; int v : one { { 6 } } )
				sum += v;

			for ( using number = long long; number v : one { { 8 } } )
				sum += v == 8 && sizeof ( v ) == 8 ? 8 : 1000;

			for ( int i = 0; i < 2 ? true : false; i++ )
				sum += 100;

			return sum == 10 + 22 + 36 + 9 + 7 + 8 + 200 && gone == 1 ? 0 : 1;

		}
	)", "[stmt.ranged] the statement runs once before the range, and its names live until the loop ends", report );

}

void tests::static_asserts_say_what_an_object_holds ( check& report ) {

	const char* shared =
		"struct said {\n\tchar letters [ 8 ] = { };\n\tint count = 0;\n"
		"\tconstexpr said ( int number ) { letters [ count++ ] = 'n'; letters [ count++ ] = '='; letters [ count++ ] = '0' + number; }\n"
		"\tconstexpr int size ( ) const { return count; }\n\tconstexpr const char* data ( ) const { return letters; }\n};\n"
		"struct mute { };\nint unknown ( );\nstruct late { int size ( ) const { return unknown ( ); } const char* data ( ) const { return \"\"; } };\n";
	const char* const needs = "the message of static_assert needs a string, or an object whose size ( ) and data ( ) are known while compiling";

	language_runs ( stock::writer ( ).add ( shared ).add ( "static_assert ( true, said ( 1 ) );\nstatic_assert ( 1 < 2, late { } );\nint failed ( ) { return 0; }\n" ).get ( ), "[dcl.pre] a message is worked out only when the assertion fails", report );
	conform_refused ( stock::writer ( ).add ( shared ).add ( "static_assert ( false, said ( 7 ) );\n" ).get ( ), "static_assert failed: n=7", 11, 1, report );
	conform_refused ( stock::writer ( ).add ( shared ).add ( "static_assert ( false, mute { } );\n" ).get ( ), needs, 11, 24, report );
	conform_refused ( stock::writer ( ).add ( shared ).add ( "static_assert ( false, late { } );\n" ).get ( ), needs, 11, 24, report );

}

void tests::conditions_may_bind_names ( check& report ) {

	language_runs ( R"(
		using size = decltype ( sizeof 0 );
		namespace std { template < class T > struct tuple_size; template < size I, class T > struct tuple_element; }

		int order = 0;

		struct pair { int a; int b; explicit operator bool ( ) const { return a > 0; } };
		struct cell { int left; explicit operator bool ( ) const { return left > 0; } };
		struct track { int* gone; ~track ( ) { ++*gone; } };
		struct holder { track t; int v; explicit operator bool ( ) const { return v > 1; } };
		struct parts {
			explicit operator bool ( ) const { order = order * 10 + 1; return true; }
			template < size I > int get ( ) const { order = order * 10 + 2 + ( int ) I; return ( int ) I + 5; }
		};

		template < > struct std::tuple_size < parts > { static const int value = 2; };
		template < size I > struct std::tuple_element < I, parts > { using type = int; };

		int failed ( ) {

			int sum = 0;
			int left = 4;
			int gone = 0;
			pair k { 3, 4 };

			if ( auto [ a, b ] = pair { 1, 2 } )
				sum += a + b;
			else
				sum += 100;

			if ( auto [ a, b ] = pair { 0, 7 } )
				sum += 100;
			else
				sum += b;

			if ( auto& [ a, b ] = k )
				b = 9;

			while ( auto [ n ] = cell { left } ) {

				sum += n;
				left--;

			}

			for ( int i = 3; auto [ n ] = cell { i }; i-- )
				sum += n;

			if ( const auto [ t, v ] = holder { { &gone }, 2 } )
				sum += gone == 0 ? v : 1000;

			if ( auto [ x, y ] = parts ( ) )
				sum += x + y;

			return k.b == 9 && gone == 1 && order == 123 && sum == 3 + 7 + 10 + 6 + 2 + 11 ? 0 : 1;

		}
	)", "[dcl.struct.bind] the whole value is tested, before its parts are read", report );
	conform_refused ( "struct pair { int a; int b; };\nint f ( ) {\n\tif ( auto [ a, b ] = pair { 1, 2 } )\n\t\treturn a;\n\treturn 0;\n}\n", "cannot be used as a condition", 3, 12, report );

}

void tests::words_spell_operators ( check& report ) {

	language_runs ( R"(
		#define SPELL( a ) #a

		struct bits {
			int v;
			bits operator bitand ( const bits& o ) const { return { v & o.v }; }
			bits operator compl ( ) const { return { ~v }; }
		};

		int twice ( int bitand a ) { a = a * 2; return a; }

		int failed ( ) {

			int a = 6;
			int b = 3;
			const char* word = SPELL ( and );

			if ( not ( a and b ) or a not_eq 6 or ( a bitand b ) != 2 or ( a bitor b ) != 7 or ( a xor b ) != 5 or compl a != -7 )
				return 1;

			a and_eq 4;
			b or_eq 8;
			b xor_eq 1;

			return a == 4 && b == 10 && twice ( a ) == 8 && ( bits { 6 } bitand bits { 5 } ).v == 4 && ( ~bits { 0 } ).v == -1 && word [ 0 ] == 'a' && word [ 3 ] == 0 ? 0 : 2;

		}
	)", "[lex.digraph] the words mean the marks, except to the preprocessor's #", report );

}

void tests::alignas_takes_a_pack ( check& report ) {

	language_runs ( R"(
		template < class... T > struct room { alignas ( T... ) alignas ( 2 ) char bytes [ 16 ]; };
		template < int... N > struct alignas ( N... ) wide { char c; };

		static_assert ( alignof ( room < char, double, int > ) == 8 && alignof ( room < > ) == 2 );
		static_assert ( alignof ( wide < 4, 16, 8 > ) == 16 && sizeof ( wide < 4 > ) == 4 );

		int failed ( ) { return 0; }
	)", "[dcl.align] the strictest of the pack counts, and an empty pack asks nothing", report );
	conform_refused ( "template < int... N > struct alignas ( N... ) wide { char c; };\nwide < 4, 3 > one;\n", "an alignment must be a power of two, 8192 at most", 1, 40, report );

}

void tests::overloaded_logical_operators_are_called ( check& report ) {

	language_runs ( R"(
		struct bits { int v; explicit operator bool ( ) const { return v; } bits operator && ( const bits& o ) const { return { v & o.v }; } };
		struct plain { int v; explicit operator bool ( ) const { return v; } };

		int calls = 0;
		int operator && ( plain a, int o ) { return a.v + o; }
		int operator || ( int a, plain o ) { return a * 10 + o.v; }
		int side ( ) { calls++; return 1; }

		int failed ( ) {

			plain none { 0 };
			int n = 0;

			if ( ( bits { 6 } && bits { 5 } && bits { 4 } ).v != 4 || ( none && side ( ) ) != 1 || ( side ( ) || plain { 3 } ) != 13 || calls != 2 )
				return 1;

			if ( ( none && plain { side ( ) } ) || ( n && side ( ) ) || !( 1 || side ( ) ) )
				return 2;

			return calls == 2 ? 0 : 3;

		}
	)", "[over.match.oper] an overload evaluates both sides, the operators of the language only what they need", report );

}

void tests::constant_pointers_are_known_while_compiling ( check& report ) {

	language_runs ( R"(
		constexpr const char* unit ( bool known ) { return known ? "ms" : nullptr; }
		struct pair { int a; int b; };
		template < bool known > int first ( ) {
			constexpr auto text = unit ( known );
			if constexpr ( text == nullptr )
				return -1;
			else
				return text [ 0 ];
		}
		int failed ( ) {
			static constexpr int numbers [ 3 ] = { 1, 2, 3 };
			constexpr const int* second = numbers + 1;
			constexpr int pair::* member = &pair::b;
			constexpr pair both { 4, 5 };
			static_assert ( second != nullptr && *second == 2 && second - numbers == 1 );
			static_assert ( member != nullptr && both.*member == 5 );
			return first < true > ( ) == 'm' && first < false > ( ) == -1 && *second == 2 ? 0 : 1;
		}
	)", "[expr.const] constexpr pointers in functions, to text, elements and members, in conditions while compiling", report );

}

void tests::default_values_start_from_zero ( check& report ) {

	language_runs ( R"(
		struct none { none ( ) = default; none ( const none& ) { } };
		struct cell { int value; int* where; cell ( ) = default; cell ( int given ) : value ( given ), where ( nullptr ) { } };
		struct held { cell inside; int after; held ( ) : inside ( ), after ( 6 ) { } };
		struct marked : none { char letter; marked ( ) : none ( ), letter ( 'm' ) { } };
		struct row { char before; marked middle; char after; };
		int dirty ( ) { volatile int all [ 32 ]; for ( int i = 0; i < 32; i++ ) all [ i ] = -1; return all [ 7 ]; }
		int clean ( ) { cell one = cell ( ); cell two { }; held three; return one.value | two.value | three.inside.value | ( one.where != nullptr ) | ( three.inside.where != nullptr ) | ( three.after != 6 ); }
		int failed ( ) {
			if ( dirty ( ) != -1 || clean ( ) != 0 ) return 1;
			row all = { 'a', marked ( ), 'z' };
			none* part = &all.middle;
			*part = none ( );
			return all.before == 'a' && all.middle.letter == 'm' && all.after == 'z' ? 0 : 2;
		}
	)", "[dcl.init.general] T ( ) and T { } clear an object whose default constructor is defaulted, and an empty base owns none of its bytes", report );

}

void tests::conversion_functions_beside_explicit_constructors ( check& report ) {

	language_runs ( R"(
		struct view {
			const char* from; int count;
			constexpr view ( const char* a, int b ) : from ( a ), count ( b ) { }
			template < class type > requires requires ( type& one ) { one.data ( ); } explicit view ( type&& ) : from ( nullptr ), count ( 99 ) { }
		};
		struct word { char letters [ 8 ]; int count; const char* data ( ) const { return letters; } operator view ( ) const { return view ( letters, count ); } };
		int taken ( view given ) { return given.count; }
		view given_back ( word& one ) { return one; }
		int failed ( ) {
			word one { "abc", 3 };
			view copied = one;
			view direct ( one );
			return copied.count == 3 && copied.from == one.letters && taken ( one ) == 3 && given_back ( one ).count == 3 && direct.count == 99 ? 0 : 1;
		}
	)", "[over.match.copy] = and arguments leave explicit constructors out and use the conversion function; ( ) takes the constructor", report );

}

void tests::generic_lambdas_reach_members_around_them ( check& report ) {

	language_runs ( R"(
		template < int... at > struct places { };
		struct pair {
			int a = 0, b = 4;
			template < int at > constexpr const int& get ( ) const { if constexpr ( at == 0 ) return a; else return b; }
			constexpr bool has ( int wanted ) const {
				const bool found = [ & ] < int... at > ( places < at... > ) { return ( ( get < at > ( ) == wanted ) || ... || false ); } ( places < 0, 1 > { } );
				return found;
			}
		};
		template < class type > struct around {
			type one;
			constexpr int count ( ) const {
				const bool some = [ & ] < int... at > ( places < at... > ) { return ( ( one.template get < at > ( ) == 4 ) || ... || false ); } ( places < 0, 1 > { } );
				const auto next = [ & ] < int... at > ( places < at... > ) { return ( ( some ? at + 1 : 0 ) + ... ); };
				return next ( places < 0, 1 > { } );
			}
		};
		int failed ( ) {
			pair one;
			around < pair > two { };
			return one.has ( 4 ) && !one.has ( 9 ) && two.count ( ) == 3 ? 0 : 1;
		}
	)", "[expr.prim.lambda.capture] a generic lambda captures this for a member template, and a const bool set by one is no constant", report );

}

void tests::packs_expand_inside_packs ( check& report ) {

	language_runs ( R"(
		template < class... all > struct list { static constexpr int count = sizeof... ( all ); };
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		template < class... all > using lists = list < list < all, all... >... >;
		static_assert ( same < lists < int, char >, list < list < int, int, char >, list < char, int, char > > > );
		template < class... all > constexpr int counted = ( list < list < all >... >::count + ... + int ( sizeof ( all ) ) );
		template < class... all > constexpr bool falling = ( int ( sizeof ( all ) ) > ... > 0 );
		static_assert ( counted < int, char > == 7 && falling < int > );
		int add ( ) { return 0; }
		template < class a, class... all > int add ( a one, all... rest ) { return one + add ( rest... ); }
		template < class... all > int nested ( all... given ) { return add ( ( given * add ( given... ) )... ); }
		template < class... all > int through ( all... given ) { return add ( [ & ] ( auto... more ) { return add ( ( more * given )... ) + int ( sizeof ( all ) ); } ( given... )... ); }
		template < class... all > int sizes ( all... ) { int sum = 0; ( [ & ] { sum = sum * 10 + int ( sizeof ( all ) ); } ( ), ... ); return sum; }
		int failed ( ) { return nested ( 1, 2, 3 ) == 36 && through ( 1, 2 ) == 18 && sizes ( 1, 'c', short ( 2 ) ) == 412 ? 0 : 1; }
	)", "[temp.variadic] expansions inside expansions and folds, and a lambda for each element of a pack", report );

}

void tests::operators_of_enums_are_found ( check& report ) {

	language_runs ( R"(
		enum class flag : unsigned { none, one, two, three, four, eight = 8 };
		constexpr flag operator | ( flag a, flag b ) { return static_cast < flag > ( static_cast < unsigned > ( a ) | static_cast < unsigned > ( b ) ); }
		constexpr flag& operator |= ( flag& a, flag b ) { return a = a | b; }
		constexpr flag& operator <<= ( flag& a, int by ) { return a = static_cast < flag > ( static_cast < unsigned > ( a ) << by ); }
		constexpr flag& operator ++ ( flag& a ) { return a = static_cast < flag > ( static_cast < unsigned > ( a ) + 1 ); }
		constexpr flag operator ++ ( flag& a, int ) { flag was = a; ++a; return was; }
		constexpr flag operator ~ ( flag a ) { return static_cast < flag > ( ~static_cast < unsigned > ( a ) & 15u ); }
		constexpr bool operator ! ( flag a ) { return a == flag::none; }
		constexpr int operator * ( flag a ) { return static_cast < int > ( a ) * 100; }
		constexpr int operator - ( flag a ) { return -static_cast < int > ( a ); }
		constexpr int operator , ( flag a, flag b ) { return static_cast < int > ( a | b ) + 1000; }
		struct wide { int value; operator int ( ) const { return value; } };
		struct count { int value; };
		int& operator += ( int& into, count more ) { return into += more.value; }
		struct log { int n; };
		log operator , ( log a, int b ) { return { a.n * 10 + b }; }
		template < class... all > int folded ( all... given ) { return ( log { 0 }, ... , given ).n; }
		int failed ( ) {
			flag f = flag::one;
			f |= flag::two;
			f <<= 1;
			if ( f++ != static_cast < flag > ( 6 ) || ++f != flag::eight || ~f != static_cast < flag > ( 7 ) || !f || *f != 800 || -f != -8 ) return 1;
			if ( ( flag::one, flag::four ) != 1005 || folded ( 1, 2, 3 ) != 123 ) return 2;
			int n = 5;
			n += count { 4 };
			n += wide { 3 };
			return n == 12 ? 0 : 3;
		}
	)", "[over.match.oper] assigning, stepping, unary and comma operators declared for an enum or for a class on the right", report );

}

void tests::lambdas_outside_functions_are_one_each ( check& report ) {

	language_runs ( R"(
		template < class type > int run ( type& call ) { return call ( ); }
		template < class type > int count ( type ) { static int calls = 0; return ++calls; }
		int late ( int a = count ( [ ] { } ) ) { return a; }
		template < class type > int later ( type, int a = count ( [ ] { } ) ) { return a; }
		struct shape {
			int value = 1;
			int field = count ( [ this ] { return value; } );
			int more = [ this ] { return value + 1; } ( );
			shape ( ) { }
			shape ( int v ) : value ( v ) { }
			int own ( int a = [ ] { return 5; } ( ) ) { return a; }
		};
		template < class type > auto sized = [ ] { return static_cast < int > ( sizeof ( type ) ); };
		inline auto two = [ a = [ ] { return 1; }, b = [ ] { return 2; } ] { return a ( ) * 10 + b ( ); };
		int failed ( ) {
			if ( late ( ) != 1 || late ( ) != 2 ) return 1;
			if ( later ( 1 ) != 1 || later ( 1 ) != 2 || later ( 'a' ) != 1 || later ( 2.0 ) != 1 ) return 2;
			shape one;
			shape other ( 7 );
			if ( one.field != 1 || other.field != 2 || one.more != 2 || other.more != 8 || one.own ( ) != 5 ) return 3;
			return run ( sized < char > ) == 1 && run ( sized < double > ) == 8 && run ( two ) == 12 ? 0 : 4;
		}
	)", "[expr.prim.lambda.closure] a lambda in a default argument, a field or a variable has one type for each function, class or variable", report );
	language_runs ( R"(
		template < class type > int number ( type ) { static int calls = 0; return ++calls; }
		template < class call > constexpr auto wrapped ( call given ) { return [ given ] ( ) { return given ( 3 ); }; }
		template < class type > concept fits = requires { { wrapped ( [ ] ( int k ) { return k; } ) ( ) }; };
		template < class type > int go ( type a ) requires requires { wrapped ( [ ] ( int k ) { return k; } ) ( ); } { return number ( [ ] { } ) + a; }
		template < class type > int twice ( type value ) noexcept ( noexcept ( wrapped ( [ ] ( int k ) noexcept { return k + static_cast < int > ( sizeof ( type ) ); } ) ( ) ) ) { return static_cast < int > ( value ) * 2; }
		int failed ( ) {
			if ( !fits < int > || go ( 4 ) != 5 || go ( 5 ) != 7 || go ( 'a' ) != 98 ) return 1;
			return twice ( 4 ) == 8 && twice ( 'a' ) == 194 && !noexcept ( twice ( 1 ) ) ? 0 : 2;
		}
	)", "[expr.prim.lambda] lambdas in noexcept and requires of a function that is being declared", report );

}

void tests::concepts_are_worked_out_once_per_type ( check& report ) {

	stock::writer letters;

	letters.add ( "template < class type > concept step_0 = sizeof ( type ) == 4;\n" );

	for ( int32_t i = 1; i <= 40; i++ )
		letters.add ( "template < class type > concept step_" ).number ( i ).add ( " = step_" ).number ( i - 1 ).add ( " < type > && step_" ).number ( i - 1 ).add ( " < type >;\n" );

	letters.add ( "int failed ( ) {\n\treturn step_40 < int > && !step_40 < char > ? 0 : 1;\n}\n" );
	language_runs ( letters.get ( ), "[temp.names] forty concepts that each ask the one before twice need forty answers, not 2 to the 40", report );

}

void tests::noexcept_is_worked_out_once_per_function ( check& report ) {

	stock::writer letters;

	letters.add ( "int step_0 ( int a ) {\n\treturn a;\n}\n" );

	for ( int32_t i = 1; i <= 40; i++ )
		letters.add ( "int step_" ).number ( i ).add ( " ( int a ) noexcept ( noexcept ( step_" ).number ( i - 1 ).add ( " ( a ) ) || noexcept ( step_" ).number ( i - 1 ).add ( " ( a ) ) ) {\n\treturn a;\n}\n" );

	letters.add ( "int failed ( ) {\n\treturn noexcept ( step_40 ( 1 ) ) ? 1 : 0;\n}\n" );
	language_runs ( letters.get ( ), "[except.spec] forty functions that each ask twice whether the one before throws need forty answers, not 2 to the 40", report );

}

void tests::ranges_that_are_iterators_end_once ( check& report ) {

	language_runs ( LANGUAGE_WALK R"(
		int failed ( ) {
			int sum = 0;
			for ( int one : walk ( 3 ) ) sum = sum * 10 + one;
			if ( sum != 321 ) return 1;
			return lives == 0 ? 0 : 2;
		}
	)", "[stmt.ranged] begin and end get copies of the range, which is destroyed once behind the loop", report );

	language_runs ( LANGUAGE_WALK R"(
		struct shown { part held; operator int ( ) const { return held.id; } };
		struct turn { int at; shown operator* ( ) const { return shown { part ( at ) }; } turn& operator++ ( ) { at++; return *this; } };
		shown operator!= ( turn one, part other ) { return shown { part ( one.at != other.id ) }; }
		struct row { turn begin ( ) const { return turn { 1 }; } part end ( ) const { return part ( 4 ); } };
		int failed ( ) {
			int sum = 0;
			for ( int one : row { } ) { sum = sum * 10 + one; if ( lives != 1 ) return 1; }
			if ( sum != 123 || lives != 0 ) return 2;
			for ( const shown& one : row { } ) { sum += one.held.id; if ( lives != 2 ) return 3; }
			return sum == 129 && lives == 0 ? 0 : 4;
		}
	)", "[class.temporary] what a comparison and an element leave behind ends in the same turn of the loop", report );

}

void tests::defaulted_moves_hold_beside_a_destructor ( check& report ) {

	language_runs ( LANGUAGE_WALK R"(
		int failed ( ) {
			walk first = begin ( walk ( 3 ) );
			if ( copies != 0 || moves != 1 || first.at.id != 3 ) return 1;
			walk second = static_cast < walk&& > ( first );
			if ( copies != 0 || moves != 2 || first.at.id != 0 ) return 2;
			first = static_cast < walk&& > ( second );
			if ( copies != 0 || moves != 3 || first.at.id != 3 || second.at.id != 0 ) return 3;
			second = first;
			return copies == 1 && moves == 3 && first.at.id == 3 && second.at.id == 3 ? 0 : 4;
		}
	)", "[class.copy.ctor] a move written = default moves the members though the class declares its destructor, and a returned parameter is moved", report );

}

void tests::braces_fill_only_open_classes ( check& report ) {

	const char* why = " has no constructor for these values, and its fields cannot be set in braces: it has virtual functions, or bases or fields that are not public";

	conform_refused ( "struct a { int n; virtual int f ( ) { return n; } };\nint g ( ) {\n\ta one { 8 };\n\treturn one.n;\n}\n", stock::writer ( ).add ( "a" ).add ( why ).get ( ), 3, 10, report );
	conform_refused ( "class a { int n; };\nint g ( ) {\n\ta one { 8 };\n\treturn 0;\n}\n", stock::writer ( ).add ( "a" ).add ( why ).get ( ), 3, 10, report );
	conform_refused ( "struct b { int n; };\nstruct a : private b { int m; };\nint g ( ) {\n\ta one = { 8, 9 };\n\treturn one.m;\n}\n", stock::writer ( ).add ( "a" ).add ( why ).get ( ), 4, 12, report );

	language_runs ( R"(
		struct seen { int n = 4; virtual int f ( ) { return n; } };
		class shut { int n = 5; public: int f ( ) const { return n; } };
		struct more : seen { };
		struct holds { shut one; seen two; int after; };
		struct gives { operator shut ( ) const { return shut ( ); } };
		int failed ( ) {
			seen a { };
			seen b { a };
			more c { };
			seen d { c };
			shut e { shut { } };
			gives from;
			holds all { e, b, 7 };
			shut g { from };
			return a.f ( ) + b.f ( ) + d.f ( ) + e.f ( ) + all.one.f ( ) + all.two.f ( ) + all.after + g.f ( ) == 38 ? 0 : 1;
		}
	)", "[dcl.init.aggr] a class that is no aggregate can still be cleared and copied in braces", report );

}

void tests::names_are_declared_once_in_a_block ( check& report ) {

	conform_refused ( "int f ( ) {\n\tint a = 1;\n\tint a = 2;\n\treturn a;\n}\n", "a is declared twice in this block", 3, 6, report );
	conform_refused ( "int f ( int a ) {\n\tint a = 2;\n\treturn a;\n}\n", "a is declared twice in this block", 2, 6, report );
	conform_refused ( "int f ( ) {\n\tint a = 1;\n\tstatic int a = 2;\n\treturn a;\n}\n", "a is declared twice in this block", 3, 13, report );
	conform_refused ( "int f ( ) {\n\tint a = 1;\n\tint& a = a;\n\treturn a;\n}\n", "a is declared twice in this block", 3, 7, report );
	conform_refused ( "int f ( ) {\n\tint a = 1;\n\ttypedef int a;\n\treturn 0;\n}\n", "a is declared twice in this block", 3, 14, report );
	conform_refused ( "template < class type > int f ( type n ) {\n\ttype a = n;\n\tint a = 2;\n\treturn a;\n}\nint g ( ) { return f ( 1 ); }\n", "a is declared twice in this block", 3, 6, report );

	language_runs ( R"(
		struct box { int held; };
		int around ( int n ) { { int n = 5; if ( n != 5 ) return 1; } return n; }
		template < class type > int twice ( type n ) { constexpr int size = sizeof ( type ); type row [ size ] = { n }; return row [ 0 ] + size; }
		int failed ( ) {
			struct box { int held; int more; };
			box box { 1, 2 };
			typedef int whole;
			typedef int whole;
			int n = 3;
			auto shadows = [ n ] ( ) { int n = 4; return n; };
			auto takes = [ ] ( int m ) { { int m = 6; return m; } };
			for ( int i = 0; i < 1; i++ ) { int i = 7; n += i; }
			switch ( n ) { case 10: { int k = 1; n += k; } break; default: { int k = 2; n += k; } }
			extern int around ( int );
			whole sum = box.held + box.more + shadows ( ) + takes ( 0 ) + around ( 8 );
			return sum == 21 && n == 11 && twice ( 2 ) == 6 && twice ( 'a' ) == 'a' + 1 ? 0 : 1;
		}
	)", "[basic.scope.block] inner blocks, captures, tags and a repeated typedef may use a name again", report );

}

void tests::copies_are_worked_out_once_per_class ( check& report ) {

	stock::writer letters;

	letters.add ( "struct step_0 {\n\tint value;\n};\n" );

	for ( int32_t i = 1; i <= 40; i++ )
		letters.add ( "struct step_" ).number ( i ).add ( " : step_" ).number ( i - 1 ).add ( " { };\n" );

	letters.add ( "int failed ( ) {\n\treturn __is_constructible ( step_40, step_40&& ) && __is_trivially_constructible ( step_40, step_40&& ) ? 0 : 1;\n}\n" );
	language_runs ( letters.get ( ), "[class.copy.ctor] whether a class forty bases deep can be moved is worked out once for each base", report );

}

void tests::language_tests ( suite& into ) {

	into.add ( "packs_are_read_by_index", packs_are_read_by_index );
	into.add ( "auto_copies_a_value", auto_copies_a_value );
	into.add ( "deleted_functions_give_their_reason", deleted_functions_give_their_reason );
	into.add ( "templates_defined_after_their_declaration", templates_defined_after_their_declaration );
	into.add ( "atomics_and_built_in_functions_give_known_values", atomics_and_built_in_functions_give_known_values );
	into.add ( "references_live_in_fields_and_globals", references_live_in_fields_and_globals );
	into.add ( "temporaries_are_built_and_destroyed_once", temporaries_are_built_and_destroyed_once );
	into.add ( "temporaries_end_with_their_full_expression", temporaries_end_with_their_full_expression );
	into.add ( "returned_locals_are_built_in_place", returned_locals_are_built_in_place );
	into.add ( "variadic_functions_read_their_arguments", variadic_functions_read_their_arguments );
	into.add ( "globals_are_filled_by_constexpr_functions", globals_are_filled_by_constexpr_functions );
	into.add ( "lambdas_copy_what_they_capture", lambdas_copy_what_they_capture );
	into.add ( "lambdas_become_function_pointers", lambdas_become_function_pointers );
	into.add ( "function_names_stand_for_pointers", function_names_stand_for_pointers );
	into.add ( "braced_arguments_choose_overloads", braced_arguments_choose_overloads );
	into.add ( "overloads_follow_the_ranking_rules", overloads_follow_the_ranking_rules );
	into.add ( "declarations_keep_their_scope", declarations_keep_their_scope );
	into.add ( "small_classes_return_as_msvc_returns_them", small_classes_return_as_msvc_returns_them );
	into.add ( "imported_functions_are_called_through_their_slot", imported_functions_are_called_through_their_slot );
	into.add ( "crowded_loops_keep_their_values", crowded_loops_keep_their_values );
	into.add ( "consteval_calls_run_while_compiling", consteval_calls_run_while_compiling );
	into.add ( "consteval_calls_need_values_known_while_compiling", consteval_calls_need_values_known_while_compiling );
	into.add ( "static_casts_only_do_what_they_may", static_casts_only_do_what_they_may );
	into.add ( "conversions_that_tie_are_refused", conversions_that_tie_are_refused );
	into.add ( "constant_evaluation_makes_and_deletes_objects", constant_evaluation_makes_and_deletes_objects );
	into.add ( "constant_arrays_come_from_variable_templates", constant_arrays_come_from_variable_templates );
	into.add ( "constant_locals_are_values", constant_locals_are_values );
	into.add ( "local_declarations_reach_their_namespace", local_declarations_reach_their_namespace );
	into.add ( "switches_take_ranges_and_initializers", switches_take_ranges_and_initializers );
	into.add ( "assignments_evaluate_their_right_side_first", assignments_evaluate_their_right_side_first );
	into.add ( "braces_keep_every_value", braces_keep_every_value );
	into.add ( "braces_refuse_lost_values", braces_refuse_lost_values );
	into.add ( "linkage_blocks_and_attributes_reach_only_their_names", linkage_blocks_and_attributes_reach_only_their_names );
	into.add ( "final_and_override_are_checked", final_and_override_are_checked );
	into.add ( "literal_operators_are_called", literal_operators_are_called );
	into.add ( "characters_have_the_type_of_their_spelling", characters_have_the_type_of_their_spelling );
	into.add ( "operators_and_defaults_take_classes", operators_and_defaults_take_classes );
	into.add ( "enums_may_be_defined_later", enums_may_be_defined_later );
	into.add ( "spellings_of_other_compilers_mean_the_same", spellings_of_other_compilers_mean_the_same );
	into.add ( "escapes_take_their_digits_in_braces", escapes_take_their_digits_in_braces );
	into.add ( "ranges_take_an_init_statement", ranges_take_an_init_statement );
	into.add ( "static_asserts_say_what_an_object_holds", static_asserts_say_what_an_object_holds );
	into.add ( "conditions_may_bind_names", conditions_may_bind_names );
	into.add ( "words_spell_operators", words_spell_operators );
	into.add ( "alignas_takes_a_pack", alignas_takes_a_pack );
	into.add ( "overloaded_logical_operators_are_called", overloaded_logical_operators_are_called );
	into.add ( "constant_pointers_are_known_while_compiling", constant_pointers_are_known_while_compiling );
	into.add ( "default_values_start_from_zero", default_values_start_from_zero );
	into.add ( "conversion_functions_beside_explicit_constructors", conversion_functions_beside_explicit_constructors );
	into.add ( "generic_lambdas_reach_members_around_them", generic_lambdas_reach_members_around_them );
	into.add ( "packs_expand_inside_packs", packs_expand_inside_packs );
	into.add ( "operators_of_enums_are_found", operators_of_enums_are_found );
	into.add ( "lambdas_outside_functions_are_one_each", lambdas_outside_functions_are_one_each );
	into.add ( "concepts_are_worked_out_once_per_type", concepts_are_worked_out_once_per_type );
	into.add ( "noexcept_is_worked_out_once_per_function", noexcept_is_worked_out_once_per_function );
	into.add ( "ranges_that_are_iterators_end_once", ranges_that_are_iterators_end_once );
	into.add ( "defaulted_moves_hold_beside_a_destructor", defaulted_moves_hold_beside_a_destructor );
	into.add ( "braces_fill_only_open_classes", braces_fill_only_open_classes );
	into.add ( "names_are_declared_once_in_a_block", names_are_declared_once_in_a_block );
	into.add ( "copies_are_worked_out_once_per_class", copies_are_worked_out_once_per_class );

}