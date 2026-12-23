#include "tests/predefined_tests/predefined_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "code/compile/units/units.h"

bool tests::predefined_compiles ( const char* letters, const char* language, os::system_kind system, bool hosted, check& report ) {

	code::unit_settings settings;
	code::problems problems;
	code::coff_object made;

	settings.language = language;
	settings.system = system;
	settings.hosted = hosted;
	settings.starts_globals = true;

	return report.expect ( code::units_compile_text ( "predefined.cpp", letters, stock::length ( letters ), settings, made, problems ), stock::writer ( ).add ( letters ).add ( ": " ).add ( link_problems_text ( problems ).get ( ) ).get ( ) );

}

void tests::predefined_features_are_there ( check& report ) {

	const predefined_sample samples [ ] = {
		{ "__cpp_aggregate_bases", "struct a { int x; }; struct b : a { int y; }; b one { { 1 }, 2 };" },
		{ "__cpp_aggregate_nsdmi", "struct a { int x; int y = 2; }; constexpr a one { 1 }; static_assert ( one.y == 2 );" },
		{ "__cpp_aggregate_paren_init", "struct a { int x; int y; }; a one ( 1, 2 );" },
		{ "__cpp_alias_templates", "template < class T > using to = T*; to < int > one = nullptr;" },
		{ "__cpp_aligned_new", "namespace std { enum class align_val_t : decltype ( sizeof ( 0 ) ) { }; } void* operator new ( decltype ( sizeof ( 0 ) ), std::align_val_t ); struct alignas ( 64 ) a { int x; }; a* one ( ) { return new a; }" },
		{ "__cpp_attributes", "[[noreturn]] void one ( );" },
		{ "__cpp_binary_literals", "static_assert ( 0b101 == 5 );" },
		{ "__cpp_capture_star_this", "struct a { int x; auto get ( ) { return [ *this ] { return x; }; } };" },
		{ "__cpp_char8_t", "const char8_t* one = u8\"a\";" },
		{ "__cpp_concepts", "template < class T > concept small = sizeof ( T ) < 4; template < small T > void one ( T );" },
		{ "__cpp_conditional_explicit", "struct a { explicit ( sizeof ( int ) == 8 ) a ( int ); }; a one = 1;" },
		{ "__cpp_consteval", "consteval int twice ( int k ) { return k * 2; } int one = twice ( 2 );" },
		{ "__cpp_constexpr", "constexpr int sum ( int k ) { int made = 0; for ( ; k > 0; k-- ) made += k; return made; } static_assert ( sum ( 4 ) == 10 );" },
		{ "__cpp_constexpr_dynamic_alloc", "constexpr int one ( ) { int* made = new int ( 5 ); int kept = *made; delete made; return kept; } static_assert ( one ( ) == 5 );" },
		{ "__cpp_constexpr_in_decltype", "template < class T > constexpr int size ( ) { return sizeof ( T ); } template < int N > struct a { }; decltype ( a < size < int > ( ) > { } ) one;" },
		{ "__cpp_constinit", "constinit int one = 1;" },
		{ "__cpp_decltype", "int one; decltype ( one ) two = 2;" },
		{ "__cpp_decltype_auto", "int one; decltype ( auto ) get ( ) { return ( one ); } int& two = get ( );" },
		{ "__cpp_deduction_guides", "template < class T > struct a { a ( T ); }; template < class T > a ( T ) -> a < T >; a one ( 1 );" },
		{ "__cpp_delegating_constructors", "struct a { a ( int ); a ( ) : a ( 1 ) { } };" },
		{ "__cpp_designated_initializers", "struct a { int x; int y; }; a one { .x = 1, .y = 2 };" },
		{ "__cpp_digit_separators", "static_assert ( 1'000 == 1000 );" },
		{ "__cpp_enumerator_attributes", "enum a { one [[maybe_unused]] };" },
		{ "__cpp_fold_expressions", "template < int... N > constexpr int sum = ( N + ... ); static_assert ( sum < 1, 2, 3 > == 6 );" },
		{ "__cpp_generic_lambdas", "auto one = [ ] < class T > ( T k ) { return k; }; int two = one ( 1 );" },
		{ "__cpp_guaranteed_copy_elision", "struct a { a ( ) = default; a ( const a& ) = delete; }; a make ( ) { return a ( ); } a one = make ( );" },
		{ "__cpp_hex_float", "static_assert ( 0x1p4 == 16.0 );" },
		{ "__cpp_if_constexpr", "template < class T > int one ( T k ) { if constexpr ( sizeof ( T ) == 1 ) return k; else return 0; } int two = one ( 1 );" },
		{ "__cpp_impl_coroutine", "namespace std { template < class T, class... A > struct coroutine_traits { using promise_type = typename T::promise_type; }; template < class T = void > struct coroutine_handle { static coroutine_handle from_address ( void* ) noexcept; }; } struct always { bool await_ready ( ) noexcept; template < class T > void await_suspend ( T ) noexcept; void await_resume ( ) noexcept; }; struct a { struct promise_type { a get_return_object ( ); always initial_suspend ( ); always final_suspend ( ) noexcept; void return_void ( ); void unhandled_exception ( ); }; }; a one ( ) { co_return; }" },
		{ "__cpp_impl_destroying_delete", "namespace std { struct destroying_delete_t { }; } struct a { ~a ( ); void operator delete ( a*, std::destroying_delete_t ); }; void one ( a* k ) { delete k; }" },
		{ "__cpp_impl_three_way_comparison", "struct a { int x; bool operator== ( const a& ) const = default; }; static_assert ( a { 1 } != a { 2 } );" },
		{ "__cpp_inheriting_constructors", "struct a { a ( int ); }; struct b : a { using a::a; }; b one ( 1 );" },
		{ "__cpp_init_captures", "auto one = [ k = 2 ] { return k; };" },
		{ "__cpp_initializer_lists", "namespace std { template < class T > struct initializer_list { const T* first; decltype ( sizeof ( 0 ) ) count; }; } struct a { a ( std::initializer_list < int > ); }; void one ( ) { a two { 1, 2, 3 }; }" },
		{ "__cpp_inline_variables", "inline int one = 1;" },
		{ "__cpp_lambdas", "int one = [ ] { return 1; } ( );" },
		{ "__cpp_namespace_attributes", "namespace [[deprecated]] a { }" },
		{ "__cpp_nested_namespace_definitions", "namespace a::b { int one; }" },
		{ "__cpp_noexcept_function_type", "void one ( ) noexcept; void ( *two ) ( ) noexcept = one;" },
		{ "__cpp_nontype_template_args", "struct a { int x; }; template < a V > constexpr int get = V.x; static_assert ( get < a { 3 } > == 3 );" },
		{ "__cpp_nontype_template_parameter_auto", "template < auto V > constexpr auto get = V; static_assert ( get < 'a' > == 'a' );" },
		{ "__cpp_nsdmi", "struct a { int x = 1; }; a one;" },
		{ "__cpp_range_based_for", "int sum ( ) { int list [ 2 ] = { 1, 2 }; int made = 0; for ( int one : list ) made += one; return made; }" },
		{ "__cpp_raw_strings", "const char* one = R\"(a\\b)\";" },
		{ "__cpp_ref_qualifiers", "struct a { void get ( ) &; void get ( ) &&; };" },
		{ "__cpp_return_type_deduction", "auto one ( ) { return 1; }" },
		{ "__cpp_rtti", "struct a { virtual ~a ( ); }; struct b : a { }; b* one ( a* k ) { return dynamic_cast < b* > ( k ); }" },
		{ "__cpp_rvalue_references", "int&& one = 1;" },
		{ "__cpp_sized_deallocation", "void operator delete ( void*, decltype ( sizeof ( 0 ) ) ) noexcept; struct a { ~a ( ); int x; }; void one ( a* k ) { delete k; }" },
		{ "__cpp_static_assert", "static_assert ( true );" },
		{ "__cpp_structured_bindings", "struct a { int x; int y; }; int one ( a k ) { auto [ x, y ] = k; return x + y; }" },
		{ "__cpp_template_auto", "template < auto... V > struct a { }; a < 1, 'b' > one;" },
		{ "__cpp_template_template_args", "template < class T, class U = int > struct a { }; template < template < class > class T > struct b { }; b < a > one;" },
		{ "__cpp_threadsafe_static_init", "int make ( ); int one ( ) { static int kept = make ( ); return kept; }" },
		{ "__cpp_unicode_characters", "char16_t one = u'a'; char32_t two = U'a';" },
		{ "__cpp_unicode_literals", "const char16_t* one = u\"a\"; const char32_t* two = U\"a\";" },
		{ "__cpp_user_defined_literals", "constexpr int operator\"\"_k ( unsigned long long k ) { return static_cast < int > ( k * 1000 ); } static_assert ( 2_k == 2000 );" },
		{ "__cpp_using_enum", "enum class a { one }; using enum a; a two = one;" },
		{ "__cpp_variable_templates", "template < class T > constexpr int size = sizeof ( T ); static_assert ( size < char > == 1 );" },
		{ "__cpp_variadic_templates", "template < class... T > constexpr int count = sizeof... ( T ); static_assert ( count < int, char > == 2 );" },
		{ "__cpp_variadic_using", "struct a { void get ( int ); }; struct b { void get ( char* ); }; template < class... T > struct c : T... { using T::get...; }; void one ( c < a, b > k ) { k.get ( 1 ); }" },
		{ "__cpp_auto_cast", "int one = 1; int&& two = auto ( one );" },
		{ "__cpp_explicit_this_parameter", "struct a { int x; int get ( this const a& self ) { return self.x; } };" },
		{ "__cpp_if_consteval", "constexpr int one ( ) { if consteval { return 1; } else { return 2; } } static_assert ( one ( ) == 1 );" },
		{ "__cpp_implicit_move", "struct a { a ( a&& ); a ( const a& ) = delete; }; a&& one ( a&& k ) { return k; }" },
		{ "__cpp_multidimensional_subscript", "struct a { int operator[ ] ( int x, int y ) const { return x + y; } }; int one = a ( ) [ 1, 2 ];" },
		{ "__cpp_size_t_suffix", "static_assert ( sizeof ( 1uz ) == 8 );" },
		{ "__cpp_static_call_operator", "struct a { static int operator( ) ( int k ) { return k; } }; int one = a ( ) ( 1 );" },
		{ "__cpp_deleted_function", "void one ( char ) = delete ( \"give an int\" );" },
		{ "__cpp_pack_indexing", "template < int I, class... T > using at = T...[ I ]; at < 1, char, int* > one = nullptr;" },
		{ "__cpp_placeholder_variables", "int one ( ) { int _ = 1; int _ = 2; return 3; }" }
	};

	for ( const predefined_sample& one : samples ) {

		stock::text letters = stock::writer ( ).add ( "#ifndef " ).add ( one.macro ).add ( "\n#error it is not defined\n#endif\n" ).add ( one.letters ).add ( "\n" ).take ( );

		predefined_compiles ( letters.get ( ), LANGUAGE_CPP_26, os::system_kind::WINDOWS, true, report );
		predefined_compiles ( letters.get ( ), LANGUAGE_CPP_26, os::system_kind::LINUX, true, report );

	}

}

void tests::predefined_macros_follow_the_language_and_the_system ( check& report ) {

	const char* early = "#if __STDC_HOSTED__ != 1 || defined __cpp_if_consteval || defined __cpp_placeholder_variables\n#error twenty\n#endif\n";
	const char* middle = "#if __cplusplus != 202302L || __cpp_if_consteval != 202106L || defined __cpp_placeholder_variables\n#error twenty-three\n#endif\n";
	const char* alone = "#if __STDC_HOSTED__ != 0\n#error freestanding\n#endif\n";
	const char* sizes = "static_assert ( __LONG_MAX__ == ( sizeof ( long ) == 8 ? 0x7FFFFFFFFFFFFFFF : 0x7FFFFFFF ) && __WCHAR_WIDTH__ == sizeof ( wchar_t ) * 8 );\n"
		"static_assert ( sizeof ( __SIZE_TYPE__ ) == 8 && __SIZE_MAX__ == static_cast < __SIZE_TYPE__ > ( -1 ) && sizeof ( __WINT_TYPE__ ) == __SIZEOF_WINT_T__ && sizeof ( __INTMAX_TYPE__ ) * 8 == __INTMAX_WIDTH__ );\n"
		"static_assert ( __FLT_EPSILON__ == 0x1p-23F && __DBL_EPSILON__ == 0x1p-52 && __FLT_MIN__ == 0x1p-126F && __DBL_DENORM_MIN__ == 0x1p-1074 && sizeof ( long double ) == __SIZEOF_LONG_DOUBLE__ );\n";
	const char* gnu = "#if __GNUC__ != 4 || __GNUC_MINOR__ != 2 || !defined __linux__ || defined _WIN32\n#error Linux\n#endif\n";
	const char* windows = "#if defined __GNUC__ || _MSC_VER != 1944 || defined __linux__\n#error Windows\n#endif\n";

	predefined_compiles ( early, LANGUAGE_CPP_20, os::system_kind::WINDOWS, true, report );
	predefined_compiles ( middle, LANGUAGE_CPP_23, os::system_kind::LINUX, true, report );
	predefined_compiles ( alone, LANGUAGE_CPP_20, os::system_kind::LINUX, false, report );
	predefined_compiles ( sizes, LANGUAGE_CPP_20, os::system_kind::WINDOWS, true, report );
	predefined_compiles ( sizes, LANGUAGE_CPP_20, os::system_kind::LINUX, true, report );
	predefined_compiles ( gnu, LANGUAGE_CPP_20, os::system_kind::LINUX, true, report );
	predefined_compiles ( windows, LANGUAGE_CPP_20, os::system_kind::WINDOWS, true, report );

}

void tests::words_of_windows_are_plain_names_elsewhere ( check& report ) {

	predefined_compiles ( "int __try = 1; int __except ( int __finally ) { int __leave = __finally; return __leave + __try; } struct __uuidof { };", LANGUAGE_CPP_20, os::system_kind::LINUX, true, report );

}

void tests::library_calls_take_a_list_of_arguments ( check& report ) {

	const char* letters = "int one ( char* to, const char* form, ... ) { __builtin_va_list list; __builtin_va_start ( list, form ); int made = __builtin_vsnprintf ( to, 8, form, list ); __builtin_va_end ( list ); return made + __builtin_snprintf ( to, 8, form, 1, 2.0 ); }";

	predefined_compiles ( letters, LANGUAGE_CPP_20, os::system_kind::WINDOWS, true, report );
	predefined_compiles ( letters, LANGUAGE_CPP_20, os::system_kind::LINUX, true, report );

}

void tests::predefined_tests ( suite& into ) {

	into.add ( "predefined_features_are_there", predefined_features_are_there );
	into.add ( "predefined_macros_follow_the_language_and_the_system", predefined_macros_follow_the_language_and_the_system );
	into.add ( "words_of_windows_are_plain_names_elsewhere", words_of_windows_are_plain_names_elsewhere );
	into.add ( "library_calls_take_a_list_of_arguments", library_calls_take_a_list_of_arguments );

}