#include "tests/specializing_tests/specializing_tests.h"

void tests::members_of_class_templates_are_defined_outside ( check& report ) {

	language_runs ( R"(
		template < class type > struct shelf {
			shelf ( type first );
			~shelf ( );
			void push ( type given );
			type total ( ) const;
			template < class other > other as ( ) const;
			struct entry;
			static int living;
			type sum;
		};
		template < class type > struct shelf < type >::entry { type value; int weight; };
		template < class type > shelf < type >::shelf ( type first ) : sum ( first ) { living++; }
		template < class type > shelf < type >::~shelf ( ) { living--; }
		template < class item > void shelf < item >::push ( item given ) { entry kept { given, 2 }; sum += kept.value * kept.weight; }
		template < class type > type shelf < type >::total ( ) const { return sum; }
		template < class type > template < class other > other shelf < type >::as ( ) const { return static_cast < other > ( sum ) + 1; }
		template < class type > int shelf < type >::living = 0;
		template < class type > struct shelf < type* > { int depth ( ) const; };
		template < class type > int shelf < type* >::depth ( ) const { return 1 + shelf < type > ( 0 ).living; }
		template <> char shelf < char >::total ( ) const { return 'z'; }
		int failed ( ) {
			shelf < int > whole ( 4 );
			whole.push ( 5 );
			if ( whole.total ( ) != 14 || shelf < int >::living != 1 ) return 1;
			if ( whole.as < double > ( ) != 15.0 ) return 2;
			{ shelf < float > other ( 0.5f ); other.push ( 0.25f ); if ( other.total ( ) != 1.0f || shelf < float >::living != 1 ) return 3; }
			if ( shelf < float >::living != 0 ) return 4;
			return shelf < int* > ( ).depth ( ) == 3 && shelf < char > ( 'a' ).total ( ) == 'z' ? 0 : 5;
		}
	)", "[temp.class] constructors, functions, member templates, nested classes and static data of a class template and of its partial specialization, defined after the class", report );

}

void tests::partial_specializations_choose_by_substitution ( check& report ) {

	language_runs ( R"(
		template < bool chosen, class type = void > struct when { };
		template < class type > struct when < true, type > { using kind = type; };
		template < class type > typename when < sizeof ( type ) == 4, int >::kind width ( type ) { return 4; }
		template < class type > typename when < sizeof ( type ) != 4, int >::kind width ( type ) { return 0; }
		template < class... > using nothing = void;
		template < class type, class = void > struct has_kind { static constexpr bool value = false; };
		template < class type > struct has_kind < type, nothing < typename type::kind > > { static constexpr bool value = true; };
		template < class type, bool small = ( sizeof ( type ) < 4 ) > struct room { static constexpr int value = 1; };
		template < class type > struct room < type, true > { static constexpr int value = 2; };
		template < class type > struct room < type*, false > { static constexpr int value = 3; };
		struct tagged { using kind = int; };
		static_assert ( has_kind < tagged >::value && !has_kind < int >::value && has_kind < when < true, int > >::value && !has_kind < when < false, int > >::value );
		static_assert ( room < int >::value == 1 && room < short >::value == 2 && room < int* >::value == 3 );
		int failed ( ) { return width ( 1 ) == 4 && width ( 1.0 ) == 0 && width ( 1.0f ) == 4 && width ( 'a' ) == 0 ? 0 : 1; }
	)", "[temp.spec.partial] arguments that depend on expressions, aliases that take any types, and members that may not exist", report );

}

void tests::variable_templates_are_specialized ( check& report ) {

	language_runs ( R"(
		template < class type > constexpr int depth = 0;
		template < class type > constexpr int depth < type* > = depth < type > + 1;
		template <> constexpr int depth < void > = 100;
		template < class first, class second > inline constexpr bool same = false;
		template < class type > inline constexpr bool same < type, type > = true;
		template < class type > type zero = type ( 0 );
		static_assert ( depth < int > == 0 && depth < int** > == 2 && depth < void* > == 101 && same < int, int > && !same < int, long > );
		int failed ( ) {
			zero < int > = 5;
			return zero < int > == 5 && zero < float > == 0.0f && depth < void* > == 101 ? 0 : 1;
		}
	)", "[temp.expl.spec] variable templates with partial and full specializations", report );

}

void tests::array_lengths_are_deduced ( check& report ) {

	language_runs ( R"(
		using size = decltype ( sizeof ( 0 ) );
		template < class type, size length > constexpr size count ( type ( & ) [ length ] ) { return length; }
		template < class type, int rows, int columns > int cells ( const type ( & ) [ rows ] [ columns ] ) { return rows * 100 + columns; }
		template < class type > struct shape { static constexpr int value = -1; };
		template < class type, size length > struct shape < type [ length ] > { static constexpr int value = static_cast < int > ( length ); };
		template < class type > struct shape < type [ ] > { static constexpr int value = 0; };
		static_assert ( count ( "abc" ) == 4 && shape < int [ 9 ] >::value == 9 && shape < int [ ] >::value == 0 && shape < int >::value == -1 );
		int failed ( ) {
			int plain [ 7 ] = { };
			double grid [ 3 ] [ 5 ] = { };
			return count ( plain ) == 7 && cells ( grid ) == 305 ? 0 : 1;
		}
	)", "[temp.deduct.type] array bounds of parameters and of partial specializations", report );

}

void tests::class_instances_wait_until_they_are_needed ( check& report ) {

	language_runs ( R"(
		template < class type > struct later;
		later < int >* held = nullptr;
		later < int > made ( int value );
		template < class type > struct later { type value; int twice ( ) const { return value * 2; } };
		template < class type > struct broken { typename type::missing value; };
		broken < int >* never = nullptr;
		template < class type > struct node { node* next; later < node >* owner; type value; };
		template <> struct node < char > { int value; };
		later < int > made ( int value ) { return { value }; }
		template < class type > struct walked { type kept [ 3 ]; const type* begin ( ) const { return kept; } const type* end ( ) const { return kept + 3; } };
		int summed ( const walked < int >* from ) { int sum = 0; for ( int one : *from ) sum += one; return sum; }
		int failed ( ) {
			node < int > last { nullptr, nullptr, 3 };
			node < int > first { &last, nullptr, 4 };
			held = nullptr;
			if ( made ( 21 ).twice ( ) != 42 || never != nullptr ) return 1;
			walked < int > steps { { 5, 6, 8 } };
			if ( summed ( &steps ) != 19 ) return 3;
			return first.next->value + first.value == 7 && sizeof ( node < char > ) == 4 ? 0 : 2;
		}
	)", "[temp.inst] an instance is completed only where its size or members are needed", report );

}

void tests::specializing_tests ( suite& into ) {

	into.add ( "members_of_class_templates_are_defined_outside", members_of_class_templates_are_defined_outside );
	into.add ( "partial_specializations_choose_by_substitution", partial_specializations_choose_by_substitution );
	into.add ( "variable_templates_are_specialized", variable_templates_are_specialized );
	into.add ( "array_lengths_are_deduced", array_lengths_are_deduced );
	into.add ( "class_instances_wait_until_they_are_needed", class_instances_wait_until_they_are_needed );

}