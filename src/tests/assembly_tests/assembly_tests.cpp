#include "tests/assembly_tests/assembly_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"
#include "code/compile/back/listing/listing.h"

void tests::assembly_lines_become_the_manuals_bytes ( check& report ) {

	const assembly_case cases [ ] = {
		{ "movq %rax, %rbx", "48 89 c3" },
		{ "movl $5, 4(%rsp)", "c7 44 24 04 05 00 00 00" },
		{ "movabsq $0x123456789, %rcx", "48 b9 89 67 45 23 01 00 00 00" },
		{ "movb $7, (%rdi)", "c6 07 07" },
		{ "addq $16, %rsp", "48 83 c4 10" },
		{ "adcl %edx, (%r8,%r9,4)", "43 11 14 88" },
		{ "cmpw $-1, %ax", "66 83 f8 ff" },
		{ "testb $1, %cl", "f6 c1 01" },
		{ "lea (%rcx,%rdx), %rax", "48 8d 04 11" },
		{ "imulq $100, %rbx, %rbx", "48 6b db 64" },
		{ "negl (%rdx)", "f7 1a" },
		{ "rolw $8, %ax", "66 c1 c0 08" },
		{ "shrq %cl, %r10", "49 d3 ea" },
		{ "sall %eax", "d1 e0" },
		{ "bsfq %rdx, %rax", "48 0f bc c2" },
		{ "bswapl %r9d", "41 0f c9" },
		{ "xchgq %rax, 8(%rcx)", "48 87 41 08" },
		{ "lock cmpxchgq %rdx, (%rcx)", "f0 48 0f b1 11" },
		{ "lock; xaddl %eax, (%r12)", "f0 41 0f c1 04 24" },
		{ "movzbl %sil, %eax", "40 0f b6 c6" },
		{ "movslq %ecx, %rdx", "48 63 d1" },
		{ "movswl (%rax), %ecx", "0f bf 08" },
		{ "setne %dl", "0f 95 c2" },
		{ "cmovgeq (%rax), %rcx", "48 0f 4d 08" },
		{ "pushq %r12", "41 54" },
		{ "popq %rbx", "5b" },
		{ "push $64", "6a 40" },
		{ "push $256", "68 00 01 00 00" },
		{ "call *%rax", "ff d0" },
		{ "jmp *16(%rcx)", "ff 61 10" },
		{ "movq %gs:0x30, %rax", "65 48 8b 04 25 30 00 00 00" },
		{ "movl %fs:(%rdx), %eax", "64 8b 02" },
		{ "movl (%ecx), %eax", "67 8b 01" },
		{ "incw 2(,%rdx,8)", "66 ff 04 d5 02 00 00 00" },
		{ "rep stosq", "f3 48 ab" },
		{ "cqto", "48 99" },
		{ "retq", "c3" },
		{ "pushfq", "9c" },
		{ "movsl", "a5" },
		{ "rdtscp", "0f 01 f9" },
		{ "mfence", "0f ae f0" },
		{ "movups %xmm6, 512(%rdx)", "0f 11 b2 00 02 00 00" },
		{ "movaps 16(%rsp), %xmm15", "44 0f 28 7c 24 10" },
		{ "movaps %xmm1, %xmm2", "0f 28 d1" },
		{ ".byte 0xf4, 1", "f4 01" },
		{ "1: decl %ecx; jnz 1b", "ff c9 75 fc" },
		{ "jmp 2f\n\tnop\n2: ret\n", "eb 01 90 c3" }
	};

	for ( const assembly_case& one : cases ) {

		code::ir_module module;
		code::encode_output out;
		stock::writer why;
		bool fine = code::listing_assemble ( module, stock::text ( one.letters ), { }, false, out, why );
		stock::text got = back_hex ( out.bytes.data ( ), out.bytes.count ( ) );
		stock::writer message;

		message.add ( one.letters ).add ( " gave " ).add ( fine ? got : why.take ( ) ).add ( " instead of " ).add ( one.bytes );
		report.expect ( fine && got == one.bytes, message.get ( ) );

	}

	code::ir_module module;
	code::encode_output out;
	stock::writer letters;
	stock::writer why;

	letters.add ( "je 1f\n" );

	for ( int32_t i = 0; i < 128; i++ )
		letters.add ( "nop\n" );

	letters.add ( "1:" );

	bool fine = code::listing_assemble ( module, letters.take ( ), { }, false, out, why );

	report.expect ( fine && out.bytes.count ( ) == 134 && back_hex ( out.bytes.data ( ), 7 ) == "0f 84 80 00 00 00 90", "a jump over 128 bytes takes the long form" );

}

void tests::assembly_lines_that_make_no_sense_are_refused ( check& report ) {

	const assembly_case cases [ ] = {
		{ "movq %eax, %rbx", "cannot assemble movq %eax, %rbx" },
		{ "movl (%rax), (%rcx)", "cannot assemble movl (%rax), (%rcx)" },
		{ "incl", "cannot assemble incl" },
		{ "inc (%rax)", "cannot assemble inc (%rax)" },
		{ "movl (%rax,%rsp), %ecx", "cannot assemble movl (%rax,%rsp), %ecx" },
		{ "movl (%rax,%rcx,3), %ecx", "cannot assemble movl (%rax,%rcx,3), %ecx" },
		{ "movl $5, %eax trailing", "cannot assemble movl $5, %eax trailing" },
		{ "nop\n\tfrobnicate %rax", "cannot assemble frobnicate %rax" },
		{ "mov %xmm0, %xmm1", "cannot assemble mov %xmm0, %xmm1" },
		{ "movups %rax, %xmm1", "cannot assemble movups %rax, %xmm1" },
		{ "movups %xmm16, (%rax)", "cannot assemble movups %xmm16, (%rax)" },
		{ "movl (%xmm0), %eax", "cannot assemble movl (%xmm0), %eax" },
		{ "jmp 3f; 2: ret", "no label for the jump to 3f" }
	};

	for ( const assembly_case& one : cases ) {

		code::ir_module module;
		code::encode_output out;
		stock::writer why;
		bool fine = code::listing_assemble ( module, stock::text ( one.letters ), { }, false, out, why );

		report.expect ( !fine && stock::text ( why.get ( ) ) == one.bytes, fine ? one.letters : why.get ( ) );

	}

}

void tests::assembly_reads_and_writes_variables ( check& report ) {

	language_runs ( R"(
		typedef unsigned long long u64;
		int swap_bits ( int a, int b ) { __asm__ ( "xchgl %0, %1" : "+r" ( a ), "+r" ( b ) ); return a * 100 + b; }
		u64 multiply ( u64 a, u64 b, u64& high ) { u64 low; __asm__ ( "mulq %3" : "=a" ( low ), "=d" ( high ) : "a" ( a ), "r" ( b ) : "cc" ); return low; }
		u64 divide ( u64 high, u64 low, u64 by, u64& left ) { u64 q; __asm__ ( "divq %[by]" : "=a" ( q ), "=d" ( left ) : [by] "r" ( by ), "0" ( low ), "1" ( high ) ); return q; }
		int fetch_add ( volatile int* at, int by ) { __asm__ volatile ( "lock; xaddl %0, %1" : "+r" ( by ), "+m" ( *at ) : : "memory" ); return by; }
		bool replace ( u64* at, u64 want, u64 next ) { unsigned char fine; __asm__ volatile ( "lock cmpxchgq %3, %1\n\tsete %0" : "=q" ( fine ), "+m" ( *at ), "+a" ( want ) : "r" ( next ) : "cc", "memory" ); return fine; }
		void copy ( char* to, const char* from, u64 n ) { __asm__ volatile ( "rep movsb" : "+D" ( to ), "+S" ( from ), "+c" ( n ) : : "memory" ); }
		int clobber ( int a, int b, int c, int d ) { int e = a * b; __asm__ volatile ( "movl $0, %%ebx; xorl %%esi, %%esi; movl $7, %%edi; movl $9, %%r12d" : : : "rbx", "rsi", "%rdi", "r12", "xmm6" ); return e + c * d; }
		int third ( int* at, u64 i ) { int out; __asm__ ( "movl 8(%1,%2,4), %0; leal 3(,%0,2), %0" : "=&r" ( out ) : "r" ( at ), "r" ( i ) ); return out; }
		int narrow ( int v ) { int out; __asm__ ( "movzwl %w1, %0; addl %2, %0" : "=r" ( out ) : "r" ( v ), "i" ( 1000 ) ); return out; }
		int at_least ( int a, int b ) { __asm__ ( "cmpl %1, %0\n\tjge 1f\n\tmovl %1, %0\n1:" : "+r" ( a ) : "r" ( b ) ); return a; }
		int failed ( ) {
			if ( swap_bits ( 3, 4 ) != 403 ) return 1;
			u64 high = 0; u64 low = multiply ( ~0ull, 10, high );
			if ( low != 0ull - 10 || high != 9 ) return 2;
			u64 left = 0;
			if ( divide ( 1, 0, 10, left ) != 1844674407370955161ull || left != 6 ) return 3;
			int n = 5;
			if ( fetch_add ( &n, 7 ) != 5 || n != 12 ) return 4;
			u64 slot = 4;
			if ( !replace ( &slot, 4, 9 ) || replace ( &slot, 4, 10 ) || slot != 9 ) return 5;
			char text [ 8 ] = ""; copy ( text, "hello", 6 );
			if ( text [ 0 ] != 'h' || text [ 4 ] != 'o' || text [ 5 ] != 0 ) return 6;
			if ( clobber ( 2, 3, 4, 5 ) != 26 ) return 7;
			int many [ 6 ] = { 1, 2, 3, 4, 5, 6 };
			if ( third ( many, 2 ) != 13 ) return 8;
			if ( narrow ( 0x70005 ) != 1005 ) return 9;
			return at_least ( 3, 9 ) == 9 && at_least ( 9, 3 ) == 9 && at_least ( -1, -2 ) == -1 ? 0 : 10;
		}
	)", "asm with tied, named, memory, fixed and clobbered registers", report );

}

void tests::naked_functions_hold_only_their_assembly ( check& report ) {

	language_runs ( R"(
		#ifdef _WIN32
		#define FIRST "%rcx"
		#define SECOND "%rdx"
		#else
		#define FIRST "%rdi"
		#define SECOND "%rsi"
		#endif
		typedef unsigned long long u64;
		extern "C" int helper ( int a ) { return a * 3 + 1; }
		u64 add ( u64 a, u64 b );
		__attribute__ ( ( naked ) ) u64 add ( u64 a, u64 b ) { __asm__ ( "lea (" FIRST "," SECOND "), %rax\n" "ret\n" ); }
		__attribute__ ( ( naked ) ) int through ( int a ) { asm ( "sub $40, %rsp; call helper; add $40, %rsp; ret" ); }
		__attribute__ ( ( naked ) ) u64 total ( u64 n ) { __asm__ ( "xorl %eax, %eax\n1: addq " FIRST ", %rax\n\tdecq " FIRST "\n\tjnz 1b\n\tret\n" ); }
		int failed ( ) { return add ( 3, 4 ) == 7 && through ( 5 ) == 16 && total ( 100 ) == 5050 ? 0 : 1; }
	)", "naked functions get no prologue, declared before or not, and return by themselves", report );

	conform_refused ( "__attribute__ ( ( naked ) ) int f ( ) {\n\treturn 1;\n}\n", "a naked function holds only asm statements", 2, 2, report );
	conform_refused ( "__attribute__ ( ( naked ) ) void f ( int a ) {\n\tasm ( \"ret\" : : \"r\" ( a ) );\n}\n", "asm in a naked function takes no operands", 2, 8, report );

}

void tests::assembly_statements_are_checked ( check& report ) {

	conform_refused ( "void f ( ) {\n\tasm ( \"frobnicate\" );\n}\n", "cannot assemble frobnicate", 2, 8, report );
	conform_refused ( "void f ( ) {\n\tasm ( 5 );\n}\n", "asm needs a string here", 2, 8, report );
	conform_refused ( "void f ( ) {\n\tasm ( \"nop\" : : : \"rsp\" );\n}\n", "asm cannot clobber rsp", 2, 20, report );
	conform_refused ( "void f ( ) {\n\tasm ( \"nop\" : \"=r\" ( 5 ) );\n}\n", "asm needs a variable here", 2, 23, report );
	conform_refused ( "void f ( ) {\n\tconst int a = 1;\n\tasm ( \"nop\" : \"=r\" ( a ) );\n}\n", "asm cannot store into a const variable", 3, 23, report );
	conform_refused ( "void f ( double d ) {\n\tasm ( \"nop\" : : \"r\" ( d ) );\n}\n", "a general register cannot hold double", 2, 24, report );
	conform_refused ( "void f ( int a ) {\n\tasm ( \"nop\" : : \"y\" ( a ) );\n}\n", "the asm constraint y is not supported here", 2, 18, report );
	conform_refused ( "void f ( int a ) {\n\tasm ( \"nop\" : \"r\" ( a ) );\n}\n", "the asm constraint r is not supported here", 2, 16, report );
	conform_refused ( "void f ( int a ) {\n\tasm ( \"nop\" : : \"0\" ( a ) );\n}\n", "this asm input shares the register of an output that does not exist", 2, 24, report );

}

void tests::assembly_tests ( suite& into ) {

	into.add ( "assembly_lines_become_the_manuals_bytes", assembly_lines_become_the_manuals_bytes );
	into.add ( "assembly_lines_that_make_no_sense_are_refused", assembly_lines_that_make_no_sense_are_refused );
	into.add ( "assembly_reads_and_writes_variables", assembly_reads_and_writes_variables );
	into.add ( "naked_functions_hold_only_their_assembly", naked_functions_hold_only_their_assembly );
	into.add ( "assembly_statements_are_checked", assembly_statements_are_checked );

}