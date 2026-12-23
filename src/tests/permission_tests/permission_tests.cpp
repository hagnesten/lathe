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

void tests::permission_tests ( suite& into ) {

	into.add ( "members_are_reached_where_they_may_be", members_are_reached_where_they_may_be );
	into.add ( "friends_reach_private_members", friends_reach_private_members );
	into.add ( "private_members_are_refused", private_members_are_refused );
	into.add ( "protected_members_need_the_own_class", protected_members_need_the_own_class );
	into.add ( "private_functions_are_refused", private_functions_are_refused );

}