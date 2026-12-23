#include "tests/permission_tests/permission_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::members_are_reached_where_they_may_be ( check& report ) {

	const char* letters = R"(
		class counter {
			int kept = 3;
			static const int step = 4;
			int hidden ( ) const { return kept; }
		public:
			struct reader { int read ( const counter& one ) { return one.kept + one.hidden ( ) + step; } };
			int outside ( ) const;
			int captured ( ) const { return [ this ] ( int by ) { return kept * by; } ( 5 ); }
		protected:
			int shared = 7;
			int common ( ) const { return shared; }
		};
		int counter::outside ( ) const { return kept + hidden ( ); }
		struct child : counter {
			using counter::common;
			int own ( const child& other ) { return shared + other.shared + counter::shared + counter::common ( ); }
		};
		class closed : counter {
		public:
			using counter::outside;
			int inner ( ) { return shared + outside ( ); }
		};
		class single {
			single ( int given ) : value ( given ) { }
			~single ( ) { }
			int value;
		public:
			static int make ( ) { single one ( 9 ); return one.value; }
		};
		template < typename type, typename = void > struct shows { static const int value = 1; };
		template < typename type > struct shows < type, decltype ( void ( type { }.kept ) ) > { static const int value = 2; };
		struct open { int kept; };
		int nested ( int k ) { counter one; return counter::reader { }.read ( one ) + k; }
		int around ( int k ) { counter one; return one.outside ( ) * 100 + one.captured ( ) + k; }
		int derived ( int k ) { child one; return one.own ( one ) * 100 + one.common ( ) + k; }
		int opened ( int k ) { closed one; return one.inner ( ) * 100 + one.outside ( ) + k; }
		int made ( int k ) { return single::make ( ) + k; }
		int found ( int k ) { return shows < counter >::value * 10 + shows < open >::value + k; }
	)";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		auto call = [ & ] ( const char* name ) { return reinterpret_cast < one_int > ( back_function ( program, name ) ) ( 0 ); };

		report.same ( call ( "nested(int)" ), 10, "a class inside another reaches what is private there: 3 + 3 + 4" );
		report.same ( call ( "around(int)" ), 615, "so do its functions written outside it and the lambdas in them" );
		report.same ( call ( "derived(int)" ), 2807, "a derived class reaches protected members of its own kind, and shows one with using" );
		report.same ( call ( "opened(int)" ), 1306, "a private base serves the class itself, and using opens a member of it" );
		report.same ( call ( "made(int)" ), 9, "a private constructor and destructor serve the class's own functions" );
		report.same ( call ( "found(int)" ), 12, "a private member makes a template not fit" );

	}

	back_release ( program );

}

void tests::friends_reach_private_members ( check& report ) {

	const char* letters = R"(
		class vault;
		int peek ( const vault& one );
		struct worker { int look ( const vault& one ); int stare ( const vault& one ); };
		template < typename type > struct viewer { static int see ( const type& one ) { return one.value * 3; } };
		template < typename type > int glance ( const type& one ) { return one.value * 4; }
		template < typename type > class cell { type value = 6; template < typename other > friend class cell; public: template < typename other > int join ( const cell < other >& one ) { return value + one.value; } };
		class vault {
			int value = 5;
			friend int peek ( const vault& one );
			friend class guard;
			friend int worker::look ( const vault& one );
			template < typename type > friend struct viewer;
			template < typename type > friend int glance ( const type& one );
			friend int inside ( const vault& one ) { return one.value + 1; }
		};
		class guard { public: int hold ( const vault& one ) { return one.value * 2; } };
		int peek ( const vault& one ) { return one.value; }
		int worker::look ( const vault& one ) { return one.value * 5; }
		int functions ( int k ) { vault one; return peek ( one ) * 100 + inside ( one ) * 10 + worker { }.look ( one ) + k; }
		int classes ( int k ) { vault one; return guard { }.hold ( one ) * 100 + viewer < vault >::see ( one ) + k; }
		int templates ( int k ) { vault one; cell < int > a; cell < long > b; return glance ( one ) * 100 + a.join ( b ) + k; }
	)";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		report.same ( reinterpret_cast < one_int > ( back_function ( program, "functions(int)" ) ) ( 0 ), 585, "5, 6 and 25" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "classes(int)" ) ) ( 0 ), 1015, "10 and 15" );
		report.same ( reinterpret_cast < one_int > ( back_function ( program, "templates(int)" ) ) ( 0 ), 2012, "20 and 12" );

	}

	back_release ( program );

	conform_refused ( "class vault;\nstruct worker { int look ( const vault& one ); int stare ( const vault& one ); };\nclass vault {\n\tint value;\n\tfriend int worker::look ( const vault& one );\n};\nint worker::stare ( const vault& one ) { return one.value; }\n", "value is private in vault", 7, 53, report );

}

void tests::private_members_are_refused ( check& report ) {

	conform_refused ( "class box { int size; };\nint f ( box& one ) { return one.size; }\n", "size is private in box", 2, 33, report );
	conform_refused ( "class box { static int count; };\nint f ( ) { return box::count; }\n", "count is private in box", 2, 25, report );
	conform_refused ( "class box { enum { most = 4 }; };\nint f ( ) { return box::most; }\n", "most is private in box", 2, 25, report );
	conform_refused ( "struct box { int size; };\nclass lid : box { };\nint f ( lid& one ) { return one.size; }\n", "size of box cannot be reached through lid here", 3, 33, report );
	conform_refused ( "class box { int size; };\nstruct lid : box { int f ( ); };\nint lid::f ( ) { return size; }\n", "size is private in box", 3, 25, report );

}

void tests::protected_members_need_the_own_class ( check& report ) {

	conform_refused ( "struct box { protected: int size; };\nint f ( box& one ) { return one.size; }\n", "size is protected in box", 2, 33, report );
	conform_refused ( "struct box { protected: int size; };\nstruct lid : box { int f ( box& other ); };\nint lid::f ( box& other ) { return other.size; }\n", "size is protected in box", 3, 42, report );
	conform_refused ( "struct box { protected: int size; };\nstruct lid : box { };\nstruct tray : box { int f ( lid& other ); };\nint tray::f ( lid& other ) { return other.size; }\n", "size is protected in box", 4, 43, report );

}

void tests::private_functions_are_refused ( check& report ) {

	conform_refused ( "class box { void shut ( ); };\nvoid f ( box& one ) { one.shut ( ); }\n", "shut is private in box", 2, 32, report );
	conform_refused ( "class box { box ( int size ); };\nvoid f ( ) { box one ( 3 ); }\n", "box is private in box", 2, 18, report );
	conform_refused ( "struct box { box ( ); protected: ~box ( ); };\nvoid f ( ) { box one; }\n", "~box is protected in box", 2, 23, report );
	conform_refused ( "struct box { void shut ( ); };\nclass lid : box { };\nvoid f ( lid& one ) { one.shut ( ); }\n", "shut of box cannot be reached through lid here", 3, 32, report );

}

void tests::private_types_serve_their_own_class ( check& report ) {

	const char* letters = R"(
		class vault {
			struct secret { int value; };
			enum class mood { calm = 2, cross = 8 };
			static secret make ( int from );
			static secret twice ( vault::secret given );
			template < typename type > static secret turned ( type from );
			static const secret first;
			friend secret opened ( );
			friend int told ( const vault::secret& one );
		public:
			using shown = secret;
			struct user { secret kept { 4 }; mood now = mood::cross; };
			static int all ( ) { return make ( 1 ).value + twice ( first ).value + turned ( 2.5f ).value; }
		protected:
			struct shared { int value = 6; };
		};
		vault::secret vault::make ( int from ) { return { from + 10 }; }
		vault::secret vault::twice ( vault::secret given ) { return { given.value * 2 }; }
		template < typename type > vault::secret vault::turned ( type from ) { return { static_cast < int > ( from * 2 ) }; }
		const vault::secret vault::first { 20 };
		vault::secret opened ( ) { return { 7 }; }
		int told ( const vault::secret& one ) { return one.value * 3; }
		struct child : vault { vault::shared one; int sum ( ) { vault::shared other; return one.value + other.value; } };
		template < typename type > struct always { using out = void; };
		template < typename type, typename = void > struct names { static const int value = 1; };
		template < typename type > struct names < type, typename always < typename type::secret >::out > { static const int value = 2; };
		struct bare { struct secret { }; };
		int own ( int k ) { return vault::all ( ) + k; }
		int befriended ( int k ) { return told ( opened ( ) ) + k; }
		int shown ( int k ) { vault::shown one { 5 }; vault::user other; return one.value * 10 + other.kept.value + k; }
		int derived ( int k ) { return child { }.sum ( ) + k; }
		int found ( int k ) { return names < vault >::value * 10 + names < bare >::value + k; }
	)";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		auto call = [ & ] ( const char* name ) { return reinterpret_cast < one_int > ( back_function ( program, name ) ) ( 0 ); };

		report.same ( call ( "own(int)" ), 56, "a member defined outside may name it before its own name: 11, 40 and 5" );
		report.same ( call ( "befriended(int)" ), 21, "so may a friend: 7 * 3" );
		report.same ( call ( "shown(int)" ), 54, "another name for it can be public" );
		report.same ( call ( "derived(int)" ), 12, "a protected one serves derived classes" );
		report.same ( call ( "found(int)" ), 12, "and a private one makes a template not fit" );

	}

	back_release ( program );

}

void tests::bases_and_members_are_made_as_the_class ( check& report ) {

	const char* letters = R"(
		int ended = 0;
		class shut {
			shut ( ) : value ( 3 ) { }
			shut ( const shut& other ) : value ( other.value + 1 ) { }
			~shut ( ) { ended++; }
			int value;
			friend class keeper;
		};
		class keeper { shut one; public: int read ( ) const { return one.value; } };
		class root {
		protected:
			root ( ) = default;
			root ( const root& other ) : value ( other.value * 2 ) { }
			~root ( ) { ended += 10; }
			int value = 5;
		};
		struct near : root { int read ( ) const { return value; } };
		struct far : virtual root { int read ( ) const { return value; } };
		struct mixed;
		class mixed { int hidden = 1; public: int shown = 2; };
		template < typename type > struct kind;
		template < typename type > class kind { type hidden = 1; public: int shown = 4; };
		static_assert ( __is_constructible ( near ) && __is_constructible ( near, const near& ) && !__is_constructible ( root ) && !__is_constructible ( shut ) );
		struct ended_first { virtual ~ended_first ( ) { } };
		struct ended_next : ended_first { int value; };
		static_assert ( __has_virtual_destructor ( ended_next ) && !__has_virtual_destructor ( near ) );
		int member ( int k ) { int sum = 0; { keeper one; keeper two ( one ); sum = one.read ( ) * 10 + two.read ( ); } return sum * 10 + ended + k; }
		int base ( int k ) { ended = 0; int sum = 0; { near one; near two ( one ); sum = one.read ( ) * 100 + two.read ( ); } return sum * 100 + ended + k; }
		int shared ( int k ) { far one; far two ( one ); return one.read ( ) * 100 + two.read ( ) + k; }
		int keys ( int k ) { return mixed ( ).shown * 10 + kind < int > ( ).shown + k; }
	)";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		auto call = [ & ] ( const char* name ) { return reinterpret_cast < one_int > ( back_function ( program, name ) ) ( 0 ); };

		report.same ( call ( "member(int)" ), 342, "a friend makes, copies and destroys its private member: 3, 4 and two ends" );
		report.same ( call ( "base(int)" ), 51020, "a derived class does so with a protected base: 5, 10 and two ends of 10" );
		report.same ( call ( "shared(int)" ), 510, "and with a virtual one" );
		report.same ( call ( "keys(int)" ), 24, "the definition says class or struct, not the declaration before it" );

	}

	back_release ( program );
	conform_refused ( "struct mixed;\nclass mixed { int hidden; };\nint f ( mixed one ) { return one.hidden; }\n", "hidden is private in mixed", 3, 34, report );

}

void tests::private_types_are_refused ( check& report ) {

	conform_refused ( "class vault { struct secret { int value; }; };\nvault::secret one;\n", "secret is private in vault", 2, 8, report );
	conform_refused ( "class vault { struct secret { int value; }; };\nint f ( vault::secret one ) { return 0; }\n", "secret is private in vault", 2, 16, report );
	conform_refused ( "class vault { using number = int; };\nint f ( ) { vault::number one = 3; return one; }\n", "number is private in vault", 2, 20, report );
	conform_refused ( "struct vault { protected: enum mood { calm }; };\nstruct child : vault { };\nchild::mood one;\n", "mood is protected in vault", 3, 8, report );

}

void tests::permission_tests ( suite& into ) {

	into.add ( "members_are_reached_where_they_may_be", members_are_reached_where_they_may_be );
	into.add ( "friends_reach_private_members", friends_reach_private_members );
	into.add ( "private_members_are_refused", private_members_are_refused );
	into.add ( "protected_members_need_the_own_class", protected_members_need_the_own_class );
	into.add ( "private_functions_are_refused", private_functions_are_refused );
	into.add ( "private_types_serve_their_own_class", private_types_serve_their_own_class );
	into.add ( "private_types_are_refused", private_types_are_refused );
	into.add ( "bases_and_members_are_made_as_the_class", bases_and_members_are_made_as_the_class );

}