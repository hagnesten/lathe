#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/compile_front_tests/compile_front_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/back/generate/generate.h"
#include "code/compile/runtime/runtime.h"
#include "code/compile/units/units.h"
#include "os/process/machine/machine.h"
#include "os/threading/threads/threads.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

stock::text tests::back_hex ( const uint8_t* bytes, int32_t count ) {

	stock::writer out;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 )
			out.letter ( ' ' );

		out.hex ( bytes [ i ], 2 );

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

code::machine_instruction tests::back_make ( code::machine_op op, uint8_t size, const code::machine_operand& a, const code::machine_operand& b ) {

	code::machine_instruction made;

	made.op = op;
	made.size = size;
	made.a = a;
	made.b = b;

	return made;

}

code::machine_operand tests::back_index ( int32_t base, int32_t index, uint8_t scale, int64_t displacement, uint8_t size ) {

	code::machine_operand made = code::machine_memory ( base, displacement, size );

	made.index = index;
	made.scale = scale;

	return made;

}

code::machine_operand tests::back_symbol_immediate ( int32_t symbol ) {

	code::machine_operand made = code::machine_immediate ( 0, 4 );

	made.symbol = symbol;

	return made;

}

void tests::encode_matches_the_intel_encodings ( check& report ) {

	using ops = code::machine_op;

	auto reg = [ ] ( int32_t r, uint8_t size ) {

		return code::machine_register ( r, size );

	};

	auto memory = [ ] ( int32_t base, int64_t displacement, uint8_t size ) {

		return code::machine_memory ( base, displacement, size );

	};

	auto immediate = [ ] ( int64_t value, uint8_t size ) {

		return code::machine_immediate ( value, size );

	};

	code::machine_operand none;
	code::machine_instruction set_ne = back_make ( ops::SETCC, 1, reg ( MACHINE_RSI, 1 ), none );
	code::machine_instruction set_e = back_make ( ops::SETCC, 1, reg ( MACHINE_RAX, 1 ), none );
	code::machine_instruction move_ne = back_make ( ops::CMOV, 4, reg ( MACHINE_RAX, 4 ), reg ( MACHINE_RCX, 4 ) );

	set_ne.condition = MACHINE_CC_NE;
	set_e.condition = MACHINE_CC_E;
	move_ne.condition = MACHINE_CC_NE;

	const back_case cases [ ] = {
		{ back_make ( ops::MOV, 8, reg ( MACHINE_RAX, 8 ), reg ( MACHINE_RBX, 8 ) ), "48 89 d8" },
		{ back_make ( ops::MOV, 4, reg ( MACHINE_RAX, 4 ), memory ( MACHINE_RSP, 8, 4 ) ), "8b 44 24 08" },
		{ back_make ( ops::MOV, 8, reg ( MACHINE_R12, 8 ), memory ( MACHINE_R13, 0, 8 ) ), "4d 8b 65 00" },
		{ back_make ( ops::ADD, 8, reg ( MACHINE_RCX, 8 ), immediate ( 5, 8 ) ), "48 83 c1 05" },
		{ back_make ( ops::SUB, 8, reg ( MACHINE_RSP, 8 ), immediate ( 0x200, 8 ) ), "48 81 ec 00 02 00 00" },
		{ back_make ( ops::LEA, 8, reg ( MACHINE_RAX, 8 ), back_index ( MACHINE_RBX, MACHINE_RCX, 4, 16, 8 ) ), "48 8d 44 8b 10" },
		{ back_make ( ops::MOVZX, 4, reg ( MACHINE_RAX, 4 ), reg ( MACHINE_RSI, 1 ) ), "40 0f b6 c6" },
		{ back_make ( ops::MOVSX, 8, reg ( MACHINE_RAX, 8 ), reg ( MACHINE_RCX, 4 ) ), "48 63 c1" },
		{ back_make ( ops::IMUL, 4, reg ( MACHINE_RAX, 4 ), reg ( MACHINE_RCX, 4 ) ), "0f af c1" },
		{ back_make ( ops::EXTEND_AX, 8, reg ( MACHINE_RDX, 8 ), none ), "48 99" },
		{ back_make ( ops::IDIV, 8, reg ( MACHINE_RCX, 8 ), none ), "48 f7 f9" },
		{ back_make ( ops::SHL, 4, reg ( MACHINE_RAX, 4 ), reg ( MACHINE_RCX, 1 ) ), "d3 e0" },
		{ back_make ( ops::SAR, 8, reg ( MACHINE_RDX, 8 ), immediate ( 3, 1 ) ), "48 c1 fa 03" },
		{ set_e, "0f 94 c0" },
		{ set_ne, "40 0f 95 c6" },
		{ move_ne, "0f 45 c1" },
		{ back_make ( ops::MOVSS, 4, reg ( MACHINE_XMM0, 4 ), memory ( MACHINE_RSP, 4, 4 ) ), "f3 0f 10 44 24 04" },
		{ back_make ( ops::MOVSD, 8, memory ( MACHINE_RAX, 0, 8 ), reg ( MACHINE_XMM0 + 9, 8 ) ), "f2 44 0f 11 08" },
		{ back_make ( ops::ADDSS, 4, reg ( MACHINE_XMM0 + 1, 4 ), reg ( MACHINE_XMM0 + 2, 4 ) ), "f3 0f 58 ca" },
		{ back_make ( ops::SQRTSS, 4, reg ( MACHINE_XMM0, 4 ), reg ( MACHINE_XMM0, 4 ) ), "f3 0f 51 c0" },
		{ back_make ( ops::UCOMISD, 8, reg ( MACHINE_XMM0, 8 ), reg ( MACHINE_XMM0 + 1, 8 ) ), "66 0f 2e c1" },
		{ back_make ( ops::CVTSI2SS, 4, reg ( MACHINE_XMM0, 4 ), reg ( MACHINE_RAX, 8 ) ), "f3 48 0f 2a c0" },
		{ back_make ( ops::CVTTSD2SI, 4, reg ( MACHINE_RAX, 4 ), reg ( MACHINE_XMM0 + 2, 8 ) ), "f2 0f 2c c2" },
		{ back_make ( ops::XORPS, 16, reg ( MACHINE_XMM0 + 3, 16 ), reg ( MACHINE_XMM0 + 3, 16 ) ), "0f 57 db" },
		{ back_make ( ops::PUSH, 8, reg ( MACHINE_R12, 8 ), none ), "41 54" },
		{ back_make ( ops::POP, 8, reg ( MACHINE_RBX, 8 ), none ), "5b" },
		{ back_make ( ops::RET, 8, none, none ), "c3" },
		{ back_make ( ops::MOV, 8, reg ( MACHINE_RAX, 8 ), immediate ( 0x123456789ll, 8 ) ), "48 b8 89 67 45 23 01 00 00 00" },
		{ back_make ( ops::MOV, 8, reg ( MACHINE_RAX, 8 ), immediate ( 7, 8 ) ), "b8 07 00 00 00" },
		{ back_make ( ops::MOV, 8, reg ( MACHINE_RCX, 8 ), immediate ( -1, 8 ) ), "48 c7 c1 ff ff ff ff" },
		{ back_make ( ops::MOV, 4, memory ( MACHINE_RBP, -8, 4 ), immediate ( 3, 4 ) ), "c7 45 f8 03 00 00 00" },
		{ back_make ( ops::MOV, 1, memory ( MACHINE_RDI, 0, 1 ), immediate ( 1, 1 ) ), "c6 07 01" },
		{ back_make ( ops::TEST, 1, reg ( MACHINE_RAX, 1 ), reg ( MACHINE_RAX, 1 ) ), "84 c0" },
		{ back_make ( ops::CMP, 4, reg ( MACHINE_R8, 4 ), immediate ( 100, 4 ) ), "41 83 f8 64" },
		{ back_make ( ops::MOVD, 4, reg ( MACHINE_XMM0, 4 ), reg ( MACHINE_RAX, 4 ) ), "66 0f 6e c0" },
		{ back_make ( ops::MOVD, 8, reg ( MACHINE_RAX, 8 ), reg ( MACHINE_XMM0 + 1, 8 ) ), "66 48 0f 7e c8" },
		{ back_make ( ops::NEG, 8, reg ( MACHINE_RAX, 8 ), none ), "48 f7 d8" },
		{ back_make ( ops::NOT, 4, reg ( MACHINE_RCX, 4 ), none ), "f7 d1" },
		{ back_make ( ops::MOVAPS, 16, memory ( MACHINE_RSP, 32, 16 ), reg ( MACHINE_XMM6, 16 ) ), "0f 29 74 24 20" },
		{ back_make ( ops::UD2, 8, none, none ), "0f 0b" },
		{ back_make ( ops::UD2, 8, code::machine_immediate ( 7, 4 ), none ), "b9 07 00 00 00 cd 29" },
		{ back_make ( ops::MOV, 4, reg ( MACHINE_RAX, 4 ), back_index ( -1, MACHINE_RCX, 8, 0x100, 4 ) ), "8b 04 cd 00 01 00 00" },
		{ back_make ( ops::XOR, 8, reg ( MACHINE_R9, 8 ), memory ( MACHINE_R12, 0x80, 8 ) ), "4d 33 8c 24 80 00 00 00" },
		{ back_make ( ops::CMPXCHG, 4, reg ( MACHINE_RDX, 4 ), memory ( MACHINE_RCX, 0, 4 ) ), "f0 0f b1 11" },
		{ back_make ( ops::CMPXCHG, 8, reg ( MACHINE_R8, 8 ), memory ( MACHINE_RCX, 8, 8 ) ), "f0 4c 0f b1 41 08" },
		{ back_make ( ops::CMPXCHG, 1, reg ( MACHINE_RSI, 1 ), memory ( MACHINE_RCX, 0, 1 ) ), "f0 40 0f b0 31" },
		{ back_make ( ops::XADD, 4, reg ( MACHINE_RAX, 4 ), memory ( MACHINE_RCX, 0, 4 ) ), "f0 0f c1 01" },
		{ back_make ( ops::XCHG, 8, reg ( MACHINE_RAX, 8 ), memory ( MACHINE_RCX, 0, 8 ) ), "48 87 01" },
		{ back_make ( ops::XCHG, 2, reg ( MACHINE_RDX, 2 ), memory ( MACHINE_RBX, 0, 2 ) ), "66 87 13" },
		{ back_make ( ops::PAUSE, 8, none, none ), "f3 90" },
		{ back_make ( ops::GS_LOAD, 8, reg ( MACHINE_RAX, 8 ), code::machine_immediate ( 0x58, 4 ) ), "65 48 8b 04 25 58 00 00 00" },
		{ back_make ( ops::GS_LOAD, 8, reg ( MACHINE_R9, 8 ), code::machine_immediate ( 0x58, 4 ) ), "65 4c 8b 0c 25 58 00 00 00" },
		{ back_make ( ops::PROBE, 8, code::machine_immediate ( 0x5000, 4 ), none ), "4c 8d 94 24 00 b0 ff ff 49 89 e3 49 81 eb 00 10 00 00 4d 85 1b 4d 39 d3 75 f1" },
		{ back_make ( ops::FS_LOAD, 8, reg ( MACHINE_RAX, 8 ), code::machine_immediate ( 0, 4 ) ), "64 48 8b 04 25 00 00 00 00" },
		{ back_make ( ops::ADD_SECREL, 8, reg ( MACHINE_RCX, 8 ), back_symbol_immediate ( 3 ) ), "48 81 c1 00 00 00 00" },
		{ back_make ( ops::ADD_SECREL, 8, reg ( MACHINE_R10, 8 ), back_symbol_immediate ( 3 ) ), "49 81 c2 00 00 00 00" },
		{ back_make ( ops::MFENCE, 8, none, none ), "0f ae f0" }
	};

	int32_t passed = 0;
	int32_t total = static_cast < int32_t > ( sizeof ( cases ) / sizeof ( cases [ 0 ] ) );

	for ( const back_case& one : cases ) {

		code::encode_output out;
		bool fine = code::encode_one ( out, one.one, false );
		stock::text got = back_hex ( out.bytes.data ( ), out.bytes.count ( ) );

		if ( fine && got == one.bytes ) {

			passed++;

			continue;

		}

		stock::writer message;

		message.add ( code::machine_op_name ( one.one.op ) ).add ( " gave " ).add ( fine ? got.get ( ) : "nothing" ).add ( " instead of " ).add ( one.bytes );
		report.expect ( false, stock::text ( message.get ( ), message.size ( ) ).get ( ) );

	}

	report.same ( passed, total, "every instruction encodes to the manual's bytes" );

}

void tests::encode_refuses_impossible_operands ( check& report ) {

	code::encode_output out;
	code::machine_operand none;

	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::LEA, 8, code::machine_register ( MACHINE_RAX, 8 ), code::machine_register ( MACHINE_RCX, 8 ) ), false ), "lea needs memory" );
	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::MOV, 4, code::machine_register ( MACHINE_RAX, 4 ), back_index ( MACHINE_RBX, MACHINE_RSP, 2, 0, 4 ) ), false ), "rsp cannot be an index" );
	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::MOV, 8, code::machine_memory ( MACHINE_RAX, 0, 8 ), code::machine_immediate ( 0x1234567890ll, 8 ) ), false ), "a 64-bit immediate cannot go to memory" );
	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::SHL, 4, code::machine_register ( MACHINE_RAX, 4 ), code::machine_register ( MACHINE_RDX, 1 ) ), false ), "a shift count must be in cl" );
	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::PUSH, 8, code::machine_register ( MACHINE_XMM0, 8 ), none ), false ), "push takes no vector register" );
	report.expect ( !code::encode_one ( out, back_make ( code::machine_op::MOV, 8, code::machine_register ( MACHINE_FIRST_VIRTUAL, 8 ), code::machine_register ( MACHINE_RAX, 8 ) ), false ), "a virtual register never reaches the encoder" );

}

bool tests::back_build ( const char* letters, back_program& out, check& report, bool optimize ) {

	code::problems problems;
	code::unit_settings settings;
	stock::writer why;

	settings.system = os::system_now ( );
	settings.optimize = optimize;
	out.unit = stock::create < code::translation > ( );

	stock::writer whole;

	if ( settings.system == os::system_kind::LINUX )
		whole.add ( code::runtime_linux );

	whole.add ( "#line 1\n" ).add ( letters );

	bool translated = code::translate_text ( "test.cpp", whole.get ( ), whole.size ( ), settings, *out.unit, problems );

	if ( !translated ) {

		stock::writer said;

		if ( problems.items.empty ( ) )
			said.add ( "the code stopped without a problem at depth " ).number ( out.unit->depth ).add ( " with " ).number ( out.unit->quiet ).add ( " quiet" );
		else
			said.add ( problems.items [ 0 ].message ).add ( " at line " ).number ( problems.items [ 0 ].line ).add ( ":" ).number ( problems.items [ 0 ].column );

		report.expect ( false, stock::text ( said.get ( ), said.size ( ) ).get ( ) );

		return false;

	}

	bool generated = code::generate_unit ( out.unit->module, out.made, why );

	if ( !report.expect ( generated, why.empty ( ) ? "the code generates" : stock::text ( why.get ( ), why.size ( ) ).get ( ) ) )
		return false;

	why.clear ( );

	bool loaded = code::memory_load ( out.unit->module, out.made, nullptr, 0, out.image, why );

	if ( !report.expect ( loaded, why.empty ( ) ? "the code loads" : stock::text ( why.get ( ), why.size ( ) ).get ( ) ) )
		return false;

	out.fine = true;

	return true;

}

void tests::back_release ( back_program& program ) {

	code::memory_release ( program.image );
	stock::destroy ( program.unit );
	program.unit = nullptr;

}

void* tests::back_function ( const back_program& program, const char* name ) {

	return code::memory_address ( program.image, program.unit->module, name );

}

void tests::generated_integer_code_runs ( check& report ) {

	const char* letters =
		"int add ( int a, int b ) { return a + b * 2; }\n"
		"long long sum ( int n ) { long long s = 0; for ( int i = 0; i < n; i++ ) s += i; return s; }\n"
		"unsigned divide ( unsigned a, unsigned b ) { return a / b + a % b; }\n"
		"int signed_divide ( int a, int b ) { return a / b * 100 + a % b; }\n"
		"int shifts ( int a, int b ) { return ( a << b ) ^ ( a >> 1 ); }\n"
		"unsigned long long mix ( unsigned long long a ) { return ( a * 6364136223846793005ull + 1442695040888963407ull ) >> 3; }\n"
		"bool between ( int x, int low, int high ) { return x >= low && x <= high; }\n"
		"short narrow ( int x ) { return static_cast < short > ( x ); }\n"
		"signed char sign ( int x ) { return static_cast < signed char > ( x ); }\n"
		"unsigned rotate ( unsigned x, unsigned turn ) { return ( x >> turn ) | ( x << ( ( 32u - turn ) & 31u ) ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using two_ints = int32_t ( * ) ( int32_t, int32_t );
		using one_int_long = int64_t ( * ) ( int32_t );
		using two_unsigned = uint32_t ( * ) ( uint32_t, uint32_t );
		using one_wide = uint64_t ( * ) ( uint64_t );
		using three_ints_bool = bool ( * ) ( int32_t, int32_t, int32_t );
		using to_short = int16_t ( * ) ( int32_t );
		using to_char = int8_t ( * ) ( int32_t );

		two_ints add = reinterpret_cast < two_ints > ( back_function ( program, "add(int,int)" ) );
		one_int_long sum = reinterpret_cast < one_int_long > ( back_function ( program, "sum(int)" ) );
		two_unsigned divide = reinterpret_cast < two_unsigned > ( back_function ( program, "divide(unsigned int,unsigned int)" ) );
		two_ints signed_divide = reinterpret_cast < two_ints > ( back_function ( program, "signed_divide(int,int)" ) );
		two_ints shifts = reinterpret_cast < two_ints > ( back_function ( program, "shifts(int,int)" ) );
		one_wide mix = reinterpret_cast < one_wide > ( back_function ( program, "mix(unsigned long long)" ) );
		three_ints_bool between = reinterpret_cast < three_ints_bool > ( back_function ( program, "between(int,int,int)" ) );
		to_short narrow = reinterpret_cast < to_short > ( back_function ( program, "narrow(int)" ) );
		to_char sign = reinterpret_cast < to_char > ( back_function ( program, "sign(int)" ) );
		two_unsigned rotate = reinterpret_cast < two_unsigned > ( back_function ( program, "rotate(unsigned int,unsigned int)" ) );
		int32_t a = -8;
		uint64_t seed = 12345;

		report.same ( add ( 3, 4 ), 11, "add runs" );
		report.same ( sum ( 100 ), 4950, "a loop with a 64-bit total runs" );
		report.same ( divide ( 17, 5 ), 5, "unsigned division and remainder" );
		report.same ( signed_divide ( -17, 5 ), -302, "signed division rounds toward zero" );
		report.same ( shifts ( a, 2 ), ( a << 2 ) ^ ( a >> 1 ), "shifts by a variable count" );
		report.expect ( mix ( seed ) == ( seed * 6364136223846793005ull + 1442695040888963407ull ) >> 3, "64-bit multiply and add wrap like the processor" );
		report.expect ( between ( 5, 1, 10 ) && !between ( 11, 1, 10 ) && !between ( 0, 1, 10 ), "&& short-circuits into a bool" );
		report.same ( narrow ( 70000 ), static_cast < int16_t > ( 70000 ), "a cast to short keeps the low bits" );
		report.same ( sign ( 200 ), static_cast < int8_t > ( 200 ), "a cast to signed char keeps the low bits" );
		report.same ( rotate ( 0x80000001u, 1 ), static_cast < int64_t > ( ( 0x80000001u >> 1 ) | ( 0x80000001u << 31 ) ), "a rotate built from shifts" );

	}

	back_release ( program );

}

void tests::generated_float_code_matches_the_host_bits ( check& report ) {

	const char* letters =
		"float lerp ( float a, float b, float t ) { return a + ( b - a ) * t; }\n"
		"double area ( double r ) { return 3.14159265358979 * r * r; }\n"
		"float root ( float x ) { return __builtin_sqrtf ( x ); }\n"
		"int truncate ( float x ) { return static_cast < int > ( x ); }\n"
		"float widen ( int x, unsigned y ) { return static_cast < float > ( x ) + static_cast < float > ( y ); }\n"
		"double convert ( float x ) { return x; }\n"
		"float big ( unsigned long long v ) { return static_cast < float > ( v ); }\n"
		"unsigned long long back ( double v ) { return static_cast < unsigned long long > ( v ); }\n"
		"bool less ( float a, float b ) { return a < b; }\n"
		"bool same ( double a, double b ) { return a == b; }\n"
		"bool differ ( double a, double b ) { return a != b; }\n"
		"float negate ( float x ) { return -x; }\n"
		"float folded ( ) { return 1.0f / 16777216.0f * 3.0f + 0.1f; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using three_floats = float ( * ) ( float, float, float );
		using one_double = double ( * ) ( double );
		using one_float = float ( * ) ( float );
		using float_to_int = int32_t ( * ) ( float );
		using two_ints_float = float ( * ) ( int32_t, uint32_t );
		using float_to_double = double ( * ) ( float );
		using wide_to_float = float ( * ) ( uint64_t );
		using double_to_wide = uint64_t ( * ) ( double );
		using two_floats_bool = bool ( * ) ( float, float );
		using two_doubles_bool = bool ( * ) ( double, double );
		using no_float = float ( * ) ( );

		three_floats lerp = reinterpret_cast < three_floats > ( back_function ( program, "lerp(float,float,float)" ) );
		one_double area = reinterpret_cast < one_double > ( back_function ( program, "area(double)" ) );
		one_float root = reinterpret_cast < one_float > ( back_function ( program, "root(float)" ) );
		float_to_int truncate = reinterpret_cast < float_to_int > ( back_function ( program, "truncate(float)" ) );
		two_ints_float widen = reinterpret_cast < two_ints_float > ( back_function ( program, "widen(int,unsigned int)" ) );
		float_to_double convert = reinterpret_cast < float_to_double > ( back_function ( program, "convert(float)" ) );
		wide_to_float big = reinterpret_cast < wide_to_float > ( back_function ( program, "big(unsigned long long)" ) );
		double_to_wide back = reinterpret_cast < double_to_wide > ( back_function ( program, "back(double)" ) );
		two_floats_bool less = reinterpret_cast < two_floats_bool > ( back_function ( program, "less(float,float)" ) );
		two_doubles_bool same = reinterpret_cast < two_doubles_bool > ( back_function ( program, "same(double,double)" ) );
		two_doubles_bool differ = reinterpret_cast < two_doubles_bool > ( back_function ( program, "differ(double,double)" ) );
		one_float negate = reinterpret_cast < one_float > ( back_function ( program, "negate(float)" ) );
		no_float folded = reinterpret_cast < no_float > ( back_function ( program, "folded()" ) );
		float x = 0.3f;
		float y = 7.7f;
		float t = 0.123f;
		double r = 2.5;
		uint32_t nan_bits = 0x7FC00000u;
		float nan = 0.0f;
		double nan_wide = 0.0;
		uint64_t nan_wide_bits = 0x7FF8000000000000ull;

		stock::bytes_copy ( &nan, &nan_bits, 4 );
		stock::bytes_copy ( &nan_wide, &nan_wide_bits, 8 );

		float host_lerp = x + ( y - x ) * t;
		float made_lerp = lerp ( x, y, t );
		double host_area = 3.14159265358979 * r * r;
		double made_area = area ( r );
		float host_root = __builtin_sqrtf ( 2.0f );
		float made_root = root ( 2.0f );
		float host_widen = static_cast < float > ( -7 ) + static_cast < float > ( 4000000001u );
		float made_widen = widen ( -7, 4000000001u );
		float host_big = static_cast < float > ( 0xFFFFFFFFFFFFFF01ull );
		float made_big = big ( 0xFFFFFFFFFFFFFF01ull );
		float host_folded = 1.0f / 16777216.0f * 3.0f + 0.1f;
		float made_folded = folded ( );

		report.expect ( stock::bytes_equal ( &host_lerp, &made_lerp, 4 ), "float math has the same bits as the host" );
		report.expect ( stock::bytes_equal ( &host_area, &made_area, 8 ), "double math has the same bits" );
		report.expect ( stock::bytes_equal ( &host_root, &made_root, 4 ), "sqrt is the processor's exact instruction" );
		report.same ( truncate ( -3.99f ), -3, "float to int truncates toward zero" );
		report.expect ( stock::bytes_equal ( &host_widen, &made_widen, 4 ), "int and unsigned convert to float exactly like the host" );
		report.expect ( convert ( 0.1f ) == static_cast < double > ( 0.1f ), "float widens to double" );
		report.expect ( stock::bytes_equal ( &host_big, &made_big, 4 ), "a large unsigned 64-bit value converts with correct rounding" );
		report.expect ( back ( 1.8446744073709550e19 ) == static_cast < uint64_t > ( 1.8446744073709550e19 ) && back ( 12.75 ) == 12, "double converts to unsigned 64-bit above 2^63 too" );
		report.expect ( less ( 1.0f, 2.0f ) && !less ( 2.0f, 1.0f ) && !less ( nan, 1.0f ) && !less ( 1.0f, nan ), "< is false with NaN" );
		report.expect ( same ( 0.5, 0.5 ) && !same ( nan_wide, nan_wide ) && differ ( nan_wide, nan_wide ) && !differ ( 2.0, 2.0 ), "== and != treat NaN as the language says" );
		report.expect ( negate ( 0.0f ) == 0.0f && 1.0f / negate ( 0.0f ) < 0.0f && negate ( 3.0f ) == -3.0f, "negation flips the sign bit, even of zero" );
		report.expect ( stock::bytes_equal ( &host_folded, &made_folded, 4 ), "folded float constants keep float precision" );

	}

	back_release ( program );

}

void tests::generated_code_passes_and_returns_by_the_windows_rules ( check& report ) {

	const char* letters =
		"double many ( int a, double b, float c, long long d, int e, double f, char g ) { return a + b * c - d / 2 + e * f + g; }\n"
		"struct pair { int x = 0; int y = 0; };\n"
		"pair make ( int x, int y ) { pair p; p.x = x; p.y = y; return p; }\n"
		"struct big { double a = 1.0; double b = 2.0; double c = 3.0; };\n"
		"big build ( double s ) { big made; made.a *= s; made.b *= s; made.c *= s; return made; }\n"
		"double total ( big value ) { return value.a + value.b + value.c; }\n"
		"int sum_pair ( pair p ) { return p.x + p.y; }\n"
		"double chain ( double s ) { return total ( build ( s ) ) + sum_pair ( make ( 3, 4 ) ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using seven = double ( * ) ( int32_t, double, float, int64_t, int32_t, double, char );
		using maker = back_pair ( * ) ( int32_t, int32_t );
		using builder = back_big ( * ) ( double );
		using taker = double ( * ) ( back_big );
		using pair_taker = int32_t ( * ) ( back_pair );
		using chained = double ( * ) ( double );

		seven many = reinterpret_cast < seven > ( back_function ( program, "many(int,double,float,long long,int,double,char)" ) );
		maker make = reinterpret_cast < maker > ( back_function ( program, "make(int,int)" ) );
		builder build = reinterpret_cast < builder > ( back_function ( program, "build(double)" ) );
		taker total = reinterpret_cast < taker > ( back_function ( program, "total(big)" ) );
		pair_taker sum_pair = reinterpret_cast < pair_taker > ( back_function ( program, "sum_pair(pair)" ) );
		chained chain = reinterpret_cast < chained > ( back_function ( program, "chain(double)" ) );
		double host = 3 + 1.5 * 2.25f - 1001ll / 2 + 7 * 0.25 + 'x';
		back_pair made = make ( 5, -6 );
		back_big built = build ( 2.0 );
		back_big given;
		back_pair parts;

		given.a = 0.5;
		parts.x = 40;
		parts.y = 2;

		report.expect ( many ( 3, 1.5, 2.25f, 1001ll, 7, 0.25, 'x' ) == host, "seven arguments, four in registers and three on the stack" );
		report.expect ( made.x == 5 && made.y == -6, "an 8-byte struct comes back in rax" );
		report.expect ( built.a == 2.0 && built.b == 4.0 && built.c == 6.0, "a 24-byte struct comes back through a hidden pointer" );
		report.expect ( total ( given ) == 5.5, "a 24-byte struct is passed by a pointer to a copy" );
		report.same ( sum_pair ( parts ), 42, "an 8-byte struct is passed in a register" );
		report.expect ( chain ( 1.0 ) == 13.0, "the same rules hold between generated functions" );

	}

	back_release ( program );

}

void tests::generated_code_handles_control_flow_and_lambdas ( check& report ) {

	const char* letters =
		"int pick ( int x ) { switch ( x ) { case 1: return 10; case 2: case 3: return 20; default: return -1; } }\n"
		"int loops ( int n ) { int total = 0; int i = 0; while ( true ) { if ( i >= n ) break; i++; if ( i % 3 == 0 ) continue; total += i; } do { total--; } while ( total > 100 ); return total; }\n"
		"int lambda_use ( int k ) { int base = 10; auto f = [ & ] ( int x ) { return x + base + k; }; auto g = [ base ] ( int x ) { return x * base; }; return f ( 5 ) + g ( 2 ); }\n"
		"int ternary ( int a, int b ) { return a > b ? a - b : b - a; }\n"
		"struct point { float x = 1.0f; float y = 2.0f; };\n"
		"float length ( ) { point p; p.x = 3.0f; return p.x * p.x + p.y * p.y; }\n"
		"int nested ( int n ) { int count = 0; for ( int i = 0; i < n; i++ ) for ( int j = 0; j < i; j++ ) if ( ( i + j ) % 2 == 0 ) count++; return count; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );
		using two_ints = int32_t ( * ) ( int32_t, int32_t );
		using no_float = float ( * ) ( );

		one_int pick = reinterpret_cast < one_int > ( back_function ( program, "pick(int)" ) );
		one_int loops = reinterpret_cast < one_int > ( back_function ( program, "loops(int)" ) );
		one_int lambda_use = reinterpret_cast < one_int > ( back_function ( program, "lambda_use(int)" ) );
		two_ints ternary = reinterpret_cast < two_ints > ( back_function ( program, "ternary(int,int)" ) );
		no_float length = reinterpret_cast < no_float > ( back_function ( program, "length()" ) );
		one_int nested = reinterpret_cast < one_int > ( back_function ( program, "nested(int)" ) );
		int32_t count = 0;

		for ( int32_t i = 0; i < 20; i++ )
			for ( int32_t j = 0; j < i; j++ )
				if ( ( i + j ) % 2 == 0 )
					count++;

		report.expect ( pick ( 1 ) == 10 && pick ( 2 ) == 20 && pick ( 3 ) == 20 && pick ( 9 ) == -1, "switch with fall-through and a default" );
		report.same ( loops ( 10 ), 36, "while, break, continue and do while" );
		report.same ( lambda_use ( 1 ), 36, "lambdas capture by reference and by value" );
		report.expect ( ternary ( 7, 2 ) == 5 && ternary ( 2, 7 ) == 5, "?: picks a side" );
		report.expect ( length ( ) == 13.0f, "default member initializers run" );
		report.same ( nested ( 20 ), count, "nested loops" );

	}

	back_release ( program );

}

void tests::generated_code_keeps_values_across_calls_and_spills ( check& report ) {

	stock::writer text;

	text.add ( "int add ( int a, int b ) { return a + b; }\nint spill ( int a ) {\n" );

	for ( int32_t i = 0; i < 28; i++ )
		text.add ( "\tint v" ).number ( i ).add ( " = a * " ).number ( i + 3 ).add ( " + " ).number ( i ).add ( ";\n" );

	text.add ( "\tint r = add ( v0, v1 );\n\treturn r" );

	for ( int32_t i = 0; i < 28; i++ )
		text.add ( " + v" ).number ( i );

	text.add ( ";\n}\n" );
	text.seal ( );

	back_program program;

	if ( back_build ( text.get ( ), program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int spill = reinterpret_cast < one_int > ( back_function ( program, "spill(int)" ) );
		int32_t a = 5;
		int32_t total = ( a * 3 + 0 ) + ( a * 4 + 1 );

		for ( int32_t i = 0; i < 28; i++ )
			total += a * ( i + 3 ) + i;

		report.same ( spill ( a ), total, "28 values live across a call keep their values" );

	}

	back_release ( program );

}

void tests::generated_code_keeps_floats_and_saved_registers_across_calls ( check& report ) {

	const char* letters =
		"inline float clamp ( float v, float low, float high ) { return v < low ? low : v > high ? high : v; }\n"
		"float spread ( float a, float b, float c, float d ) { float x = clamp ( a, -1.0f, 1.0f ); float y = clamp ( b, -1.0f, 1.0f ); float z = clamp ( c, -1.0f, 1.0f ); float w = clamp ( d, -1.0f, 1.0f ); return x * 1000.0f + y * 100.0f + z * 10.0f + w; }\n"
		"struct block { int values [ 80 ] = { }; };\n"
		"int copies ( const block& from, int n ) { block a = from; block b = a; int total = n; for ( int i = 0; i < 80; i++ ) total += a.values [ i ] + b.values [ i ]; return total; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using four_floats = float ( * ) ( float, float, float, float );
		using block_int = int32_t ( * ) ( const int32_t*, int32_t );

		four_floats spread = reinterpret_cast < four_floats > ( back_function ( program, "spread(float,float,float,float)" ) );
		block_int copies = reinterpret_cast < block_int > ( back_function ( program, "copies(const block&,int)" ) );
		int32_t values [ 80 ];
		int32_t total = 7;
		bool saved = false;

		for ( int32_t i = 0; i < 80; i++ ) {

			values [ i ] = i * 3 - 50;
			total += 2 * values [ i ];

		}

		for ( const code::generated_function& one : program.made.functions ) {

			if ( program.unit->module.symbols [ one.symbol ].shown != "copies(const block&,int)" )
				continue;

			bool rsi = false;
			bool rdi = false;

			for ( int32_t i = 0; i < one.code.prologue && i < one.code.bytes.count ( ); i++ ) {

				rsi = rsi || one.code.bytes [ i ] == 0x56;
				rdi = rdi || one.code.bytes [ i ] == 0x57;

			}

			saved = rsi && rdi;

		}

		report.expect ( spread ( 0.5f, -2.0f, 3.0f, 0.25f ) == 410.25f, "floats kept across calls are not left in xmm1 to xmm5, which calls may change" );
		report.same ( copies ( values, 7 ), total, "large copies run" );
		report.expect ( saved == ( program.unit->module.system == os::system_kind::WINDOWS ), "a function that copies with rsi and rdi saves them only by the Windows rules" );

	}

	back_release ( program );

}

void tests::generated_code_guards_stack_arrays ( check& report ) {

	const char* letters = "int array_sum ( int extra ) { int values [ 5 ] = { 1, 2, 3, 4, 5 }; int s = extra; for ( int v : values ) s += v; return s; }\nint plain ( int x ) { return x + 1; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using one_int = int32_t ( * ) ( int32_t );

		one_int array_sum = reinterpret_cast < one_int > ( back_function ( program, "array_sum(int)" ) );
		int32_t cookie = program.made.cookie_symbol;
		bool guarded = false;
		bool plain_guarded = false;

		for ( const code::generated_function& one : program.made.functions ) {

			bool uses = false;

			for ( const code::assembled_relocation& moved : one.code.relocations )
				uses = uses || moved.symbol == cookie;

			if ( program.unit->module.symbols [ one.symbol ].shown == "array_sum(int)" )
				guarded = uses;
			else
				plain_guarded = plain_guarded || uses;

		}


		bool windows = program.unit->module.system == os::system_kind::WINDOWS;

		report.expect ( windows == ( cookie >= 0 && guarded ), "a function with an array on the stack checks a cookie on Windows" );
		report.expect ( !plain_guarded, "a function without arrays does not" );
		report.same ( array_sum ( 10 ), 25, "and runs as written" );

	}

	back_release ( program );

}

uint32_t tests::back_word ( const stock::list < uint8_t >& bytes, int32_t at ) {

	if ( at < 0 || at + 4 > bytes.count ( ) )
		return 0xFFFFFFFFu;

	return static_cast < uint32_t > ( bytes [ at ] ) | ( static_cast < uint32_t > ( bytes [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ at + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ at + 3 ] ) << 24 );

}

void tests::large_frames_touch_every_page ( check& report ) {

	const char* letters =
		"int small ( int k ) { volatile char block [ 20000 ]; block [ 0 ] = 1; block [ 19999 ] = 2; return block [ 0 ] + block [ 19999 ] + k; }\n"
		"int large ( int k ) { volatile char block [ 600000 ]; block [ 0 ] = 3; block [ 599999 ] = 4; return block [ 0 ] + block [ 599999 ] + small ( k ); }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		conform_race race;
		os::thread fresh;

		race.run = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "large(int)" ) );
		race.argument = 32;

		if ( report.expect ( race.run && fresh.start ( conform_race_entry, &race ) && fresh.join ( ), "a thread whose stack is new runs it" ) )
			report.same ( race.result, 42, "and both ends of both blocks are there" );

	}

	back_release ( program );

}

void tests::too_large_objects_and_frames_are_refused ( check& report ) {

	conform_refused ( "void f ( ) {\n int block [ 268435457 ];\n}\n", "this type is too large", 2, 6, report );
	conform_refused ( "struct s { char part [ 1024 ]; };\ns all [ 1048577 ];\n", "this type is too large", 2, 3, report );

	const char* letters =
		"int g ( ) { return 1; }\n"
		"int f ( int k ) {\n"
		" volatile char a [ 1073741824 ];\n"
		" volatile char b [ 1073741824 ];\n"
		" a [ k ] = 1;\n"
		" b [ k ] = 2;\n"
		" return a [ k ] + b [ k ];\n"
		"}\n";
	code::unit_settings settings;
	code::coff_object object;
	code::problems problems;
	bool made = code::units_compile_text ( "test.cpp", letters, stock::length ( letters ), settings, object, problems );

	report.expect ( !made && problems.items.count ( ) == 1 && problems.items [ 0 ].line == 2 && problems.items [ 0 ].message.find ( "f(int): its local variables take more than 2 GB" ) >= 0, "two blocks of 1 GB each are more than a frame can hold" );

}

void tests::assemble_maps_calls_to_landing_pads ( check& report ) {

	code::ir_module module;
	int32_t self = code::ir_symbol_add ( module, "guarded", 7, code::ir_symbol_kind::FUNCTION );
	int32_t callee = code::ir_symbol_add ( module, "may_throw", 9, code::ir_symbol_kind::FUNCTION );
	int32_t handler = code::ir_symbol_add ( module, "frame_handler", 13, code::ir_symbol_kind::FUNCTION );
	code::ir_function& made = module.functions.emplace ( );

	module.symbols [ self ].defined = true;
	module.symbols [ self ].function = 0;
	made.symbol = self;
	made.result = code::ir_type::I32;
	made.parameters.push ( code::ir_type::I32 );
	made.entry = code::ir_block_add ( made );

	int32_t first = code::ir_block_add ( made );
	int32_t second = code::ir_block_add ( made );
	int32_t pad = code::ir_block_add ( made );

	code::ir_block_enter ( made, made.entry );

	int32_t given = code::ir_parameter ( made, 0 );
	int32_t kept = code::ir_slot ( made, 4, 4 );
	int32_t caught = code::ir_slot ( made, 8, 8 );

	made.values [ caught ].flags |= IR_VOLATILE;
	made.exception_slot = caught;
	made.handler = handler;
	made.catches.push ( { callee, IR_CATCH_CONST, 7 } );
	made.pads.push ( { pad, 0, 1 } );
	code::ir_store ( made, kept, given );

	int32_t call = code::ir_call ( made, code::ir_type::I32, -1, callee, &given, 1 );

	made.values [ call ].flags |= IR_INVOKE;
	made.values [ call ].extra = pad;
	code::ir_jump ( made, first );
	code::ir_block_enter ( made, first );

	int32_t more = code::ir_add ( made, code::ir_op::ADD, code::ir_type::I32, call, code::ir_constant ( made, code::ir_type::I32, 1 ) );

	code::ir_store ( made, kept, more );

	int32_t again = code::ir_call ( made, code::ir_type::I32, -1, callee, &more, 1 );

	made.values [ again ].flags |= IR_INVOKE;
	made.values [ again ].extra = pad;
	code::ir_jump ( made, second );
	code::ir_block_enter ( made, second );
	code::ir_return ( made, again );
	code::ir_block_enter ( made, pad );

	int32_t seen = code::ir_load ( made, code::ir_type::I32, kept );

	code::ir_load ( made, code::ir_type::I64, caught );
	code::ir_return ( made, code::ir_add ( made, code::ir_op::ADD, code::ir_type::I32, seen, code::ir_constant ( made, code::ir_type::I32, 100 ) ) );

	int32_t next [ 2 ];
	int32_t count = 0;

	code::ir_successors ( made, made.entry, next, count );
	report.expect ( count == 2 && next [ 0 ] == first && next [ 1 ] == pad, "a call that may throw ends its block, which leads both to the code after it and to its landing pad" );

	code::generated_function out;
	stock::writer why;

	if ( !report.expect ( code::generate_function ( module, 0, -1, out, why ), why.empty ( ) ? "the function generates" : stock::text ( why.get ( ), why.size ( ) ).get ( ) ) )
		return;

	const code::ir_function& done = module.functions [ 0 ];
	bool kept_slot = done.values [ caught ].op == code::ir_op::SLOT;
	int32_t phis = 0;

	for ( int32_t at : done.blocks [ pad ].code )
		phis += done.values [ at ].op == code::ir_op::PHI ? 1 : 0;

	report.expect ( kept_slot && phis == 1, "the slot the handler writes stays in memory, and a local changed between the two calls meets at the landing pad as a phi" );

	const code::assembled_function& built = out.code;
	bool calls = built.landing.count ( ) == 6;
	bool pads = calls;

	for ( int32_t i = 0; calls && i < 6; i += 3 ) {

		int32_t back = built.landing [ i ];

		calls = back >= 5 && back <= built.bytes.count ( ) && built.bytes [ back - 5 ] == 0xE8;
		pads = pads && built.landing [ i + 1 ] > 0 && built.landing [ i + 1 ] < built.bytes.count ( ) && built.landing [ i + 1 ] != back;

	}

	report.expect ( calls, "each call that may throw is found by the address it returns to" );
	report.expect ( pads && built.landing [ 1 ] != built.landing [ 4 ], "and leads to its own copies of the phi before the shared landing pad" );

	int32_t codes = built.unwind.count ( ) > 2 ? built.unwind [ 2 ] : 0;
	int32_t at = 4 + ( ( codes + 1 ) / 2 ) * 4;
	bool header = built.unwind.count ( ) > 0 && built.unwind [ 0 ] == ( ASSEMBLE_UNWIND_VERSION | ( ( ASSEMBLE_EXCEPTION_HANDLER | ASSEMBLE_UNWIND_HANDLER ) << 3 ) ) && built.unwind [ 3 ] == MACHINE_RBP && built.unwind_relocations.count ( ) == 2 && built.unwind_relocations [ 0 ].symbol == handler && built.unwind_relocations [ 0 ].offset == at;
	bool data = back_word ( built.unwind, at + 4 ) == static_cast < uint32_t > ( built.exception_offset ) && back_word ( built.unwind, at + 8 ) == built.outgoing && back_word ( built.unwind, at + 12 ) == 2;

	for ( int32_t i = 0; data && i < 2; i++ )
		data = back_word ( built.unwind, at + 16 + i * 16 ) == static_cast < uint32_t > ( built.landing [ i * 3 ] ) && back_word ( built.unwind, at + 20 + i * 16 ) == static_cast < uint32_t > ( built.landing [ i * 3 + 1 ] ) && back_word ( built.unwind, at + 24 + i * 16 ) == 0 && back_word ( built.unwind, at + 28 + i * 16 ) == 1;

	data = data && built.unwind_relocations [ 1 ].symbol == callee && built.unwind_relocations [ 1 ].offset == at + 48 && back_word ( built.unwind, at + 52 ) == IR_CATCH_CONST && back_word ( built.unwind, at + 56 ) == 7;

	report.expect ( header, "the unwind information names the frame register, and a language handler of both passes after its unwind codes" );
	report.expect ( data && built.exception_offset >= 0, "the handler's data holds the frame offset the handler writes the exception to and each return address with its landing pad and what that catches" );

	code::generated_function quiet;

	code::assemble_handler ( done, quiet.code );
	report.expect ( quiet.code.unwind.empty ( ) && quiet.code.unwind_relocations.empty ( ), "a function without landing pads gets no handler" );

}

void tests::only_reached_functions_are_generated ( check& report ) {

	const char* letters =
		"extern \"C\" void* memcpy ( void*, const void*, unsigned long long );\n"
		"inline int unasked ( ) { return 1; }\n"
		"static int lonely ( ) { return 2; }\n"
		"constexpr int early ( int x ) { int from = x; int to = 0; __builtin_memcpy ( &to, &from, 4 ); return to; }\n"
		"static_assert ( early ( 3 ) == 3 );\n"
		"inline int third ( ) { return 4; }\n"
		"inline int second ( ) { return third ( ); }\n"
		"inline int pointed ( ) { return 5; }\n"
		"int ( *table [ 1 ] ) ( ) = { pointed };\n"
		"struct shape { virtual int sides ( ) { return 6; } };\n"
		"__attribute__ ( ( used ) ) inline int marked ( ) { return 7; }\n"
		"__declspec ( dllexport ) inline int given ( ) { return 8; }\n"
		"template < class t > int made ( t x ) { return x + 9; }\n"
		"template int made < int > ( int );\n"
		"int start ( ) { shape one; shape* p = &one; return second ( ) + p->sides ( ) + made ( 'a' ); }\n";
	const char* wanted [ 9 ] = { "start()", "pointed()", "shape::sides()", "marked()", "given()", "made<int>(int)", "second()", "third()", "made<char>(char)" };

	for ( int32_t level = 0; level < 2; level++ ) {

		code::translation* unit = stock::create < code::translation > ( );
		code::unit_settings settings;
		code::problems problems;
		code::generated_unit made;
		stock::writer why;
		bool optimize = level != 0;
		int32_t count = optimize ? 6 : 9;
		int32_t found = 0;

		settings.optimize = optimize;
		report.expect ( code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, *unit, problems ) && code::generate_unit ( unit->module, made, why ), "the unit is read and generated" );

		for ( const code::generated_function& one : made.functions )
			for ( int32_t i = 0; i < count; i++ )
				found += unit->module.symbols [ one.symbol ].shown == wanted [ i ] ? 1 : 0;

		report.same ( found, count, optimize ? "optimized, what the unit exports, keeps, points to or calls through a table is still generated" : "what the unit exports, keeps or refers to is generated" );
		report.same ( made.functions.count ( ), count, optimize ? "and functions that took the place of every call to them are not" : "inline, static and compile-time functions nothing refers to are not" );
		stock::destroy ( unit );

	}

}

void tests::volatile_objects_are_read_every_time ( check& report ) {

	const back_access_case cases [ 11 ] = {
		{ "int f ( ) { int x = 1; x = 2; return x + x; }", 0, 0 },
		{ "int f ( ) { volatile int x = 1; x = 2; return x + x; }", 2, 2 },
		{ "int f ( volatile int x ) { return x; }", 1, 1 },
		{ "void f ( volatile int* p ) { *p; ( void ) *p; *p, *p; }", 4, 0 },
		{ "void f ( int* p ) { *p; ( void ) *p; *p, *p; }", 0, 0 },
		{ "void f ( volatile int* p ) { for ( *p; *p; *p ) { } }", 3, 0 },
		{ "struct s { volatile int a; int b; }; void f ( s* p ) { p->a; p->b; }", 1, 0 },
		{ "struct s { volatile unsigned a : 3; }; void f ( s* p ) { p->a; }", 1, 0 },
		{ "int f ( ) { const volatile int x = 4; return x; }", 1, 1 },
		{ "void f ( volatile int* p ) { *p = 1; ++*p; ( *p )++; }", 2, 3 },
		{ "volatile int& g ( ); void f ( ) { g ( ); }", 0, 0 }
	};

	for ( const back_access_case& one : cases ) {

		code::translation* unit = stock::create < code::translation > ( stock::memory_tag::CODE );
		code::problems problems;
		code::generated_function out;
		stock::writer why;
		int32_t loads = 0;
		int32_t stores = 0;

		if ( report.expect ( front_translate ( one.letters, *unit, problems ), front_first_problem ( problems ).get ( ) ) && report.expect ( code::generate_function ( unit->module, 0, -1, out, why ), one.letters ) ) {

			const code::ir_function& made = unit->module.functions [ 0 ];

			for ( const code::ir_block& block : made.blocks )
				for ( int32_t at : block.code ) {

					loads += made.values [ at ].op == code::ir_op::LOAD ? 1 : 0;
					stores += made.values [ at ].op == code::ir_op::STORE ? 1 : 0;

				}

			report.expect ( loads == one.loads && stores == one.stores, one.letters );

		}

		stock::destroy ( unit );

	}
	conform_refused ( "constexpr int f ( ) { volatile int x = 1; return x; }\nstatic_assert ( f ( ) == 1 );\n", "expected an integer constant; evaluating the call reads a volatile object", 2, 17, report );

}

void tests::generated_code_fails_fast ( check& report ) {

	const char* letters =
		"#if __has_builtin ( __fastfail )\n"
		"void stop ( int x ) {\n\tif ( x > 3 )\n\t\t__fastfail ( 7 );\n}\n"
		"#endif\n";
	code::translation* unit = stock::create < code::translation > ( );
	code::problems problems;
	code::unit_settings settings;
	code::generated_unit made;
	stock::writer why;
	bool translated = code::translate_text ( "test.cpp", letters, stock::length ( letters ), settings, *unit, problems );
	bool generated = translated && code::generate_unit ( unit->module, made, why );
	bool found = false;
	const uint8_t wanted [ 7 ] = { 0xB9, 0x07, 0x00, 0x00, 0x00, 0xCD, 0x29 };

	for ( const code::generated_function& one : made.functions )
		for ( int32_t i = 0; i + 7 <= one.code.bytes.count ( ) && !found; i++ )
			found = stock::bytes_equal ( one.code.bytes.data ( ) + i, wanted, 7 );

	report.expect ( generated && made.functions.count ( ) == 1, "__has_builtin knows __fastfail and the function compiles" );
	report.expect ( found, "__fastfail ( 7 ) ends the process at once with int 0x29 and its code in ecx" );
	stock::destroy ( unit );

}

void tests::compile_back_tests ( suite& into ) {

	into.add ( "encode_matches_the_intel_encodings", encode_matches_the_intel_encodings );
	into.add ( "encode_refuses_impossible_operands", encode_refuses_impossible_operands );
	into.add ( "generated_integer_code_runs", generated_integer_code_runs );
	into.add ( "generated_float_code_matches_the_host_bits", generated_float_code_matches_the_host_bits );
	into.add ( "generated_code_passes_and_returns_by_the_windows_rules", generated_code_passes_and_returns_by_the_windows_rules );
	into.add ( "generated_code_handles_control_flow_and_lambdas", generated_code_handles_control_flow_and_lambdas );
	into.add ( "generated_code_keeps_values_across_calls_and_spills", generated_code_keeps_values_across_calls_and_spills );
	into.add ( "generated_code_keeps_floats_and_saved_registers_across_calls", generated_code_keeps_floats_and_saved_registers_across_calls );
	into.add ( "generated_code_guards_stack_arrays", generated_code_guards_stack_arrays );
	into.add ( "large_frames_touch_every_page", large_frames_touch_every_page );
	into.add ( "too_large_objects_and_frames_are_refused", too_large_objects_and_frames_are_refused );
	into.add ( "assemble_maps_calls_to_landing_pads", assemble_maps_calls_to_landing_pads );
	into.add ( "only_reached_functions_are_generated", only_reached_functions_are_generated );
	into.add ( "volatile_objects_are_read_every_time", volatile_objects_are_read_every_time );
	into.add ( "generated_code_fails_fast", generated_code_fails_fast );

}