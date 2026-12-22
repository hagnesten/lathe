#include "tests/coroutine_tests/coroutine_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "tests/exception_tests/exception_tests.h"
#include "code/compile/front/translate/translate.h"
#include "stock/memory/bytes/bytes.h"

const char tests::coroutines_head [ ] = R"(
	namespace std {
		template < class R, class... A > struct coroutine_traits { };
		template < class R, class... A > requires requires { typename R::promise_type; } struct coroutine_traits < R, A... > { using promise_type = typename R::promise_type; };
		template < class P = void > struct coroutine_handle;
		template < > struct coroutine_handle < void > {
			void* at = nullptr;
			static coroutine_handle from_address ( void* p ) noexcept { coroutine_handle h; h.at = p; return h; }
			void* address ( ) const noexcept { return at; }
			bool done ( ) const noexcept { return __builtin_coro_done ( at ); }
			void resume ( ) const { __builtin_coro_resume ( at ); }
			void destroy ( ) const { __builtin_coro_destroy ( at ); }
		};
		template < class P > struct coroutine_handle : coroutine_handle < > {
			static coroutine_handle from_address ( void* p ) noexcept { coroutine_handle h; h.at = p; return h; }
			static coroutine_handle from_promise ( P& p ) noexcept { return from_address ( __builtin_coro_promise ( &p, alignof ( P ), true ) ); }
			P& promise ( ) const noexcept { return *static_cast < P* > ( __builtin_coro_promise ( at, alignof ( P ), false ) ); }
		};
		inline coroutine_handle < > noop_coroutine ( ) noexcept { return coroutine_handle < >::from_address ( __builtin_coro_noop ( ) ); }
		struct suspend_always { bool await_ready ( ) const noexcept { return false; } void await_suspend ( coroutine_handle < > ) const noexcept { } void await_resume ( ) const noexcept { } };
		struct suspend_never { bool await_ready ( ) const noexcept { return true; } void await_suspend ( coroutine_handle < > ) const noexcept { } void await_resume ( ) const noexcept { } };
	}

	struct task {
		struct promise_type;
		using handle = std::coroutine_handle < promise_type >;
		struct last { bool await_ready ( ) noexcept { return false; } std::coroutine_handle < > await_suspend ( handle h ) noexcept; void await_resume ( ) noexcept { } };
		struct promise_type {
			std::coroutine_handle < > then; int result = 0; int yielded = 0;
			task get_return_object ( ) { return task ( handle::from_promise ( *this ) ); }
			std::suspend_always initial_suspend ( ) noexcept { return { }; }
			last final_suspend ( ) noexcept { return { }; }
			std::suspend_always yield_value ( int v ) { yielded = v; return { }; }
			void return_value ( int v ) { result = v; }
			void unhandled_exception ( ) { result = -1; }
		};
		handle h;
		explicit task ( handle given ) : h ( given ) { }
		task ( const task& ) = delete;
		~task ( ) { h.destroy ( ); }
		bool await_ready ( ) { return false; }
		std::coroutine_handle < > await_suspend ( std::coroutine_handle < > waiting ) { h.promise ( ).then = waiting; return h; }
		int await_resume ( ) { return h.promise ( ).result; }
		int run ( ) { h.resume ( ); return h.promise ( ).result; }
	};
	inline std::coroutine_handle < > task::last::await_suspend ( handle h ) noexcept { return h.promise ( ).then.at ? h.promise ( ).then : std::noop_coroutine ( ); }

	struct fire { struct promise_type { fire get_return_object ( ) { return { }; } std::suspend_never initial_suspend ( ) noexcept { return { }; } std::suspend_never final_suspend ( ) noexcept { return { }; } void return_void ( ) { } void unhandled_exception ( ) { } }; };
	inline std::coroutine_handle < > parked;
	struct park { int value; bool await_ready ( ) const { return false; } void await_suspend ( std::coroutine_handle < > h ) { parked = h; } int await_resume ( ) { return value; } };
)";

void tests::coroutines_run ( const char* letters, const char* wanted, const char* clause, check& report ) {

	const char* saying = R"(
		char said [ 2000 ]; int length; alignas ( 16 ) char heap [ 65536 ]; unsigned long long used; int blocks;
		void* operator new ( decltype ( sizeof ( 0 ) ) size ) { void* at = heap + used; used += ( size + 15 ) / 16 * 16; blocks++; return at; }
		void operator delete ( void* at ) noexcept { blocks -= at != nullptr; }
		void say ( char one ) { said [ length++ ] = one; }
		void say ( const char* text ) { while ( *text ) say ( *text++ ); }
		void say ( int value ) { if ( value < 0 ) { say ( '-' ); value = -value; } if ( value > 9 ) say ( value / 10 ); say ( ( char ) ( '0' + value % 10 ) ); }
		struct noted { int id; noted ( int i ) : id ( i ) { say ( '+' ); say ( id ); } noted ( const noted& o ) : id ( o.id ) { say ( 'c' ); say ( id ); } ~noted ( ) { say ( '-' ); say ( id ); } };
	)";
	stock::writer whole;
	back_program program;

	whole.add ( coroutines_head ).add ( saying ).add ( letters ).add ( "const char* run ( ) { act ( ); say ( ' ' ); say ( blocks ); said [ length ] = 0; return said; }" );

	if ( back_build ( whole.get ( ), program, report ) )
		report.same ( reinterpret_cast < const char* ( * ) ( ) > ( back_function ( program, "run()" ) ) ( ), wanted, clause );

	back_release ( program );

}

void tests::coroutines_yield_values_in_order ( check& report ) {

	coroutines_run ( R"(
		task count ( int from, int to ) { for ( int i = from; i < to; i++ ) co_yield i * i; co_return 100; }
		void act ( ) { task t = count ( 2, 6 ); for ( ;; ) { t.h.resume ( ); if ( t.h.done ( ) ) break; say ( t.h.promise ( ).yielded ); say ( ' ' ); } say ( t.await_resume ( ) ); }
	)", "4 9 16 25 100 0", "[expr.yield] each resume runs to the next co_yield, and done is true at the final suspend point", report );

}

void tests::coroutines_wait_for_each_other ( check& report ) {

	coroutines_run ( R"(
		task leaf ( int n ) { co_return n * 3; }
		task sum ( int n ) { int s = 0; for ( int i = 0; i < n; i++ ) s += co_await leaf ( i ) + co_await leaf ( 1 ) * 2; co_return s; }
		task deep ( int n ) { if ( n == 0 ) co_return 0; co_return 1 + co_await deep ( n - 1 ); }
		void act ( ) { say ( sum ( 4 ).run ( ) ); say ( ' ' ); say ( deep ( 300 ).run ( ) ); say ( ' ' ); auto none = std::noop_coroutine ( ); none.resume ( ); say ( none.done ( ) ); none.destroy ( ); }
	)", "42 300 0 0", "[expr.await] await_suspend hands over to the coroutine it returns, and noop_coroutine does nothing", report );

}

void tests::coroutines_keep_locals_between_waits ( check& report ) {

	coroutines_run ( R"(
		struct pair { int a, b; };
		fire all ( int n ) {
			pair p { co_await park { 4 }, co_await park { 5 } }; auto& [ a, b ] = p; double half = 0.5; long long big = 1ll << 40; short low = -3; int total = a * b;
			switch ( co_await park { 2 } ) { case 1: total += 1000; break; case 2: total += co_await park { 7 }; [[fallthrough]]; default: total += 1; }
			do { if ( total > 40 && co_await park { 1 } ) break; total += co_await park { 5 }; } while ( true );
			int i = 0; again: i += co_await park { 1 }; if ( i < 3 ) goto again;
			int row [ 3 ] = { 1, co_await park { 2 }, 3 }; for ( int x : row ) total += x * co_await park { x };
			total += n > 0 && co_await park { 0 } ? 1 : co_await park { 100 };
			say ( total ); say ( ' ' ); say ( i ); say ( ' ' ); say ( ( int ) ( half * 8 ) ); say ( ' ' ); say ( ( int ) ( big >> 38 ) ); say ( ' ' ); say ( low ); say ( ' ' ); say ( n );
		}
		void act ( ) { all ( 9 ); int n = 0; for ( ; blocks > 0; n++ ) parked.resume ( ); say ( ' ' ); say ( n ); }
	)", "157 3 4 4 -3 9 17 0", "[dcl.fct.def.coroutine] locals, loops, switches and labels go on after every wait", report );

}

void tests::coroutines_destroy_what_they_hold ( check& report ) {

	coroutines_run ( R"(
		int both ( const noted& a, int b, const noted& c ) { return a.id + b + c.id; }
		task held ( noted a, const noted& b ) { noted c ( 3 ); { noted d ( 4 ); co_yield 1; } say ( both ( noted ( 5 ), co_await park { 1 }, noted ( 6 ) ) ); co_return a.id + b.id; }
		void act ( ) {
			noted two ( 2 );
			{ task t = held ( noted ( 1 ), two ); say ( '|' ); }
			say ( '/' ); { task t = held ( noted ( 1 ), two ); t.h.resume ( ); say ( '|' ); }
			say ( '/' ); { task t = held ( noted ( 1 ), two ); t.h.resume ( ); t.h.resume ( ); say ( '|' ); }
			say ( '/' ); { task t = held ( noted ( 1 ), two ); t.h.resume ( ); t.h.resume ( ); t.h.resume ( ); say ( '|' ); }
		}
	)", "+2+1c1-1|-1/+1c1-1+3+4|-4-3-1/+1c1-1+3+4-4+5|-5-3-1/+1c1-1+3+4-4+5+612-6-5-3|-1-2 0", "[dcl.fct.def.coroutine] destroying a waiting coroutine destroys exactly what is alive there, parameter copies last", report );

}

void tests::coroutines_choose_how_a_value_is_awaited ( check& report ) {

	coroutines_run ( R"(
		struct once { bool ready; int value; bool await_ready ( ) { return ready; } bool await_suspend ( std::coroutine_handle < > ) { say ( 's' ); return false; } int await_resume ( ) { return value; } };
		struct inside { int v; once operator co_await ( ) const { return { false, v + 1 }; } };
		struct free { int v; }; once operator co_await ( free f ) { return { true, f.v + 2 }; }
		task plain ( ) { co_return co_await once { true, 4 } + co_await inside { 50 } * 10 + co_await free { 6 } * 1000; }
		struct changed { struct promise_type : task::promise_type { changed get_return_object ( ) { return { std::coroutine_handle < promise_type >::from_promise ( *this ) }; } std::suspend_always final_suspend ( ) noexcept { return { }; } once await_transform ( int v ) { return { true, v * 2 }; } }; std::coroutine_handle < promise_type > h; };
		changed through ( ) { co_return co_await 21; }
		void act ( ) { say ( plain ( ).run ( ) ); say ( ' ' ); changed c = through ( ); c.h.resume ( ); say ( c.h.promise ( ).result ); c.h.destroy ( ); }
	)", "s8514 42 0", "[expr.await] await_transform, a member and a free operator co_await, and an await_suspend that answers false", report );

}

void tests::coroutines_build_the_promise_from_parameters ( check& report ) {

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;

	coroutines_run ( R"(
		struct told { struct promise_type { int sum; promise_type ( int a, noted& n ) : sum ( a + n.id ) { } template < class T > promise_type ( const T& self, int a ) : sum ( self.base * a ) { } told get_return_object ( ) { return { sum }; } std::suspend_never initial_suspend ( ) noexcept { return { }; } std::suspend_never final_suspend ( ) noexcept { return { }; } void return_void ( ) { } void unhandled_exception ( ) { } }; int sum; };
		told apart ( int a, noted ) { co_return; }
		struct owner { int base; told member ( int a ) const { say ( base + a ); say ( ' ' ); co_return; } };
		struct counted { template < class... A > static task sum ( A... a ) { int s = 0; ( ( s = s * 10 + co_await park { a } ), ... ); co_return s; } };
		void act ( ) {
			say ( apart ( 40, noted ( 2 ) ).sum ); say ( ' ' ); say ( owner { 6 }.member ( 7 ).sum ); say ( ' ' );
			int k = 5; auto wait = [ &k, v = 3 ] ( int n ) -> task { k++; co_return k * n + v + co_await park { 1 }; }; task t = wait ( 2 ); t.h.resume ( ); parked.resume ( ); say ( t.await_resume ( ) ); say ( ' ' );
			task all = counted::sum ( 1, 2, 3 ); while ( !all.h.done ( ) ) all.h.resume ( ); say ( all.await_resume ( ) );
		}
	)", windows ? "+2c2-2-242 13 42 16 123 0" : "+2c2-242-2 13 42 16 123 0", "[dcl.fct.def.coroutine] the promise takes the parameters when it can, *this before them", report );

}

void tests::coroutines_take_memory_from_the_promise ( check& report ) {

	coroutines_run ( R"(
		bool full; namespace std { struct nothrow_t { }; const nothrow_t nothrow { }; }
		void* operator new ( decltype ( sizeof ( 0 ) ) size, const std::nothrow_t& ) noexcept { return full ? nullptr : operator new ( size ); }
		struct quiet { struct promise_type { static quiet get_return_object_on_allocation_failure ( ) { return { -1 }; } quiet get_return_object ( ) { return { 1 }; } std::suspend_never initial_suspend ( ) noexcept { return { }; } std::suspend_never final_suspend ( ) noexcept { return { }; } void return_void ( ) { } void unhandled_exception ( ) { } }; int made; };
		quiet tried ( ) { say ( 'r' ); co_return; }
		struct own { struct promise_type { own get_return_object ( ) { return { }; } std::suspend_never initial_suspend ( ) noexcept { return { }; } std::suspend_never final_suspend ( ) noexcept { return { }; } void return_void ( ) { } void unhandled_exception ( ) { }
			void* operator new ( decltype ( sizeof ( 0 ) ) size, int tag ) { say ( 'n' ); say ( tag ); return ::operator new ( size ); } void operator delete ( void* at, decltype ( sizeof ( 0 ) ) size ) { say ( size > 32 ? 'd' : '?' ); ::operator delete ( at ); } }; };
		own tagged ( int tag ) { say ( 'b' ); co_return; }
		void act ( ) { say ( tried ( ).made ); full = true; say ( tried ( ).made ); say ( ' ' ); tagged ( 7 ); }
	)", "r1-1 n7bd 0", "[dcl.fct.def.coroutine] the promise's operator new may take the parameters, and a failed allocation gives get_return_object_on_allocation_failure", report );

}

void tests::coroutines_align_what_they_keep ( check& report ) {

	coroutines_run ( R"(
		struct alignas ( 64 ) wide { int value; }; template < int A > bool on ( const void* at ) { return reinterpret_cast < unsigned long long > ( at ) % A == 0; }
		task keeps ( wide w ) { alignas ( 128 ) int local = 5; wide other { 7 }; int before = on < 64 > ( &w ) + on < 128 > ( &local ) + on < 64 > ( &other ); co_await park { 0 }; co_return before * 1000 + on < 128 > ( &local ) * 100 + w.value * 10 + local + other.value; }
		struct big { struct alignas ( 64 ) promise_type : task::promise_type { big get_return_object ( ) { return { std::coroutine_handle < promise_type >::from_promise ( *this ) }; } std::suspend_always final_suspend ( ) noexcept { return { }; } }; std::coroutine_handle < promise_type > h; };
		big promised ( ) { co_return 8; }
		void act ( ) { task t = keeps ( wide { 3 } ); t.h.resume ( ); parked.resume ( ); say ( t.await_resume ( ) ); say ( ' ' ); big b = promised ( ); b.h.resume ( ); say ( on < 64 > ( &b.h.promise ( ) ) ); say ( b.h.promise ( ).result ); b.h.destroy ( ); }
	)", "3142 18 0", "[basic.align] parameters, locals and the promise keep their alignment in the frame", report );

}

void tests::coroutines_give_exceptions_to_the_promise ( check& report ) {

	stock::writer whole;

	whole.add ( coroutines_head ).add ( R"(
		task bad ( int n ) { noted a ( n ); if ( n > 2 ) throw n; co_return n; }
		task takes ( int n ) { noted b ( 9 ); try { noted c ( 8 ); co_yield 1; throw n; } catch ( int v ) { say ( '<' ); say ( v ); say ( '>' ); } co_return co_await bad ( n ); }
		struct early { struct promise_type { noted held { 7 }; early get_return_object ( ) { throw 5; } std::suspend_never initial_suspend ( ) noexcept { return { }; } std::suspend_never final_suspend ( ) noexcept { return { }; } void return_void ( ) { } void unhandled_exception ( ) { say ( '!' ); } }; };
		early never ( noted ) { say ( '!' ); co_return; }
		struct again { struct promise_type { again get_return_object ( ) { return { std::coroutine_handle < promise_type >::from_promise ( *this ) }; } std::suspend_always initial_suspend ( ) noexcept { return { }; } std::suspend_always final_suspend ( ) noexcept { say ( '!' ); return { }; } void return_void ( ) { } void unhandled_exception ( ) { throw; } }; std::coroutine_handle < promise_type > h; };
		again leaves ( ) { noted d ( 6 ); throw 4; co_return; }
		void act ( ) {
			{ task t = takes ( 2 ); t.h.resume ( ); t.h.resume ( ); say ( t.await_resume ( ) ); } say ( ' ' );
			{ task t = takes ( 3 ); t.h.resume ( ); t.h.resume ( ); say ( t.await_resume ( ) ); } say ( ' ' );
			try { never ( noted ( 1 ) ); } catch ( int v ) { say ( v ); } say ( ' ' );
			again a = leaves ( ); try { a.h.resume ( ); } catch ( int v ) { say ( v ); } say ( a.h.done ( ) ); a.h.destroy ( );
		}
	)" );
	exceptions_run ( whole.get ( ), "+9+8-8<2>+2-2-92 +9+8-8<3>+3-3-9-1 +1c1+7-7-1-15 +6-641", "[dcl.fct.def.coroutine] unhandled_exception gets what the body throws; a throw before the body starts reaches the caller", report );

}

void tests::coroutines_are_refused_with_reasons ( check& report ) {

	const char* bodies [ 11 ] = {
		"void f ( ) {\n\tco_return; }", "fire f ( ) {\n\tco_return 5; }", "fire f ( ) {\n\tco_await 5; }", "fire f ( ) {\n\tco_yield 5; }", "fire f ( ) { co_return;\n\treturn { }; }", "auto f ( )\n{ co_return; }",
		"int main ( )\n{ co_return; }", "fire f ( int, ... )\n{ co_return; }", "int x =\nco_await 5;", "struct w { bool await_ready ( ); int await_suspend ( std::coroutine_handle < > ); void await_resume ( ); };\nfire f ( ) { co_await w ( ); }", "struct s { s ( ); }; s::s ( )\n{ co_return; }"
	};
	const char* said [ 11 ] = {
		"it has no promise_type", "has no return_value", "a value of type int cannot be awaited", "has no yield_value", "a function that suspends returns with co_return", "a function that suspends needs its result type written out",
		"main cannot suspend", "a function with ... parameters cannot suspend", "only the body of a function or lambda can suspend it", "await_suspend returns void, bool or a coroutine handle", "a constructor or destructor cannot suspend"
	};

	for ( int32_t i = 0; i < 11; i++ ) {

		code::translation* unit = stock::create < code::translation > ( );
		code::problems problems;
		code::unit_settings settings;
		stock::writer whole;

		whole.add ( coroutines_head ).add ( bodies [ i ] );
		report.expect ( !code::translate_text ( "refused.cpp", whole.get ( ), whole.size ( ), settings, *unit, problems ), "it is refused" );

		bool found = !problems.items.empty ( ) && problems.items [ 0 ].message.find ( said [ i ] ) >= 0;

		report.expect ( found, found ? said [ i ] : problems.items.empty ( ) ? bodies [ i ] : problems.items [ 0 ].message.get ( ) );
		stock::destroy ( unit );

	}

}

void tests::coroutine_tests ( suite& into ) {

	into.add ( "coroutines_yield_values_in_order", coroutines_yield_values_in_order );
	into.add ( "coroutines_wait_for_each_other", coroutines_wait_for_each_other );
	into.add ( "coroutines_keep_locals_between_waits", coroutines_keep_locals_between_waits );
	into.add ( "coroutines_destroy_what_they_hold", coroutines_destroy_what_they_hold );
	into.add ( "coroutines_choose_how_a_value_is_awaited", coroutines_choose_how_a_value_is_awaited );
	into.add ( "coroutines_build_the_promise_from_parameters", coroutines_build_the_promise_from_parameters );
	into.add ( "coroutines_take_memory_from_the_promise", coroutines_take_memory_from_the_promise );
	into.add ( "coroutines_align_what_they_keep", coroutines_align_what_they_keep );
	into.add ( "coroutines_give_exceptions_to_the_promise", coroutines_give_exceptions_to_the_promise );
	into.add ( "coroutines_are_refused_with_reasons", coroutines_are_refused_with_reasons );

}