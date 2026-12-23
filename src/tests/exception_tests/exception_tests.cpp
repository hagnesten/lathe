#include "tests/exception_tests/exception_tests.h"
#include "tests/compile_front_tests/compile_front_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/files_tests/files_tests.h"
#include "tests/linux_object_tests/linux_object_tests.h"
#include "code/compile/command/command.h"
#include "code/compile/units/units.h"
#include "os/files/files/files.h"
#include "os/process/library/library.h"
#include "os/process/spawn/spawn.h"
#include "stock/memory/bytes/bytes.h"

const char tests::exceptions_shared [ ] = R"(
	char said [ 2000 ]; int length;
	unsigned long long kept [ 9 ];

	void say ( char one ) { said [ length++ ] = one; }
	void say ( const char* text ) { while ( *text ) say ( *text++ ); }
	void say ( int value ) { if ( value < 0 ) { say ( '-' ); value = -value; } if ( value > 9 ) say ( value / 10 ); say ( ( char ) ( '0' + value % 10 ) ); }
	struct noted { int id; noted ( int i ) : id ( i ) { say ( '+' ); say ( id ); } noted ( const noted& o ) : id ( o.id ) { say ( 'c' ); say ( id ); } ~noted ( ) { say ( '-' ); say ( id ); } };

	void act ( );
)";

const char tests::exceptions_windows [ ] = R"(
	typedef unsigned long long size_t;
	void* runtime [ 15 ];

	extern "C" void _CxxThrowException ( void* object, void* info ) { ( ( void ( * ) ( void*, void* ) ) runtime [ 0 ] ) ( object, info ); }
	extern "C" void RtlUnwindEx ( void* a, void* b, void* c, void* d, void* e, void* f ) { ( ( void ( * ) ( void*, void*, void*, void*, void*, void* ) ) runtime [ 1 ] ) ( a, b, c, d, e, f ); }
	extern "C" void** __current_exception ( ) noexcept { return ( ( void** ( * ) ( ) noexcept ) runtime [ 2 ] ) ( ); }
	extern "C" void** __current_exception_context ( ) noexcept { return ( ( void** ( * ) ( ) noexcept ) runtime [ 3 ] ) ( ); }
	extern "C" int* __processing_throw ( ) noexcept { return ( ( int* ( * ) ( ) noexcept ) runtime [ 4 ] ) ( ); }
	extern "C" void* _CreateFrameInfo ( void* a, void* b ) noexcept { return ( ( void* ( * ) ( void*, void* ) noexcept ) runtime [ 5 ] ) ( a, b ); }
	extern "C" void _FindAndUnlinkFrame ( void* a ) noexcept { ( ( void ( * ) ( void* ) noexcept ) runtime [ 6 ] ) ( a ); }
	extern "C" int _IsExceptionObjectToBeDestroyed ( void* a ) noexcept { return ( ( int ( * ) ( void* ) noexcept ) runtime [ 7 ] ) ( a ); }
	extern "C" void __DestructExceptionObject ( void* a, unsigned char b ) noexcept { ( ( void ( * ) ( void*, unsigned char ) noexcept ) runtime [ 8 ] ) ( a, b ); }
	extern "C" void* __RTDynamicCast ( void* a, long b, void* c, void* d, int e ) { return ( ( void* ( * ) ( void*, long, void*, void*, int ) ) runtime [ 9 ] ) ( a, b, c, d, e ); }
	extern "C" void* __RTtypeid ( void* a ) { return ( ( void* ( * ) ( void* ) ) runtime [ 10 ] ) ( a ); }
	extern "C" int uncaught ( ) { return ( ( int ( * ) ( ) ) runtime [ 11 ] ) ( ); }
	void* operator new ( size_t size ) { return ( ( void* ( * ) ( size_t ) ) runtime [ 12 ] ) ( size ); }
	void operator delete ( void* at ) noexcept { ( ( void ( * ) ( void* ) noexcept ) runtime [ 13 ] ) ( at ); }

	__attribute__ ( ( naked ) ) int remember ( unsigned long long* at ) { asm ( "movq %rbx, (%rcx); movq %rbp, 8(%rcx); movq %rsi, 16(%rcx); movq %rdi, 24(%rcx); movq %r12, 32(%rcx); movq %r13, 40(%rcx); movq %r14, 48(%rcx); movq %r15, 56(%rcx); movq %rsp, 64(%rcx); movl $0, %eax; ret" ); }
	__attribute__ ( ( naked ) ) void go_back ( unsigned long long* at ) { asm ( "movq (%rcx), %rbx; movq 8(%rcx), %rbp; movq 16(%rcx), %rsi; movq 24(%rcx), %rdi; movq 32(%rcx), %r12; movq 40(%rcx), %r13; movq 48(%rcx), %r14; movq 56(%rcx), %r15; movq 64(%rcx), %rsp; movl $1, %eax; ret" ); }
	extern "C" void __std_terminate ( ) noexcept { say ( " ended" ); *__processing_throw ( ) = 0; *__current_exception ( ) = nullptr; go_back ( kept ); }

	extern "C" __declspec ( dllexport ) const char* run ( void* const* given ) { for ( int i = 0; i < 15; i++ ) runtime [ i ] = given [ i ]; act ( ); said [ length ] = 0; return said; }
)";

const char tests::exceptions_linux [ ] = R"(
	typedef unsigned long size_t;
	extern "C" long write ( int file, const void* from, size_t size );
	namespace std { int uncaught_exceptions ( ) noexcept; void ( *set_terminate ( void ( *run ) ( ) ) noexcept ) ( ); }
	int uncaught ( ) { return std::uncaught_exceptions ( ); }

	__attribute__ ( ( naked ) ) int remember ( unsigned long long* at ) { asm ( "movq %rbx, (%rdi); movq %rbp, 8(%rdi); movq %r12, 16(%rdi); movq %r13, 24(%rdi); movq %r14, 32(%rdi); movq %r15, 40(%rdi); movq %rsp, 48(%rdi); movq (%rsp), %rax; movq %rax, 56(%rdi); movl $0, %eax; ret" ); }
	__attribute__ ( ( naked ) ) void go_back ( unsigned long long* at ) { asm ( "movq (%rdi), %rbx; movq 8(%rdi), %rbp; movq 16(%rdi), %r12; movq 24(%rdi), %r13; movq 32(%rdi), %r14; movq 40(%rdi), %r15; movq 48(%rdi), %rsp; movq 56(%rdi), %rax; movq %rax, (%rsp); movl $1, %eax; ret" ); }
	void ended ( ) { say ( " ended" ); go_back ( kept ); }

	int main ( ) { std::set_terminate ( ended ); act ( ); return write ( 1, said, length ) == length ? 0 : 1; }
)";

void tests::exceptions_check ( const char* letters, const char* wanted, int32_t level, const char* clause, check& report ) {

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	code::toolset tools;
	code::command_options options;
	stock::writer printed;
	stock::writer whole;
	stock::text folder;

	if ( !windows && !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "this needs clang to link with the C++ library" );
		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text source = files_in ( folder, "thrown.cpp" );

	whole.add ( exceptions_shared ).add ( windows ? exceptions_windows : exceptions_linux ).add ( letters );
	os::file_save ( source, whole.get ( ), whole.size ( ) );
	options.sources.push ( source );
	options.output = files_in ( folder, windows ? "thrown.dll" : "thrown.o" );
	options.system = os::system_now ( );
	options.dll = windows;
	options.compile_only = !windows;
	options.exceptions = true;
	options.level = level;
	options.debug = level == 0;

	bool built = report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) );

	if ( built && !windows ) {

		stock::text program = files_in ( folder, "thrown" );
		os::process child;
		os::spawn_settings settings;

		settings.program = program;

		if ( exceptions_link ( tools, options.output, "", program, report ) && report.expect ( child.start ( settings ) && child.wait ( SUITE_PATIENCE ) && child.exit_code ( ) == 0, "the program runs and ends" ) )
			report.same ( child.output_text ( ).get ( ), wanted, clause );

	}

	if ( built && windows ) {

		void* runtime = os::library_open ( "ucrtbase.dll" );
		void* system = os::library_open ( "ntdll.dll" );
		void* made = os::library_open ( options.output.get ( ) );
		const char* names [ EXCEPTION_RUNTIME ] = { "_CxxThrowException", "RtlUnwindEx", "__current_exception", "__current_exception_context", "__processing_throw", "_CreateFrameInfo", "_FindAndUnlinkFrame", "_IsExceptionObjectToBeDestroyed", "__DestructExceptionObject", "__RTDynamicCast", "__RTtypeid", "__uncaught_exceptions", "malloc", "free", "strlen" };
		void* given [ EXCEPTION_RUNTIME ] = { };

		for ( int32_t i = 0; runtime && system && i < EXCEPTION_RUNTIME; i++ )
			given [ i ] = os::library_find ( i == 1 ? system : runtime, names [ i ] );

		if ( report.expect ( made != nullptr, "the library loads" ) ) {

			const char* ( *run ) ( void* const* ) = reinterpret_cast < const char* ( * ) ( void* const* ) > ( os::library_find ( made, "run" ) );

			report.same ( run ( given ), wanted, clause );
			os::library_close ( made );

		}

		os::library_close ( system );
		os::library_close ( runtime );

	}

	files_clean ( report, folder );

}

bool tests::exceptions_link ( const code::toolset& tools, const stock::text& object, const stock::text& source, const stock::text& program, check& report ) {

	os::process clang;
	os::spawn_settings settings;

	settings.program = tools.clang;
	settings.arguments.push ( stock::text ( "-O2" ) );
	settings.arguments.push ( stock::text ( "-std=c++20" ) );

	if ( !source.empty ( ) )
		settings.arguments.push ( source );

	settings.arguments.push ( object );
	settings.arguments.push ( stock::text ( "-lstdc++" ) );
	settings.arguments.push ( stock::text ( "-lm" ) );
	settings.arguments.push ( stock::text ( "-o" ) );
	settings.arguments.push ( program );

	return report.expect ( clang.start ( settings ) && clang.wait ( SUITE_PATIENCE ) && clang.exit_code ( ) == 0, clang.error_text ( ).get ( ) );

}

void tests::exceptions_run ( const char* letters, const char* wanted, const char* clause, check& report ) {

	exceptions_check ( letters, wanted, 0, clause, report );
	exceptions_check ( letters, wanted, 2, clause, report );

}

void tests::exceptions_reach_the_right_handler ( check& report ) {

	exceptions_run ( R"(
		struct root { int r = 1; virtual ~root ( ) { } }; struct left : root { int l = 2; }; struct right : root { int q = 3; }; struct both : left, right { }; struct hidden : private root { };
		struct shared { int s = 4; virtual ~shared ( ) { } }; struct one : virtual shared { }; struct two : virtual shared { }; struct joined : one, two { int j = 5; };
		int seven ( ) { return 7; } typedef int row [ 3 ]; enum class color { red, green };
		template < class T > void find ( T given ) {
			try { throw given; }
			catch ( root& ) { say ( "root " ); } catch ( right& r ) { say ( "right" ); say ( r.q ); say ( ' ' ); } catch ( shared& s ) { say ( "shared" ); say ( s.s ); say ( ' ' ); }
			catch ( root* ) { say ( "root* " ); } catch ( char* ) { say ( "char* " ); } catch ( const char* t ) { say ( t ); say ( ' ' ); } catch ( const int* p ) { say ( *p ); say ( ' ' ); }
			catch ( int ( *f ) ( ) ) { say ( f ( ) ); say ( ' ' ); } catch ( color c ) { say ( c == color::green ? "green " : "red " ); } catch ( unsigned ) { say ( "unsigned " ); } catch ( const void* ) { say ( "void* " ); } catch ( ... ) { say ( "other " ); }
		}
		void act ( ) {
			int nine = 9; row three = { 3 }; double real = 1.5;
			find ( both ( ) ); find ( left ( ) ); find ( hidden ( ) ); find ( joined ( ) ); find ( ( both* ) nullptr ); find ( ( left* ) nullptr ); find ( "text" ); find ( &nine ); find ( three ); find ( seven ); find ( color::green ); find ( 5 ); find ( 5u ); find ( &real ); find ( 'c' ); find ( nullptr );
			try { try { throw 1; } catch ( long ) { say ( "long " ); } catch ( unsigned ) { say ( "unsigned " ); } } catch ( const int& i ) { say ( "int" ); say ( i ); }
		}
	)", "right3 root other shared4 void* root* text 9 3 7 green other unsigned void* other root* int1", "[except.handle] the first handler of the type, of a public base that is not ambiguous, or of a pointer it converts to takes it", report );

}

void tests::exceptions_destroy_what_was_built ( check& report ) {

	exceptions_run ( R"(
		int left; struct part { noted n; part ( int i ) : n ( i ) { if ( --left == 0 ) throw i; } part ( const part& o ) : n ( o.n ) { if ( --left == 0 ) throw 90 + n.id; } };
		struct low { part l; low ( ) : l ( 1 ) { } virtual ~low ( ) { } }; struct mid : virtual low { part m; mid ( ) : m ( 2 ) { } }; struct top : mid { part a; part row [ 2 ]; part z; top ( ) : a ( 3 ), row { 4, 5 }, z ( 6 ) { if ( --left == 0 ) throw 100; } top ( int ) : top ( ) { throw 200; } };
		int sum ( part a, part b ) { return a.n.id + b.n.id; }
		template < class F > void at ( int count, F run ) { left = count; try { run ( ); say ( " done" ); } catch ( int e ) { say ( " got" ); say ( e ); } say ( '\n' ); }
		void act ( ) {
			at ( 1, [ ] { top t; } ); at ( 2, [ ] { top t; } ); at ( 5, [ ] { top t; } ); at ( 7, [ ] { top t; } ); at ( 8, [ ] { top t; } ); at ( 0, [ ] { top t ( 1 ); } );
			at ( 2, [ ] { part list [ ] = { 1, 2, 3 }; } ); at ( 3, [ ] { part list [ 2 ] = { 1, 2 }; part copy ( list [ 0 ] ); } );
			at ( 2, [ ] { sum ( 1, 2 ); } ); at ( 3, [ ] { part a ( 1 ); sum ( a, 2 ); } ); at ( 0, [ ] { int made = sum ( 1, 2 ); say ( made ); } ); at ( 3, [ ] { part a ( 1 ), b ( 2 ); auto held = [ a, b ] { }; } );
			at ( 0, [ ] { noted a ( 1 ); { noted b ( 2 ); } noted c ( 3 ); throw 4; } );
		}
	)", "+1-1 got1\n+1+2-2-1 got2\n+1+2+3+4+5-5-4-3-2-1 got5\n+1+2+3+4+5+6-6-5-4-3-2-1 got100\n+1+2+3+4+5+6-6-5-4-3-2-1 done\n+1+2+3+4+5+6-6-5-4-3-2-1 got200\n+1+2-2-1 got2\n+1+2c1-1-2-1 got91\n+1+2-2-1 got2\n+1c1+2-2-1-1 got2\n+1+2-2-13 done\n+1+2c1-1-2-1 got91\n+1+2-2+3-3-1 got4\n", "[except.ctor] what was built is destroyed in reverse, and a part that threw is not", report );

}

void tests::exceptions_give_memory_back ( check& report ) {

	exceptions_run ( R"(
		int left; struct part { int id; part ( int i = 0 ) : id ( i ) { if ( --left == 0 ) throw 7; say ( '+' ); } ~part ( ) { say ( '-' ); } };
		struct own { part p; own ( int i ) : p ( i ) { } void* operator new ( size_t size ) { say ( "own" ); return ::operator new ( size ); } void operator delete ( void* at ) { say ( "back" ); ::operator delete ( at ); } void* operator new ( size_t size, int tag ) { say ( "tag" ); say ( tag ); return ::operator new ( size ); } void operator delete ( void* at, int tag ) { say ( "undo" ); say ( tag ); ::operator delete ( at ); } };
		void* operator new [ ] ( size_t size ) { say ( "row" ); return ::operator new ( size ); } void operator delete [ ] ( void* at ) noexcept { say ( "row back" ); ::operator delete ( at ); }
		template < class F > void at ( int count, F run ) { left = count; try { run ( ); say ( " done" ); } catch ( int e ) { say ( " got" ); say ( e ); } say ( '\n' ); }
		int fails ( ) { throw 8; }
		void act ( ) {
			at ( 1, [ ] { delete new own ( 1 ); } ); at ( 0, [ ] { delete new own ( 1 ); } ); at ( 1, [ ] { new ( 5 ) own ( 1 ); } ); at ( 3, [ ] { delete [ ] new part [ 4 ]; } ); at ( 0, [ ] { delete [ ] new part [ 2 ]; } ); at ( 0, [ ] { new own ( fails ( ) ); } );
		}
	)", "ownback got7\nown+-back done\ntag5undo5 got7\nrow++--row back got7\nrow++--row back done\nownback got8\n", "[expr.new] memory whose object did not get built goes to the delete that matches the new", report );

}

void tests::exceptions_may_be_thrown_again ( check& report ) {

	exceptions_run ( R"(
		void again ( ) { noted a ( 9 ); throw; } struct counts { ~counts ( ) { say ( 'u' ); say ( uncaught ( ) ); } };
		void act ( ) {
			try { try { throw noted ( 1 ); } catch ( noted& n ) { n.id = 2; again ( ); } } catch ( noted& n ) { say ( " at" ); say ( n.id ); } say ( '\n' );
			try { throw noted ( 3 ); } catch ( noted n ) { n.id = 4; say ( " own" ); } say ( '\n' );
			try { throw noted ( 5 ); } catch ( noted& ) { try { throw noted ( 6 ); } catch ( noted& ) { say ( " in" ); } say ( " out" ); } say ( '\n' );
			try { try { throw 1; } catch ( int ) { noted a ( 7 ); throw 'x'; } } catch ( char c ) { say ( c ); } say ( '\n' );
			try { try { throw 1; } catch ( ... ) { try { throw 2; } catch ( int ) { } throw; } } catch ( int i ) { say ( i ); } say ( '\n' );
			try { counts a; throw 1; } catch ( int ) { say ( 'h' ); say ( uncaught ( ) ); } { counts b; } say ( '\n' );
		}
	)", "+1+9-9 at2-2\n+3c3 own-4-3\n+5+6 in-6 out-5\n+7-7x\n1\nu1h0u0\n", "[except.throw] throw without a value passes on the same object, which lives until its last handler ends", report );

}

void tests::exceptions_leave_handlers_by_every_way ( check& report ) {

	exceptions_run ( R"(
		int back ( int n ) { noted a ( 1 ); try { noted b ( 2 ); if ( n ) throw noted ( 3 ); return 10; } catch ( noted& ) { noted c ( 4 ); return 20; } }
		noted value ( ) { try { throw 1; } catch ( int ) { noted r ( 5 ); return noted ( 6 ); } }
		void act ( ) {
			say ( back ( 0 ) ); say ( '\n' ); say ( back ( 1 ) ); say ( '\n' ); { noted v = value ( ); } say ( '\n' );
			for ( int i = 0; i < 6; i++ ) { try { noted a ( i ); throw i; } catch ( int k ) { noted h ( 8 ); if ( k == 1 ) continue; if ( k == 2 ) break; say ( 'k' ); } } say ( '\n' );
			for ( int i = 0; ; i++ ) { try { throw i; } catch ( int k ) { noted h ( 7 ); if ( k == 1 ) goto out; } } out: say ( '\n' );
			switch ( 3 ) { case 3: try { throw 1; } catch ( ... ) { say ( 's' ); break; } default: say ( "wrong" ); }
		}
	)", "+1+2-2-110\n+1+2+3-2+4-4-3-120\n+5+6-5-6\n+0-0+8k-8+1-1+8-8+2-2+8-8\n+7-7+7-7\ns", "[stmt.jump] return, break, continue and goto out of a handler end it and destroy its objects", report );

}

void tests::exceptions_reach_handlers_of_whole_functions ( check& report ) {

	exceptions_run ( R"(
		struct low { noted l; low ( int n ) : l ( n ) { } }; struct made : low { noted m; made ( int n ) try : low ( 1 ), m ( n ) { if ( n == 3 ) throw 30; say ( 'b' ); } catch ( int e ) { say ( " in" ); say ( e ); } };
		struct gone { noted g; gone ( ) : g ( 4 ) { } ~gone ( ) noexcept ( false ) try { throw 40; } catch ( int e ) { say ( " in" ); say ( e ); } };
		template < class T > int whole ( T n ) try { noted a ( 5 ); if ( n ) throw n; return 1; } catch ( T e ) { say ( " in" ); return e * 2; }
		struct holds { int v = 6; int get ( ) try { throw v; } catch ( int e ) { return e + v; } }; int plain ( int n ) try { return n; } catch ( ... ) { return 0; }
		void act ( ) {
			try { made a ( 2 ); } catch ( int ) { say ( "wrong" ); } say ( '\n' ); try { made a ( 3 ); } catch ( int e ) { say ( " out" ); say ( e ); } say ( '\n' );
			try { gone g; } catch ( int e ) { say ( " out" ); say ( e ); } say ( '\n' ); say ( whole ( 0 ) ); say ( whole ( 21 ) ); say ( '\n' ); say ( holds ( ).get ( ) ); say ( plain ( 3 ) );
		}
	)", "+1+2b-2-1\n+1+3-3-1 in30 out30\n+4-4 in40 out40\n+5-51+5-5 in42\n123", "[except.pre] a handler of a whole constructor or destructor runs after the members are gone and passes the exception on", report );

}

void tests::exceptions_start_statics_again ( check& report ) {

	exceptions_run ( R"(
		int tries; int first ( ) { if ( ++tries < 3 ) throw tries; return tries * 10; } int once ( ) { static int kept = first ( ); return kept; }
		void act ( ) { for ( int i = 0; i < 5; i++ ) { try { say ( once ( ) ); } catch ( int e ) { say ( 'e' ); say ( e ); } say ( ' ' ); } say ( tries ); }
	)", "e1 e2 30 30 30 3", "[stmt.dcl] a local static whose value throws is set by the next call", report );

}

void tests::exceptions_keep_registers_and_stack ( check& report ) {

	exceptions_run ( R"(
		void check ( int n, double d ) { if ( n % 2 ) throw d; } struct wide { alignas ( 64 ) double v [ 8 ]; };
		double mixed ( double a, double b, double c, int n ) { double sum = 0; long long whole = 0; for ( int i = 0; i < n; i++ ) { double keep = a * i; try { check ( i, keep ); sum += b; whole += i; } catch ( double d ) { sum += c + ( d == keep ? 0 : 1000 ); whole -= 1; } } return sum + whole; }
		int deep ( int n ) { noted* none = nullptr; volatile char room [ 300 ]; room [ n ] = 1; if ( n == 0 ) throw 5; try { return deep ( n - 1 ) + room [ n ]; } catch ( char ) { return 0; } }
		void act ( ) {
			say ( ( int ) mixed ( 1.5, 2, 3, 10 ) ); say ( ' ' ); try { deep ( 200 ); } catch ( int e ) { say ( e ); } say ( ' ' );
			wide w { { 1, 2, 3 } }; try { throw w; } catch ( wide& c ) { say ( ( unsigned long long ) &w % 64 == 0 && c.v [ 2 ] == 3 ? "wide " : "wrong " ); }
			const char* low = nullptr; int count = 0; bool still = true;
			for ( int i = 0; i < 20000; i++ ) { try { throw i; } catch ( int k ) { char here; if ( !low ) low = &here; still = still && low == &here; count += k == i; } } say ( still && count == 20000 ? "still" : "moved" );
		}
	)", "40 5 wide still", "[except.throw] registers, aligned locals and the stack are as they were when a handler takes over", report );

}

void tests::exceptions_pass_through_inlined_calls ( check& report ) {

	exceptions_run ( R"(
		static int raise ( int n ) { if ( n > 2 ) throw n; return n * 10; }
		static int pass ( int n ) { return raise ( n ) + 1; }
		void act ( ) {
			for ( int n = 2; n < 4; n++ ) { try { noted a ( n ); say ( ' ' ); say ( pass ( n ) ); say ( ' ' ); } catch ( int e ) { say ( '!' ); say ( e ); } }
			try { try { noted b ( 7 ); say ( pass ( 5 ) ); } catch ( char ) { say ( "no" ); } } catch ( int e ) { say ( e ); }
		}
	)", "+2 21 -2+3 -3!3+7-75", "[except.ctor] an exception out of a function put in place of its call still destroys the caller's objects", report );

}

void tests::exceptions_reach_calls_that_end_their_function ( check& report ) {

	exceptions_run ( R"(
		__attribute__ ( ( noinline ) ) int raise ( int n ) { if ( n > 2 ) throw n; return n * 10; }
		__attribute__ ( ( noinline ) ) int given ( int n ) { try { return raise ( n ); } catch ( int e ) { return -e; } }
		__attribute__ ( ( noinline ) ) void last ( int n ) { try { raise ( n ); } catch ( ... ) { say ( "last " ); } }
		__attribute__ ( ( noinline ) ) int tidy ( int n ) { try { if ( n & 1 ) { noted a ( n ); raise ( n ); } return raise ( n + 1 ); } catch ( ... ) { return n; } }
		void act ( ) { say ( given ( 2 ) ); say ( given ( 3 ) ); say ( ' ' ); last ( 1 ); last ( 4 ); say ( tidy ( 1 ) ); say ( tidy ( 5 ) ); say ( tidy ( 2 ) ); }
	)", "20-3 last +1-120+5-552", "[except.throw] the handler of a call is found even when the function returns right after it", report );

}

void tests::exceptions_stop_at_noexcept ( check& report ) {

	exceptions_run ( R"(
		void inner ( ) { noted a ( 1 ); throw 1; } void wall ( ) noexcept { inner ( ); } void fine ( ) noexcept { try { inner ( ); } catch ( int ) { say ( " kept" ); } } struct bad { ~bad ( ) { throw 2; } }; struct loud { ~loud ( ) noexcept ( false ) { throw 3; } };
		template < class F > void end ( F run ) { if ( remember ( kept ) == 0 ) { try { run ( ); } catch ( ... ) { say ( "wrong" ); } } say ( '\n' ); }
		void act ( ) { fine ( ); say ( '\n' ); end ( [ ] { wall ( ); } ); end ( [ ] { bad b; } ); end ( [ ] { loud l; throw 4; } ); try { loud l; } catch ( int e ) { say ( e ); } }
	)", os::system_now ( ) == os::system_kind::WINDOWS ? "+1-1 kept\n+1 ended\n ended\n ended\n3" : "+1-1 kept\n+1-1 ended\n ended\n ended\n3", "[except.terminate] an exception that would leave a noexcept function or a destructor run by another exception ends the program", report );

}

void tests::exceptions_report_failed_casts ( check& report ) {

	exceptions_run ( R"(
		namespace std { class type_info { public: virtual ~type_info ( ); const char* name ( ) const; }; class exception { public: virtual ~exception ( ) { } virtual const char* what ( ) const { return ""; } }; class bad_cast : public exception { }; class bad_typeid : public exception { }; }
		struct root { virtual ~root ( ) { } }; struct leaf : root { int v = 3; }; struct other : root { };
		void act ( ) {
			leaf l; other o; root* none = nullptr; root& a = l; root& b = o; say ( dynamic_cast < leaf& > ( a ).v ); say ( ' ' );
			try { noted n ( 1 ); dynamic_cast < leaf& > ( b ).v = 1; say ( "wrong" ); } catch ( std::bad_typeid& ) { say ( "wrong" ); } catch ( std::bad_cast& ) { say ( " cast " ); }
			try { ( void ) typeid ( *none ); say ( "wrong" ); } catch ( std::bad_cast& ) { say ( "wrong" ); } catch ( std::exception& ) { say ( "typeid" ); }
		}
	)", "3 +1-1 cast typeid", "[expr.dynamic.cast] a reference that cannot be cast throws std::bad_cast, and typeid of a null pointer std::bad_typeid", report );

}

void tests::exceptions_cross_between_compilers ( check& report ) {

	code::toolset tools;
	stock::text folder;

	if ( os::system_now ( ) != os::system_kind::LINUX || !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		report.skip ( "this needs Linux with clang" );
		return;

	}

	const char* classes = R"(
		struct root { int r = 1; virtual ~root ( ); };
		struct leaf : root { int l = 20; };
		struct counts { int* at; ~counts ( ) { ++*at; } };
		void raise ( int how, int* ended );
		int take ( int how, int* ended );
	)";
	const char* const halves [ 2 ] = {
		R"(
		root::~root ( ) { }
		void raise ( int how, int* ended ) {
			counts one { ended };
			switch ( how ) { case 0: throw 5; case 1: throw leaf ( ); case 2: throw static_cast < leaf* > ( nullptr ); case 3: throw; }
		}
		)",
		R"(
		int take ( int how, int* ended ) {
			counts one { ended };
			try { counts two { ended }; raise ( how, ended ); }
			catch ( int n ) { return n; } catch ( root& r ) { return r.r + static_cast < leaf& > ( r ).l; } catch ( root* p ) { return p ? 1 : 30; }
			return 40;
		}
		)"
	};
	const char* check_all = R"(
		int main ( ) {
			int ended = 0;
			int sum = take ( 0, &ended ) + take ( 1, &ended ) + take ( 2, &ended ) + take ( 4, &ended );
			try { throw 7; } catch ( int ) { sum += take ( 3, &ended ); }
			return sum == 5 + 21 + 30 + 40 + 7 && ended == 15 ? 74 : 1;
		}
	)";

	if ( !files_scratch ( report, folder ) )
		return;

	for ( int32_t round = 0; round < 2; round++ ) {

		code::command_options options;
		stock::text source = files_in ( folder, "ours.cpp" );
		stock::text other = files_in ( folder, "theirs.cpp" );
		stock::text program = files_in ( folder, "crossed" );
		stock::writer ours;
		stock::writer theirs;
		stock::writer printed;

		ours.add ( classes ).add ( halves [ round ] );
		theirs.add ( classes ).add ( halves [ 1 - round ] ).add ( check_all );
		os::file_save ( source, ours.get ( ), ours.size ( ) );
		os::file_save ( other, theirs.get ( ), theirs.size ( ) );
		options.sources.push ( source );
		options.output = files_in ( folder, "ours.o" );
		options.compile_only = true;
		options.exceptions = true;

		if ( report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) && exceptions_link ( tools, options.output, other, program, report ) )
			linux_object_run ( program, 74, report );

	}

	files_clean ( report, folder );

}

void tests::exceptions_name_what_may_throw ( check& report ) {

	const char* letters = R"(
		struct item { item ( int ); item ( const item& ); ~item ( ); }; struct quiet { quiet ( ) noexcept; quiet ( const quiet& ) noexcept; }; struct two { quiet a; item b; }; struct one { quiet a; int c; };
		template < class T > T& of ( ) noexcept; void take ( item ) noexcept; void keep ( quiet ) noexcept; item made ( ) noexcept; void plain ( ); void ( *held ) ( ) noexcept = nullptr;
		static_assert ( !noexcept ( item ( 1 ) ) && !noexcept ( item ( of < item > ( ) ) ) && !noexcept ( new item ( 1 ) ) && !noexcept ( static_cast < item > ( of < item > ( ) ) ) && !noexcept ( two ( of < two > ( ) ) ) );
		static_assert ( noexcept ( one ( of < one > ( ) ) ) && noexcept ( quiet ( ) ) && noexcept ( made ( ) ) && noexcept ( item ( made ( ) ) ) && !noexcept ( take ( of < item > ( ) ) ) && noexcept ( keep ( of < quiet > ( ) ) ) );
		static_assert ( !noexcept ( plain ( ) ) && noexcept ( held ( ) ) && !noexcept ( throw 1 ) && noexcept ( sizeof ( throw 1, 1 ) ) );
		int f ( bool b ) { return b ? throw 1 : 2; } constexpr int g ( int n ) { if ( n < 0 ) throw n; return n * 2; } static_assert ( g ( 4 ) == 8 ); constexpr int h ( int n ) { try { return n + 1; } catch ( ... ) { return 0; } } static_assert ( h ( 4 ) == 5 );
	)";
	code::unit_settings settings;
	code::coff_object out;
	code::problems problems;

	settings.system = os::system_kind::WINDOWS;
	settings.exceptions = true;

	bool fine = code::units_compile_text ( "named.cpp", letters, stock::length ( letters ), settings, out, problems );

	report.expect ( fine, fine ? "[expr.unary.noexcept] copies, conversions and calls count, a value built in place does not" : link_problems_text ( problems ).get ( ) );

}

void tests::exceptions_are_refused_with_reasons ( check& report ) {

	const char* cases [ 5 ] = { "void f ( ) {\n\ttry { }\n}", "struct s;\nvoid f ( s& one ) { throw one; }", "void f ( ) { try { } catch ( ... ) { }\n\tcatch ( int ) { } }", "struct s;\nvoid f ( ) { try { } catch ( s ) { } }", "constexpr int f ( int n ) { if ( n ) throw 1; return 0; }\nconstexpr int g = f ( 1 );" };
	const char* said [ 5 ] = { "try needs a catch after its block", "throw needs a value of a complete type", "catch ( ... ) takes everything, so it comes last", "the type s is declared but not defined", "constant" };
	const int32_t lines [ 5 ] = { 3, 2, 2, 2, 2 };

	for ( int32_t i = 0; i < 5; i++ ) {

		code::unit_settings settings;
		code::coff_object out;
		code::problems problems;

		settings.system = os::system_kind::WINDOWS;
		settings.exceptions = true;
		report.expect ( !code::units_compile_text ( "refused.cpp", cases [ i ], stock::length ( cases [ i ] ), settings, out, problems ), "it is refused" );
		report.expect ( front_has_problem ( problems, lines [ i ], 0, said [ i ] ), link_problems_text ( problems ).get ( ) );

	}

}

void tests::exception_tests ( suite& into ) {
	into.add ( "exceptions_reach_the_right_handler", exceptions_reach_the_right_handler );
	into.add ( "exceptions_destroy_what_was_built", exceptions_destroy_what_was_built );
	into.add ( "exceptions_give_memory_back", exceptions_give_memory_back );
	into.add ( "exceptions_may_be_thrown_again", exceptions_may_be_thrown_again );
	into.add ( "exceptions_leave_handlers_by_every_way", exceptions_leave_handlers_by_every_way );
	into.add ( "exceptions_reach_handlers_of_whole_functions", exceptions_reach_handlers_of_whole_functions );
	into.add ( "exceptions_start_statics_again", exceptions_start_statics_again );
	into.add ( "exceptions_keep_registers_and_stack", exceptions_keep_registers_and_stack );
	into.add ( "exceptions_pass_through_inlined_calls", exceptions_pass_through_inlined_calls );
	into.add ( "exceptions_reach_calls_that_end_their_function", exceptions_reach_calls_that_end_their_function );
	into.add ( "exceptions_stop_at_noexcept", exceptions_stop_at_noexcept );
	into.add ( "exceptions_report_failed_casts", exceptions_report_failed_casts );
	into.add ( "exceptions_cross_between_compilers", exceptions_cross_between_compilers );
	into.add ( "exceptions_name_what_may_throw", exceptions_name_what_may_throw );
	into.add ( "exceptions_are_refused_with_reasons", exceptions_are_refused_with_reasons );

}