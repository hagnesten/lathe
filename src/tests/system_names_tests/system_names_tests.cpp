#include "tests/system_names_tests/system_names_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "code/compile/units/units.h"

bool tests::system_names_compile ( const char* letters, code::coff_object& out, check& report ) {

	code::unit_settings settings;
	code::problems problems;

	settings.system = os::system_kind::LINUX;
	settings.optimize = false;

	return report.expect ( code::units_compile_text ( "names.cpp", letters, stock::length ( letters ), settings, out, problems ), link_problems_text ( problems ).get ( ) );

}

void tests::system_names_compare ( const char* letters, const char* names, check& report ) {

	code::coff_object made;
	stock::writer missing;
	const char* at = names;

	if ( !system_names_compile ( letters, made, report ) )
		return;

	while ( *at != 0 ) {

		const char* from = at;

		while ( *at > ' ' )
			at++;

		stock::text wanted ( from, static_cast < int32_t > ( at - from ) );
		bool found = wanted.empty ( );

		for ( int32_t i = 0; i < made.symbols.count ( ) && !found; i++ )
			found = made.symbols [ i ].name == wanted;

		if ( !found )
			missing.add ( wanted ).letter ( ' ' );

		if ( *at != 0 )
			at++;

	}

	report.expect ( missing.empty ( ), missing.get ( ) );

}

void tests::system_names_of_types_and_members ( check& report ) {

	const char* letters = R"(
		namespace n { struct a { int x; void m ( ) const; a ( ); a ( int ); ~a ( ); static int s; operator int ( ); a& operator= ( const a& ); struct in { void deep ( a, in* ); }; }; enum e { one, two }; enum class f : char { p, q }; }
		void n::a::m ( ) const { } n::a::a ( ) { } n::a::a ( int ) { } n::a::~a ( ) { } int n::a::s = 3; n::a::operator int ( ) { return 1; } n::a& n::a::operator= ( const a& ) { return *this; }
		void n::a::in::deep ( a, in* ) { }
		void f1 ( int, unsigned, char, signed char, unsigned char, short, long, unsigned long, long long, float, double, long double, bool, wchar_t, char16_t, char32_t, decltype ( nullptr ), ... ) { }
		void f2 ( const char* const*, volatile int&, int&&, n::e, n::f, const n::a&, n::a*, n::a** ) { }
		void f3 ( int ( *a ) ( int, int ), int ( &b ) [ 4 ], const int ( *c ) [ 3 ], void ( n::a::*d ) ( ) const, int n::a::*e, void ( n::a::*g ) ( ) const ) { }
		void f4 ( void ( *a ) ( ) noexcept, int ( *b ) ( const n::a&, const n::a& ), n::a ( *c ) ( n::a ) ) { }
		int g = 1; namespace n { int h = 2; inline namespace v1 { int k = 2; void in_v ( a ) { } } namespace { int hidden = 3; } int use ( ) { return hidden; } }
		struct ops { ops operator+ ( ops ); ops operator+ ( ); ops operator- ( ops ); ops operator- ( ); bool operator== ( ops ) const; ops& operator++ ( ); ops operator++ ( int ); int operator[] ( int ); int operator( ) ( int, int ); ops* operator-> ( ); ops& operator* ( ); ops* operator& ( ); void* operator new ( unsigned long ); void operator delete ( void* ); void r ( ) &; void r ( ) &&; void r2 ( ) const &; void v ( ) volatile; void cv ( ) const volatile; };
		ops ops::operator+ ( ops a ) { return a; } ops ops::operator+ ( ) { return *this; } ops ops::operator- ( ops a ) { return a; } ops ops::operator- ( ) { return *this; } bool ops::operator== ( ops ) const { return true; } ops& ops::operator++ ( ) { return *this; } ops ops::operator++ ( int ) { return *this; } int ops::operator[] ( int ) { return 1; } int ops::operator( ) ( int, int ) { return 1; } ops* ops::operator-> ( ) { return this; } ops& ops::operator* ( ) { return *this; } ops* ops::operator& ( ) { return this; } void* ops::operator new ( unsigned long ) { return nullptr; } void ops::operator delete ( void* ) { } void ops::r ( ) & { } void ops::r ( ) && { } void ops::r2 ( ) const & { } void ops::v ( ) volatile { } void ops::cv ( ) const volatile { }
		ops operator- ( ops a, ops ) { return a; } ops operator~ ( ops a ) { return a; } int operator""_km ( unsigned long long v ) { return ( int ) v; } bool operator< ( ops, ops ) { return true; }
		template < class T, int N = 3 > struct box { T one [ N ]; void put ( T, box&, const box* ) { } template < class U > void more ( U, T ) { } static T kept; struct deep { void go ( T ) { } }; };
		template < class T, int N > T box < T, N >::kept = { };
		template < class T > T id ( T a ) { return a; } template < class T, class U > void two_of ( T*, const U&, T, U ) { } template < class T > void boxed ( box < T >& ) { } template < class T, int N > void sized ( T ( & ) [ N ], box < T, N > ) { }
		template < class... A > void many ( A... ) { } template < class... A > void many_refs ( A&&... ) { } template < bool B, long L, unsigned U, char C, n::e E, n::f F, int* P, int ( &R ) ( int ) > void values ( ) { }
		template < template < class, int > class W, class T > void wrapped ( W < T, 2 > ) { } template < class... T > struct list { void see ( ) { } }; template < class... T > void listed ( list < T... > ) { } template < class R, class... A > void called ( R ( * ) ( A... ) ) { }
		template < class T > int per = sizeof ( T ); template < auto V > struct any { void go ( ) { } };
		int fn ( int a ) { return a; } int arr [ 4 ];
		namespace n { template < class T > void inner ( T, a ) { } template < class T > struct holder { template < class U > struct reb { void go ( U, T ) { } }; void a_b ( holder ) { } }; }
		inline int counter ( ) { static int c = 0; { static int c = 5; c++; } struct loc { int go ( ) { static int z = 1; return z++; } } l; { struct loc { int go ( ) { return 2; } } l2; l.go ( ); return l2.go ( ) + c++; } }
		inline int lam ( ) { auto a = [ ] ( int x ) { return x; }; auto b = [ ] ( int x ) { return x + 1; }; auto c = [ ] ( char x ) { return x + 1; }; auto d = [ ] ( auto x ) { return x; }; return a ( 1 ) + b ( 1 ) + c ( 2 ) + d ( 3 ); }
		void all ( ) { box < int > b; b.put ( 1, b, &b ); b.more ( 'c', 1 ); b.more ( &b, 1 ); box < int >::deep ( ).go ( 1 ); box < n::a* , 7 >::kept = nullptr; id ( 1 ); id ( &b ); id ( n::one ); int i = 0; two_of ( &i, b, 1, b ); boxed ( b ); int z [ 5 ]; sized ( z, box < int, 5 > ( ) );
			many ( ); many ( 1, 'c', &b ); many_refs ( i, 2 ); values < true, -4, 7u, 'x', n::two, n::f::q, &g, fn > ( ); wrapped ( box < int, 2 > ( ) ); list < int, char, n::a > ( ).see ( ); listed ( list < int, char > ( ) ); called ( fn ); per < int > ++; per < n::a > ++; any < 5 > ( ).go ( ); any < &g > ( ).go ( ); any < &n::a::x > ( ).go ( ); any < &n::a::m > ( ).go ( ); any < fn > ( ).go ( ); any < &arr [ 2 ] > ( ).go ( );
			n::inner ( 1, n::a ( ) ); n::inner ( n::a ( ), n::a ( ) ); n::holder < int >::reb < char > ( ).go ( 'a', 1 ); n::holder < n::holder < int > > h; h.a_b ( h ); counter ( ); lam ( ); }
		extern "C" void plain ( ) { } namespace n { extern "C" int cvar; int cvar = 1; }
	)";
	const char* names = R"(
		_Z2f1ijcahslmxfdebwDsDiDnz _Z2f2PKPKcRViOiN1n1eENS6_1fERKNS6_1aEPS9_PSC_ _Z2f3PFiiiERA4_iPA3_KiMN1n1aEKFvvEMS7_iS9_ _Z2f4PDoFvvEPFiRKN1n1aES4_EPFS2_S2_E _Z2fni _Z2idIN1n1eEET_S2_
		_Z2idIP3boxIiLi3EEET_S3_ _Z2idIiET_S0_ _Z3allv _Z3lamv _Z3perIN1n1aEE _Z3perIiE _Z4manyIJEEvDpT_ _Z4manyIJicP3boxIiLi3EEEEvDpT_ _Z5boxedIiEvR3boxIT_Li3EE _Z5sizedIiLi5EEvRAT0__T_3boxIS0_XT0_EE
		_Z6calledIiJiEEvPFT_DpT0_E _Z6listedIJicEEv4listIJDpT_EE _Z6two_ofIi3boxIiLi3EEEvPT_RKT0_S2_S4_ _Z6valuesILb1ELln4ELj7ELc120ELN1n1eE1ELNS0_1fE1EXadL_Z1gEEL_Z2fniEEvv _Z7counterv
		_Z7wrappedI3boxiEvT_IT0_Li2EE _Z9many_refsIJRiiEEvDpOT_ _ZN1n1a1sE _ZN1n1a2in4deepES0_PS1_ _ZN1n1aC1Ei _ZN1n1aC1Ev _ZN1n1aC2Ei _ZN1n1aC2Ev _ZN1n1aD1Ev _ZN1n1aD2Ev _ZN1n1aaSERKS0_ _ZN1n1acviEv _ZN1n1hE
		_ZN1n2v11kE _ZN1n2v14in_vENS_1aE _ZN1n3useEv _ZN1n5innerINS_1aEEEvT_S1_ _ZN1n5innerIiEEvT_NS_1aE _ZN1n6holderINS0_IiEEE3a_bES2_ _ZN1n6holderIiE3rebIcE2goEci _ZN3anyILi5EE2goEv _ZN3anyIXadL_Z1gEEE2goEv
		_ZN3anyIXadL_Z2fniEEE2goEv _ZN3anyIXadL_ZN1n1a1xEEEE2goEv _ZN3anyIXadL_ZNK1n1a1mEvEEE2goEv _ZN3anyIXadsoiL_Z3arrE8EEE2goEv _ZN3boxIPN1n1aELi7EE4keptE _ZN3boxIiLi3EE3putEiRS0_PKS0_
		_ZN3boxIiLi3EE4deep2goEi _ZN3boxIiLi3EE4moreIPS0_EEvT_i _ZN3boxIiLi3EE4moreIcEEvT_i _ZN3opsadEv _ZN3opsclEii _ZN3opsdeEv _ZN3opsdlEPv _ZN3opsixEi _ZN3opsmiES_ _ZN3opsngEv _ZN3opsnwEm _ZN3opsplES_
		_ZN3opsppEi _ZN3opsppEv _ZN3opspsEv _ZN3opsptEv _ZN4listIJicN1n1aEEE3seeEv _ZNK1n1a1mEv _ZNK3opseqES_ _ZNKR3ops2r2Ev _ZNO3ops1rEv _ZNR3ops1rEv _ZNV3ops1vEv _ZNVK3ops2cvEv _ZZ3lamvENKUlT_E_clIiEEDaS_
		_ZZ3lamvENKUlcE_clEc _ZZ3lamvENKUliE0_clEi _ZZ3lamvENKUliE_clEi _ZZ7countervE1c _ZZ7countervE1c_0 _ZZ7countervEN3loc2goE_0v _ZZ7countervEN3loc2goEv _ZZZ7countervEN3loc2goEvE1z _Zco3ops _Zli3_kmy
		_Zlt3opsS_ _Zmi3opsS_ arr cvar g plain
	)";

	system_names_compare ( letters, names, report );

}

void tests::system_names_of_templates_and_literals ( check& report ) {

	const char* letters = R"(
		using size_t = decltype ( sizeof 0 );
		namespace std { template < class T > struct allocator { T* p; }; template < class T > struct char_traits { }; template < class C, class T = char_traits < C >, class A = allocator < C > > struct basic_string { C* q; basic_string ( ); ~basic_string ( ); int size ( ) const; }; using string = basic_string < char >; }
		template < class R, class ... A > struct holder { R ( *f ) ( A ... ); R operator ( ) ( A ... a ) const { return f ( a ... ); } };
		template < class ... T > int count ( T* ... ) { return sizeof ... ( T ); }
		template < class ... T > int count2 ( void ( * ... f ) ( T ), holder < int, T ... > h ) { return sizeof ... ( T ); }
		template < class R, class ... A > R run ( R ( &f ) ( A ... ), const A& ... a ) { return f ( a ... ); }
		template < class C, class R, class ... A > R on ( const C& c, R ( C::*m ) ( A ... ) const, A ... a ) { return ( c.*m ) ( a ... ); }
		template < int N, class T > T grab ( T ( &a ) [ N ] ) { return a [ N - 1 ]; }
		template < template < class > class H, class T > int wrap ( H < T > ) { return 1; }
		template < class T > struct outer { template < class U > struct inner { U u; T t; int get ( U ) const & { return 1; } static int s; }; enum kind { one, two }; kind k ( ) { return two; } explicit operator bool ( ) const { return true; } template < class V > operator V* ( ) { return nullptr; } };
		template < class T > template < class U > int outer < T >::inner < U >::s = 4;
		struct multi { int operator [ ] ( int a ) { return a; } int operator ( ) ( int ) { return 2; } multi& operator ++ ( ) { return *this; } multi operator ++ ( int ) { return *this; } int operator <=> ( const multi& ) const { return 0; } void* operator new ( size_t n ); void operator delete ( void* ); int f ( ) volatile && { return 3; } };
		inline void* multi::operator new ( size_t n ) { static char b [ 64 ]; return b; }
		inline void multi::operator delete ( void* ) { }
		long double operator "" _km ( long double v ) { return v; }
		inline namespace v1 { int inlined ( std::string& s, std::allocator < int >, const std::string* p, std::string r ) { return s.size ( ) + p->size ( ) + r.size ( ); } }
		namespace { int hidden ( ) { return 4; } }
		int text ( char16_t, char32_t, char8_t, wchar_t, bool, unsigned char, signed char, __int128, long long, decltype ( nullptr ), ... ) { return hidden ( ); }
		int fn ( int ( *a ) [ 3 ], const volatile int* const* b, int multi::* c, int ( multi::*d ) ( int ), void ( *e ) ( ) noexcept, int&& g ) { return 0; }
		auto lam = [ ] ( int a, auto b ) { return a + b; };
		inline int locals ( ) { static int kept = 5; struct loc { int q ( ) { static int deep = 6; return deep++; } }; struct loc2 { int q ( ) { return 1; } }; auto l = [ ] ( int v ) { return v; }; auto m = [ ] ( int v ) { return v + 1; }; loc x; loc2 y; return x.q ( ) + y.q ( ) + l ( 1 ) + m ( 2 ) + kept++; }
		enum class color : short { red }; template < color C, auto V, bool B, char D > int vals ( ) { return 1; }
		int target; template < int* P, int ( *F ) ( ), int multi::* M > int points ( ) { return 1; } int tf ( ) { return 0; }
		int add ( int a, char b ) { return a + b; }
		template < class T > concept small = sizeof ( T ) < 5;
		template < small T > int constrained ( T ) { return 1; }
		template < class T > requires small < T > int constrained2 ( T ) { return 1; }
		template < class T > inline T pi = T ( 3 );
		multi gm; int sink;
		int main ( ) {
			int arr [ 3 ] = { }; holder < int, int, char > h { add }; sink = h ( 1, 'a' ) + count ( &arr [ 0 ], &gm ) + run ( add, 1, 'b' ) + grab ( arr );
			const holder < int, int > hh { nullptr }; sink += count2 < int > ( ( void ( * ) ( int ) ) nullptr, hh ) + on ( hh, &holder < int, int >::operator ( ), 3 ) + wrap ( std::allocator < char > { } );
			outer < int >::inner < char > oi { }; sink += oi.get ( 'a' ) + oi.s; outer < long > ol; sink += ol.k ( ) + ( bool ) ol; int* ip = ol; 
			sink += gm [ 1 ] + gm ( 2 ) + ( gm <=> gm ); ++gm; gm++; delete new multi; sink += ( ( multi&& ) gm ).f ( ); sink += lam ( 1, 2 ) + lam ( 1, 'c' ) + locals ( );
			sink += vals < color::red, 7u, true, 'x' > ( ) + vals < color::red, -3L, false, 'y' > ( ) + points < &target, tf, nullptr > ( ); sink += constrained ( 1 ) + constrained2 ( 'a' ) + pi < int > + ( int ) pi < double >;
			std::string st; inlined ( st, { }, &st, st );
		}
	)";
	const char* names = R"(
		_Z11constrainedITk5smalliEiT_ _Z2fnPA3_iPKPVKiM5multiiMS5_FiiEPDoFvvEOi _Z2onI6holderIiJiEEiJiEET0_RKT_MS3_KFS2_DpT1_ES7_ _Z2piIdE _Z2piIiE _Z2tfv _Z3addic _Z3runIiJicEET_RFS0_DpT0_EDpRKS1_
		_Z4grabILi3EiET0_RAT__S0_ _Z4textDsDiDuwbhanxDnz _Z4valsIL5color0ETnDaLj7ELb1ELc120EEiv _Z4valsIL5color0ETnDaLln3ELb0ELc121EEiv _Z4wrapISacEiT_IT0_E _Z5countIJi5multiEEiDpPT_
		_Z6count2IJiEEiDpPFvT_E6holderIiJDpS0_EE _Z6localsv _Z6pointsIXadL_Z6targetEEXadL_Z2tfvEELM5multii0EEiv _ZN2v17inlinedERSsSaIiEPKSsSs _ZN5multiclEi _ZN5multidlEPv _ZN5multiixEi _ZN5multinwEm
		_ZN5multippEi _ZN5multippEv _ZN5outerIiE5innerIcE1sE _ZN5outerIlE1kEv _ZN5outerIlEcvPT_IiEEv _ZNK5multissERKS_ _ZNK5outerIlEcvbEv _ZNK6holderIiJiEEclEi _ZNK6holderIiJicEEclEic
		_ZNKR5outerIiE5innerIcE3getEc _ZNKSs4sizeEv _ZNSsC1Ev _ZNSsD1Ev _ZNVO5multi1fEv _ZZ6localsvE4kept _ZZ6localsvEN3loc1qEv _ZZ6localsvEN4loc21qEv _ZZ6localsvENKUliE0_clEi _ZZ6localsvENKUliE_clEi
		_ZZN5multinwEmE1b _ZZZ6localsvEN3loc1qEvE4deep _Zli3_kme
	)";

	system_names_compare ( letters, names, report );

}

void tests::system_names_keep_constraints_apart ( check& report ) {

	const char* letters = R"(
		template < class T > int size_of ( T ) requires ( sizeof ( T ) == 1 ) { return 1; }
		template < class T > int size_of ( T ) requires ( sizeof ( T ) > 1 ) { return 2; }
		template < class T > requires ( sizeof ( T ) == 1 ) int first ( T ) { return 3; }
		template < class T > requires ( sizeof ( T ) > 1 ) int first ( T ) { return 4; }
		int main ( ) { return size_of ( 'a' ) * 1000 + size_of ( 1 ) * 100 + first ( 'a' ) * 10 + first ( 1 ); }
	)";
	code::coff_object made;
	int32_t functions = 0;

	if ( !system_names_compile ( letters, made, report ) )
		return;

	for ( int32_t i = 0; i < made.symbols.count ( ); i++ )
		for ( int32_t j = 0; j < i; j++ )
			report.expect ( made.symbols [ i ].section <= 0 || made.symbols [ j ].section <= 0 || made.symbols [ i ].name != made.symbols [ j ].name || !code::coff_is_global ( made.symbols [ i ] ), made.symbols [ i ].name.get ( ) );

	for ( const code::coff_symbol& one : made.symbols )
		functions += one.name.starts ( "_Z7size_of" ) || one.name.starts ( "_Z5first" ) ? 1 : 0;

	report.expect ( functions == 4, stock::writer ( ).number ( functions ).add ( " functions instead of 4" ).get ( ) );

}

void tests::objects_leave_out_what_nothing_uses ( check& report ) {

	const char* letters = R"(
		template < class T > struct box { static constexpr int unread = 1; static inline int read = 2; static int whole; };
		template < class T > int box < T >::whole = 3;
		template struct box < char >;
		inline int spare = 4; inline int wanted = 5; static int alone = 6; static int near = 7; const int fixed = 8;
		__attribute__ ( ( used ) ) static int watched = 9;
		inline int* aimed = &wanted;
		box < int > one;
		int** use ( ) { near++; box < int >::read++; return &aimed; }
	)";
	const char* names = "_ZN3boxIcE4readE _ZN3boxIcE5wholeE _ZN3boxIcE6unreadE _ZN3boxIiE4readE wanted aimed one _Z3usev";
	code::coff_object made;
	stock::writer extra;

	system_names_compare ( letters, names, report );

	if ( !system_names_compile ( letters, made, report ) )
		return;

	for ( const code::coff_symbol& one : made.symbols )
		if ( one.name == "spare" || one.name == "_ZN3boxIiE6unreadE" || one.name == "_ZN3boxIiE5wholeE" || one.name.starts ( "alone" ) || one.name.starts ( "fixed" ) )
			extra.add ( one.name ).letter ( ' ' );

	report.expect ( extra.empty ( ), extra.get ( ) );

}

void tests::system_names_carry_tags_and_labels ( check& report ) {

	const char* letters = R"(
		inline namespace v __attribute__ ( ( __abi_tag__ ( "new" ) ) ) { struct s { }; int in ( ) { return 1; } }
		struct __attribute__ ( ( abi_tag ( "b", "a" ) ) ) t { int m ( ) { return 1; } t c ( ) { return { }; } struct i { }; operator s ( ) { return { }; } static s k; };
		s one ( ) { return { }; } s two ( s ) { return { }; } t three ( ) { return { }; } t* four ( int ) { return 0; } t five ( t ) { return { }; }
		__attribute__ ( ( abi_tag ( "z" ) ) ) int six ( ) { return 0; } __attribute__ ( ( abi_tag ( "z" ) ) ) s seven ( ) { return { }; }
		s global; namespace n { s inner; t* p; int plain; } s t::k;
		template < class T > struct __attribute__ ( ( abi_tag ( "q" ) ) ) box { T v; box f ( ) { return *this; } s g ( ) { return { }; } }; template struct box < int >; template struct box < s >;
		box < int > eight ( ) { return { }; } box < int > nine ( box < s > ) { return { }; }
		template < class T > T ten ( ) { return { }; } template < class T > s eleven ( T ) { return { }; } void use ( ) { ten < s > ( ); eleven ( 1 ); }
		t operator + ( int, s ) { return { }; }
		inline s twelve ( ) { static int count; count++; return { }; } void more ( ) { twelve ( ); } t::i thirteen ( ) { return { }; } s ( *fourteen ( ) ) ( t ) { return 0; }
		int renamed ( int ) __asm__ ( "other_name" ); extern int value __asm ( "other_value" ); int use_both ( ) { return renamed ( value ); }
		void sized ( unsigned long ) { }
	)";

	system_names_compare ( letters, "_Z3oneB3newv _Z3sixB1zv _Z3tenIN1v1sEET_v _Z3twoN1v1sE _Z4five1tB1aB1b _Z4fourB1aB1bi _Z4nine3boxB1qIN1v1sEE _Z5eightB1qv _Z5sevenB3newB1zv _Z5sizedm _Z5threeB1aB1bv _Z6elevenIiEN1v1sET_ "
		"_Z6globalB3new _Z6twelveB3newv _Z8fourteenB1aB1bB3newv _Z8thirteenB1aB1bv _ZN1n1pB1aB1bE _ZN1n5innerB3newE _ZN1n5plainE _ZN1tB1aB1b1kB3newE _ZN1v2inEv _ZN3boxB1qIiE1fEv _ZN3boxB1qIiE1gB3newEv "
		"_ZN3boxB1qIN1v1sEE1fEv _ZN3boxB1qIN1v1sEE1gEv _ZplB1aB1biN1v1sE _ZZ6twelveB3newvE5count other_name other_value", report );

}

void tests::system_names_tests ( suite& into ) {

	into.add ( "system_names_of_types_and_members", system_names_of_types_and_members );
	into.add ( "system_names_of_templates_and_literals", system_names_of_templates_and_literals );
	into.add ( "system_names_keep_constraints_apart", system_names_keep_constraints_apart );
	into.add ( "system_names_carry_tags_and_labels", system_names_carry_tags_and_labels );
	into.add ( "objects_leave_out_what_nothing_uses", objects_leave_out_what_nothing_uses );

}