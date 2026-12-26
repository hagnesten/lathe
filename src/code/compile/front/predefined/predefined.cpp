#include "code/compile/front/predefined/predefined.h"
#include "stock/strings/text/text.h"

int32_t code::predefined_c_year ( const char* language ) {

	stock::text one = language;

	return one == LANGUAGE_C_99 ? 1999 : one == LANGUAGE_C_11 ? 2011 : one == LANGUAGE_C_17 ? 2017 : one == LANGUAGE_C_23 ? 2023 : 0;

}

void code::predefined_write ( const char* language, os::system_kind system, os::processor_kind processor, bool hosted, bool strict, stock::writer& out ) {

	out.add ( "#define __STDC_HOSTED__ " ).add ( hosted ? "1\n" : "0\n" );
	out.add ( predefined_everywhere ( ) ).add ( predefined_for ( system, processor ) ).add ( predefined_on ( system ) ).add ( predefined_letters ( system, processor ) ).add ( predefined_long_reals ( system, processor ) );

	if ( predefined_c_year ( language ) > 0 )
		predefined_write_c ( language, system, strict, out );
	else
		predefined_write_cpp ( language, system, out );

}

void code::predefined_write_c ( const char* language, os::system_kind system, bool strict, stock::writer& out ) {

	out.add ( "#define __STDC_VERSION__ " ).add ( language ).letter ( '\n' );

	if ( system == os::system_kind::LINUX )
		out.add ( "#define __STDC__ 1\n#define __GNUC_STDC_INLINE__ 1\n" ).add ( strict ? "#define __STRICT_ANSI__ 1\n" : "#define linux 1\n#define unix 1\n" );
	else
		out.add ( "#define __STDC_NO_COMPLEX__ 1\n#define __STDC_NO_THREADS__ 1\n" );

}

void code::predefined_write_cpp ( const char* language, os::system_kind system, stock::writer& out ) {

	bool by_26 = stock::text ( language ) == LANGUAGE_CPP_26;

	out.add ( "#define __cplusplus " ).add ( language ).add ( "\n#define __STDCPP_DEFAULT_NEW_ALIGNMENT__ 16ull\n#define __STDCPP_THREADS__ 1\n#define __GXX_RTTI 1\n#define __GXX_WEAK__ 1\n" );
	out.add ( system == os::system_kind::LINUX ? "#define __STDC__ 1\n#define __GNUG__ 4\n#define __null 0L\n#define __GNUC_GNU_INLINE__ 1\n#define __STRICT_ANSI__ 1\n#define __GXX_EXPERIMENTAL_CXX0X__ 1\n#define _GNU_SOURCE 1\n" : "#define _CPPRTTI 1\n#define __null 0LL\n#define _NATIVE_WCHAR_T_DEFINED 1\n#define _WCHAR_T_DEFINED 1\n" );
	out.add ( predefined_by_20 ( ) );

	if ( by_26 || stock::text ( language ) == LANGUAGE_CPP_23 )
		out.add ( predefined_by_23 ( ) );

	if ( by_26 )
		out.add ( predefined_by_26 ( ) );

}

const char* code::predefined_by_20 ( ) {

	return
		"#define __cpp_aggregate_bases 201603L\n"
		"#define __cpp_aggregate_nsdmi 201304L\n"
		"#define __cpp_aggregate_paren_init 201902L\n"
		"#define __cpp_alias_templates 200704L\n"
		"#define __cpp_aligned_new 201606L\n"
		"#define __cpp_attributes 200809L\n"
		"#define __cpp_binary_literals 201304L\n"
		"#define __cpp_capture_star_this 201603L\n"
		"#define __cpp_char8_t 201811L\n"
		"#define __cpp_concepts 202002L\n"
		"#define __cpp_conditional_explicit 201806L\n"
		"#define __cpp_consteval 202211L\n"
		"#define __cpp_constexpr 201907L\n"
		"#define __cpp_constexpr_dynamic_alloc 201907L\n"
		"#define __cpp_constexpr_in_decltype 201711L\n"
		"#define __cpp_constinit 201907L\n"
		"#define __cpp_decltype 200707L\n"
		"#define __cpp_decltype_auto 201304L\n"
		"#define __cpp_deduction_guides 201703L\n"
		"#define __cpp_delegating_constructors 200604L\n"
		"#define __cpp_designated_initializers 201707L\n"
		"#define __cpp_digit_separators 201309L\n"
		"#define __cpp_enumerator_attributes 201411L\n"
		"#define __cpp_fold_expressions 201603L\n"
		"#define __cpp_generic_lambdas 201707L\n"
		"#define __cpp_guaranteed_copy_elision 201606L\n"
		"#define __cpp_hex_float 201603L\n"
		"#define __cpp_if_constexpr 201606L\n"
		"#define __cpp_impl_coroutine 201902L\n"
	"#define __cpp_modules 201907L\n"
		"#define __cpp_impl_destroying_delete 201806L\n"
		"#define __cpp_impl_three_way_comparison 201907L\n"
		"#define __cpp_inheriting_constructors 201511L\n"
		"#define __cpp_init_captures 201803L\n"
		"#define __cpp_initializer_lists 200806L\n"
		"#define __cpp_inline_variables 201606L\n"
		"#define __cpp_lambdas 200907L\n"
		"#define __cpp_namespace_attributes 201411L\n"
		"#define __cpp_nested_namespace_definitions 201411L\n"
		"#define __cpp_noexcept_function_type 201510L\n"
		"#define __cpp_nontype_template_args 201911L\n"
		"#define __cpp_nontype_template_parameter_auto 201606L\n"
		"#define __cpp_nsdmi 200809L\n"
		"#define __cpp_range_based_for 201603L\n"
		"#define __cpp_raw_strings 200710L\n"
		"#define __cpp_ref_qualifiers 200710L\n"
		"#define __cpp_return_type_deduction 201304L\n"
		"#define __cpp_rtti 199711L\n"
		"#define __cpp_rvalue_references 200610L\n"
		"#define __cpp_sized_deallocation 201309L\n"
		"#define __cpp_static_assert 201411L\n"
		"#define __cpp_structured_bindings 201606L\n"
		"#define __cpp_template_auto 201606L\n"
		"#define __cpp_template_template_args 201611L\n"
		"#define __cpp_threadsafe_static_init 200806L\n"
		"#define __cpp_unicode_characters 200704L\n"
		"#define __cpp_unicode_literals 200710L\n"
		"#define __cpp_user_defined_literals 200809L\n"
		"#define __cpp_using_enum 201907L\n"
		"#define __cpp_variable_templates 201304L\n"
		"#define __cpp_variadic_templates 200704L\n"
		"#define __cpp_variadic_using 201611L\n";

}

const char* code::predefined_by_23 ( ) {

	return
		"#define __cpp_auto_cast 202110L\n"
		"#define __cpp_explicit_this_parameter 202110L\n"
		"#define __cpp_if_consteval 202106L\n"
		"#define __cpp_implicit_move 202207L\n"
		"#define __cpp_multidimensional_subscript 202110L\n"
		"#define __cpp_size_t_suffix 202011L\n"
		"#define __cpp_static_call_operator 202207L\n";

}

const char* code::predefined_by_26 ( ) {

	return
		"#define __cpp_deleted_function 202403L\n"
		"#define __cpp_pack_indexing 202311L\n"
		"#define __cpp_placeholder_variables 202306L\n";

}

const char* code::predefined_everywhere ( ) {

	return
		"#define __USER_LABEL_PREFIX__\n"
		"#define __extension__\n"
		"#define __LATHE_CC__ 1\n"
		"#define __CHAR_BIT__ 8\n"
		"#define __SIZEOF_SHORT__ 2\n"
		"#define __SIZEOF_INT__ 4\n"
		"#define __SIZEOF_LONG_LONG__ 8\n"
		"#define __SIZEOF_INT128__ 16\n"
		"#define __SIZEOF_POINTER__ 8\n"
		"#define __SIZEOF_SIZE_T__ 8\n"
		"#define __SIZEOF_FLOAT__ 4\n"
		"#define __SIZEOF_DOUBLE__ 8\n"
		"#define __INT8_TYPE__ signed char\n"
		"#define __INT16_TYPE__ short\n"
		"#define __INT32_TYPE__ int\n"
		"#define __UINT8_TYPE__ unsigned char\n"
		"#define __UINT16_TYPE__ unsigned short\n"
		"#define __UINT32_TYPE__ unsigned int\n"
		"#define __INT_LEAST8_TYPE__ signed char\n"
		"#define __UINT_LEAST8_TYPE__ unsigned char\n"
		"#define __INT_LEAST8_WIDTH__ 8\n"
		"#define __INT_LEAST16_TYPE__ short\n"
		"#define __UINT_LEAST16_TYPE__ unsigned short\n"
		"#define __INT_LEAST16_WIDTH__ 16\n"
		"#define __INT_LEAST32_TYPE__ int\n"
		"#define __UINT_LEAST32_TYPE__ unsigned int\n"
		"#define __INT_LEAST32_WIDTH__ 32\n"
		"#define __INT_LEAST64_WIDTH__ 64\n"
		"#define __INT_FAST8_TYPE__ signed char\n"
		"#define __UINT_FAST8_TYPE__ unsigned char\n"
		"#define __INT_FAST8_WIDTH__ 8\n"
		"#define __INT_FAST16_TYPE__ short\n"
		"#define __UINT_FAST16_TYPE__ unsigned short\n"
		"#define __INT_FAST16_WIDTH__ 16\n"
		"#define __INT_FAST32_TYPE__ int\n"
		"#define __UINT_FAST32_TYPE__ unsigned int\n"
		"#define __INT_FAST32_WIDTH__ 32\n"
		"#define __INT_FAST64_WIDTH__ 64\n"
		"#define __CHAR16_TYPE__ unsigned short\n"
		"#define __CHAR32_TYPE__ unsigned int\n"
		"#define __BOOL_WIDTH__ 8\n"
		"#define __SHRT_WIDTH__ 16\n"
		"#define __INT_WIDTH__ 32\n"
		"#define __LLONG_WIDTH__ 64\n"
		"#define __INTMAX_WIDTH__ 64\n"
		"#define __BITINT_MAXWIDTH__ 128\n"
		"#define __UINTMAX_WIDTH__ 64\n"
		"#define __INTPTR_WIDTH__ 64\n"
		"#define __UINTPTR_WIDTH__ 64\n"
		"#define __PTRDIFF_WIDTH__ 64\n"
		"#define __SIZE_WIDTH__ 64\n"
		"#define __POINTER_WIDTH__ 64\n"
		"#define __SIG_ATOMIC_WIDTH__ 32\n"
		"#define __INT8_MAX__ 127\n"
		"#define __UINT8_MAX__ 255\n"
		"#define __INT_LEAST8_MAX__ 127\n"
		"#define __UINT_LEAST8_MAX__ 255\n"
		"#define __INT_FAST8_MAX__ 127\n"
		"#define __UINT_FAST8_MAX__ 255\n"
		"#define __INT16_MAX__ 32767\n"
		"#define __UINT16_MAX__ 65535\n"
		"#define __INT_LEAST16_MAX__ 32767\n"
		"#define __UINT_LEAST16_MAX__ 65535\n"
		"#define __INT_FAST16_MAX__ 32767\n"
		"#define __UINT_FAST16_MAX__ 65535\n"
		"#define __INT32_MAX__ 2147483647\n"
		"#define __UINT32_MAX__ 4294967295U\n"
		"#define __INT_LEAST32_MAX__ 2147483647\n"
		"#define __UINT_LEAST32_MAX__ 4294967295U\n"
		"#define __INT_FAST32_MAX__ 2147483647\n"
		"#define __UINT_FAST32_MAX__ 4294967295U\n"
		"#define __SIG_ATOMIC_MAX__ 2147483647\n"
		"#define __SIZEOF_PTRDIFF_T__ 8\n"
		"#define __BIGGEST_ALIGNMENT__ 16\n"
		"#define __STDC_UTF_16__ 1\n"
		"#define __STDC_UTF_32__ 1\n"
		"#define __LITTLE_ENDIAN__ 1\n"
		"#define __ORDER_PDP_ENDIAN__ 3412\n"
		"#define __FLOAT_WORD_ORDER__ __ORDER_LITTLE_ENDIAN__\n"
		"#define __GCC_CONSTRUCTIVE_SIZE 64\n"
		"#define __GCC_DESTRUCTIVE_SIZE 64\n"
		"#define __GCC_HAVE_SYNC_COMPARE_AND_SWAP_1 1\n"
		"#define __GCC_HAVE_SYNC_COMPARE_AND_SWAP_2 1\n"
		"#define __GCC_HAVE_SYNC_COMPARE_AND_SWAP_4 1\n"
		"#define __GCC_HAVE_SYNC_COMPARE_AND_SWAP_8 1\n"
		"#define __REGISTER_PREFIX__\n"
		"#define __SCHAR_MAX__ 127\n"
		"#define __SHRT_MAX__ 32767\n"
		"#define __INT_MAX__ 2147483647\n"
		"#define __LONG_LONG_MAX__ 9223372036854775807LL\n"
		"#define __ORDER_LITTLE_ENDIAN__ 1234\n"
		"#define __ORDER_BIG_ENDIAN__ 4321\n"
		"#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__\n"
		"#define __ATOMIC_RELAXED 0\n"
		"#define __ATOMIC_CONSUME 1\n"
		"#define __ATOMIC_ACQUIRE 2\n"
		"#define __ATOMIC_RELEASE 3\n"
		"#define __ATOMIC_ACQ_REL 4\n"
		"#define __ATOMIC_SEQ_CST 5\n"
		"#define __FLT_EVAL_METHOD__ 0\n"
		"#define __FLT_RADIX__ 2\n"
		"#define __FLT_MANT_DIG__ 24\n"
		"#define __FLT_DIG__ 6\n"
		"#define __FLT_DECIMAL_DIG__ 9\n"
		"#define __FLT_MIN_EXP__ (-125)\n"
		"#define __FLT_MIN_10_EXP__ (-37)\n"
		"#define __FLT_MAX_EXP__ 128\n"
		"#define __FLT_MAX_10_EXP__ 38\n"
		"#define __FLT_MAX__ 3.40282347e+38F\n"
		"#define __FLT_NORM_MAX__ 3.40282347e+38F\n"
		"#define __FLT_MIN__ 1.17549435e-38F\n"
		"#define __FLT_EPSILON__ 1.19209290e-7F\n"
		"#define __FLT_DENORM_MIN__ 1.40129846e-45F\n"
		"#define __FLT_HAS_DENORM__ 1\n"
		"#define __FLT_HAS_INFINITY__ 1\n"
		"#define __FLT_HAS_QUIET_NAN__ 1\n"
		"#define __DBL_MANT_DIG__ 53\n"
		"#define __DBL_DIG__ 15\n"
		"#define __DBL_DECIMAL_DIG__ 17\n"
		"#define __DBL_MIN_EXP__ (-1021)\n"
		"#define __DBL_MIN_10_EXP__ (-307)\n"
		"#define __DBL_MAX_EXP__ 1024\n"
		"#define __DBL_MAX_10_EXP__ 308\n"
		"#define __DBL_MAX__ 1.7976931348623157e+308\n"
		"#define __DBL_NORM_MAX__ 1.7976931348623157e+308\n"
		"#define __DBL_MIN__ 2.2250738585072014e-308\n"
		"#define __DBL_EPSILON__ 2.2204460492503131e-16\n"
		"#define __DBL_DENORM_MIN__ 4.9406564584124654e-324\n"
		"#define __DBL_HAS_DENORM__ 1\n"
		"#define __DBL_HAS_INFINITY__ 1\n"
		"#define __DBL_HAS_QUIET_NAN__ 1\n"
		"#define __LDBL_HAS_DENORM__ 1\n"
		"#define __LDBL_HAS_INFINITY__ 1\n"
		"#define __LDBL_HAS_QUIET_NAN__ 1\n"
		"#define __GCC_ATOMIC_BOOL_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_CHAR_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_CHAR8_T_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_SHORT_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_INT_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_LONG_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_LLONG_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_POINTER_LOCK_FREE 2\n"
		"#define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1\n"
		"#define __asm__ asm\n"
		"#define __asm asm\n"
		"#define __volatile__ volatile\n"
		"#define __inline__ inline\n"
		"#define __inline inline\n";

}

const char* code::predefined_long_reals ( os::system_kind system, os::processor_kind processor ) {

	if ( system == os::system_kind::WINDOWS )
		return
			"#define __SIZEOF_LONG_DOUBLE__ 8\n"
			"#define __DECIMAL_DIG__ 17\n"
			"#define __LDBL_MANT_DIG__ 53\n"
			"#define __LDBL_DIG__ 15\n"
			"#define __LDBL_DECIMAL_DIG__ 17\n"
			"#define __LDBL_MIN_EXP__ (-1021)\n"
			"#define __LDBL_MIN_10_EXP__ (-307)\n"
			"#define __LDBL_MAX_EXP__ 1024\n"
			"#define __LDBL_MAX_10_EXP__ 308\n"
			"#define __LDBL_MAX__ 1.7976931348623157e+308L\n"
			"#define __LDBL_NORM_MAX__ 1.7976931348623157e+308L\n"
			"#define __LDBL_MIN__ 2.2250738585072014e-308L\n"
			"#define __LDBL_EPSILON__ 2.2204460492503131e-16L\n"
			"#define __LDBL_DENORM_MIN__ 4.9406564584124654e-324L\n";

	if ( processor == os::processor_kind::ARM64 )
		return
			"#define __SIZEOF_LONG_DOUBLE__ 16\n"
			"#define __DECIMAL_DIG__ 36\n"
			"#define __LDBL_MANT_DIG__ 113\n"
			"#define __LDBL_DIG__ 33\n"
			"#define __LDBL_DECIMAL_DIG__ 36\n"
			"#define __LDBL_MIN_EXP__ (-16381)\n"
			"#define __LDBL_MIN_10_EXP__ (-4931)\n"
			"#define __LDBL_MAX_EXP__ 16384\n"
			"#define __LDBL_MAX_10_EXP__ 4932\n"
			"#define __LDBL_MAX__ 1.18973149535723176508575932662800702e+4932L\n"
			"#define __LDBL_NORM_MAX__ 1.18973149535723176508575932662800702e+4932L\n"
			"#define __LDBL_MIN__ 3.36210314311209350626267781732175260e-4932L\n"
			"#define __LDBL_EPSILON__ 1.92592994438723585305597794258492732e-34L\n"
			"#define __LDBL_DENORM_MIN__ 6.47517511943802511092443895822764655e-4966L\n";

	return
		"#define __SIZEOF_LONG_DOUBLE__ 16\n"
		"#define __DECIMAL_DIG__ 21\n"
		"#define __LDBL_MANT_DIG__ 64\n"
		"#define __LDBL_DIG__ 18\n"
		"#define __LDBL_DECIMAL_DIG__ 21\n"
		"#define __LDBL_MIN_EXP__ (-16381)\n"
		"#define __LDBL_MIN_10_EXP__ (-4931)\n"
		"#define __LDBL_MAX_EXP__ 16384\n"
		"#define __LDBL_MAX_10_EXP__ 4932\n"
		"#define __LDBL_MAX__ 1.18973149535723176502126385303097021e+4932L\n"
		"#define __LDBL_NORM_MAX__ 1.18973149535723176502126385303097021e+4932L\n"
		"#define __LDBL_MIN__ 3.36210314311209350626267781732175260e-4932L\n"
		"#define __LDBL_EPSILON__ 1.08420217248550443400745280086994171e-19L\n"
		"#define __LDBL_DENORM_MIN__ 3.64519953188247460252840593361941982e-4951L\n"
		"#define __SIZEOF_FLOAT128__ 16\n"
		"#define __SIZEOF_FLOAT80__ 16\n";

}

const char* code::predefined_for ( os::system_kind system, os::processor_kind processor ) {

	if ( processor == os::processor_kind::ARM64 )
		return system == os::system_kind::WINDOWS ? "#define _M_ARM64 1\n" "#define __aarch64__ 1\n" "#define __ARM_NEON 1\n" "#define _ARM64_ 1\n" :
			"#define __aarch64__ 1\n"
			"#define __AARCH64EL__ 1\n"
			"#define __AARCH64_CMODEL_SMALL__ 1\n"
			"#define __ARM_64BIT_STATE 1\n"
			"#define __ARM_ACLE 200\n"
			"#define __ARM_ALIGN_MAX_STACK_PWR 4\n"
			"#define __ARM_ARCH 8\n"
			"#define __ARM_ARCH_8A 1\n"
			"#define __ARM_ARCH_ISA_A64 1\n"
			"#define __ARM_ARCH_PROFILE 'A'\n"
			"#define __ARM_FEATURE_CLZ 1\n"
			"#define __ARM_FEATURE_DIRECTED_ROUNDING 1\n"
			"#define __ARM_FEATURE_DIV 1\n"
			"#define __ARM_FEATURE_FMA 1\n"
			"#define __ARM_FEATURE_LDREX 0xF\n"
			"#define __ARM_FEATURE_NUMERIC_MAXMIN 1\n"
			"#define __ARM_FEATURE_IDIV 1\n"
			"#define __ARM_FEATURE_UNALIGNED 1\n"
			"#define __ARM_FP 0xE\n"
			"#define __ARM_NEON 1\n"
			"#define __ARM_NEON_FP 0xE\n"
			"#define __ARM_PCS_AAPCS64 1\n"
			"#define __ARM_SIZEOF_MINIMAL_ENUM 4\n"
			"#define __ARM_SIZEOF_WCHAR_T 4\n"
			"#define __CHAR_UNSIGNED__ 1\n";

	return
		"#define __x86_64__ 1\n"
		"#define __x86_64 1\n"
		"#define __amd64__ 1\n"
		"#define __amd64 1\n"
		"#define __k8 1\n"
		"#define __k8__ 1\n"
		"#define __code_model_small__ 1\n"
		"#define __FXSR__ 1\n"
		"#define __SSE__ 1\n"
		"#define __SSE2__ 1\n"
		"#define __SSE_MATH__ 1\n"
		"#define __SSE2_MATH__ 1\n";

}

const char* code::predefined_letters ( os::system_kind system, os::processor_kind processor ) {

	bool arm = processor == os::processor_kind::ARM64;

	if ( system == os::system_kind::WINDOWS )
		return arm ? "" : "#define _M_X64 100\n" "#define _M_AMD64 100\n";

	return arm ?
		"#define __WCHAR_TYPE__ unsigned int\n"
		"#define __WCHAR_UNSIGNED__ 1\n"
		"#define __WCHAR_MAX__ 4294967295U\n"
		"#define __WCHAR_MIN__ 0U\n" :
		"#define __WCHAR_TYPE__ int\n"
		"#define __WCHAR_MAX__ 2147483647\n"
		"#define __WCHAR_MIN__ ( -__WCHAR_MAX__ - 1 )\n";

}

const char* code::predefined_on ( os::system_kind system ) {

	if ( system == os::system_kind::LINUX )
		return
			"#define __linux__ 1\n"
			"#define _REENTRANT 1\n"
			"#define __linux 1\n"
			"#define __gnu_linux__ 1\n"
			"#define __GNUC__ 12\n"
			"#define __GNUC_MINOR__ 2\n"
			"#define __GNUC_PATCHLEVEL__ 1\n"
			"#define __unix__ 1\n"
			"#define __VERSION__ \"Lathe\"\n"
			"#define __GXX_ABI_VERSION 1017\n"
			"#define __FINITE_MATH_ONLY__ 0\n"
			"#define __WINT_UNSIGNED__ 1\n"
			"#define __INT8_C_SUFFIX__\n"
			"#define __INT16_C_SUFFIX__\n"
			"#define __INT32_C_SUFFIX__\n"
			"#define __INT64_C_SUFFIX__ L\n"
			"#define __INTMAX_C_SUFFIX__ L\n"
			"#define __UINT8_C_SUFFIX__\n"
			"#define __UINT16_C_SUFFIX__\n"
			"#define __UINT32_C_SUFFIX__ U\n"
			"#define __UINT64_C_SUFFIX__ UL\n"
			"#define __UINTMAX_C_SUFFIX__ UL\n"
			"#define __unix 1\n"
			"#define __ELF__ 1\n"
			"#define __LP64__ 1\n"
			"#define _LP64 1\n"
			"#define __SIZEOF_LONG__ 8\n"
			"#define __SIZEOF_WCHAR_T__ 4\n"
			"#define __INT64_TYPE__ long\n"
			"#define __UINT64_TYPE__ unsigned long\n"
			"#define __SIZE_TYPE__ unsigned long\n"
			"#define __PTRDIFF_TYPE__ long\n"
			"#define __INTPTR_TYPE__ long\n"
			"#define __UINTPTR_TYPE__ unsigned long\n"
			"#define __INT64_MAX__ 9223372036854775807L\n"
			"#define __UINT64_MAX__ 18446744073709551615UL\n"
			"#define __INT_LEAST64_MAX__ 9223372036854775807L\n"
			"#define __UINT_LEAST64_MAX__ 18446744073709551615UL\n"
			"#define __INT_FAST64_MAX__ 9223372036854775807L\n"
			"#define __UINT_FAST64_MAX__ 18446744073709551615UL\n"
			"#define __INTPTR_MAX__ 9223372036854775807L\n"
			"#define __UINTPTR_MAX__ 18446744073709551615UL\n"
			"#define __PTRDIFF_MAX__ 9223372036854775807L\n"
			"#define __SIZEOF_WINT_T__ 4\n"
			"#define __WINT_MAX__ 4294967295U\n"
			"#define __INT_LEAST64_TYPE__ long\n"
			"#define __UINT_LEAST64_TYPE__ unsigned long\n"
			"#define __INT_FAST64_TYPE__ long\n"
			"#define __UINT_FAST64_TYPE__ unsigned long\n"
			"#define __WINT_TYPE__ unsigned int\n"
			"#define __WINT_WIDTH__ 32\n"
			"#define __WINT_MIN__ 0U\n"
			"#define __SCHAR_WIDTH__ 8\n"
			"#define __LONG_WIDTH__ 64\n"
			"#define __LONG_LONG_WIDTH__ 64\n"
			"#define __WCHAR_WIDTH__ 32\n"
			"#define __SIG_ATOMIC_MIN__ ( -__SIG_ATOMIC_MAX__ - 1 )\n"
			"#define __FLT_EVAL_METHOD_TS_18661_3__ 0\n"
			"#define __FLT_IS_IEC_60559__ 1\n"
			"#define __DBL_IS_IEC_60559__ 1\n"
			"#define __LDBL_IS_IEC_60559__ 1\n"
			"#define __INTMAX_TYPE__ long\n"
			"#define __UINTMAX_TYPE__ unsigned long\n"
			"#define __INTMAX_MAX__ 9223372036854775807L\n"
			"#define __UINTMAX_MAX__ 18446744073709551615UL\n"
			"#define __SIZE_MAX__ 18446744073709551615UL\n"
			"#define __LONG_MAX__ 9223372036854775807L\n";

	return
		"#define _WIN32 1\n"
		"#define _WIN64 1\n"
		"#define _MSC_VER 1944\n"
		"#define _MSC_FULL_VER 194435207\n"
		"#define _MSC_BUILD 0\n"
		"#define _MSC_EXTENSIONS 1\n"
		"#define _INTEGRAL_MAX_BITS 64\n"
		"#define _MT 1\n"
		"#define __SIZEOF_LONG__ 4\n"
		"#define __SIZEOF_WCHAR_T__ 2\n"
		"#define __INT64_TYPE__ long long\n"
		"#define __UINT64_TYPE__ unsigned long long\n"
		"#define __SIZE_TYPE__ unsigned long long\n"
		"#define __PTRDIFF_TYPE__ long long\n"
		"#define __INTPTR_TYPE__ long long\n"
		"#define __UINTPTR_TYPE__ unsigned long long\n"
		"#define __WCHAR_TYPE__ unsigned short\n"
		"#define __INT64_MAX__ 9223372036854775807LL\n"
		"#define __UINT64_MAX__ 18446744073709551615ULL\n"
		"#define __INT_LEAST64_MAX__ 9223372036854775807LL\n"
		"#define __UINT_LEAST64_MAX__ 18446744073709551615ULL\n"
		"#define __INT_FAST64_MAX__ 9223372036854775807LL\n"
		"#define __UINT_FAST64_MAX__ 18446744073709551615ULL\n"
		"#define __INTPTR_MAX__ 9223372036854775807LL\n"
		"#define __UINTPTR_MAX__ 18446744073709551615ULL\n"
		"#define __PTRDIFF_MAX__ 9223372036854775807LL\n"
		"#define __SIZEOF_WINT_T__ 2\n"
		"#define __WINT_MAX__ 65535\n"
		"#define __INT_LEAST64_TYPE__ long long\n"
		"#define __UINT_LEAST64_TYPE__ unsigned long long\n"
		"#define __INT_FAST64_TYPE__ long long\n"
		"#define __UINT_FAST64_TYPE__ unsigned long long\n"
		"#define __WINT_TYPE__ unsigned short\n"
		"#define __WINT_WIDTH__ 16\n"
		"#define __LONG_WIDTH__ 32\n"
		"#define __WCHAR_WIDTH__ 16\n"
		"#define __WCHAR_MAX__ 65535\n"
		"#define __INTMAX_TYPE__ long long\n"
		"#define __UINTMAX_TYPE__ unsigned long long\n"
		"#define __INTMAX_MAX__ 9223372036854775807LL\n"
		"#define __UINTMAX_MAX__ 18446744073709551615ULL\n"
		"#define __SIZE_MAX__ 18446744073709551615ULL\n"
		"#define __LONG_MAX__ 2147483647L\n";

}