#include "tests/split_class_tests/split_class_tests.h"
#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/middle/ssa/ssa.h"

int32_t tests::split_class_slots ( const back_program& program, const char* name ) {

	const code::ir_module& module = program.unit->module;
	int32_t symbol = code::ir_symbol_find_shown ( module, name, stock::length ( name ) );
	const code::ir_function& from = module.functions [ module.symbols [ symbol ].function ];
	stock::list < int32_t > uses;
	int32_t slots = 0;

	code::ssa_uses ( from, uses );

	for ( int32_t v = 0; v < from.values.count ( ); v++ )
		slots += from.values [ v ].op == code::ir_op::SLOT && uses [ v ] > 0 ? 1 : 0;

	return slots;

}

void tests::small_classes_stay_out_of_memory ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct vector { float x, y, z; };
		struct ray { vector from; vector along; };
		inline vector operator+ ( const vector& a, const vector& b ) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
		inline vector operator* ( const vector& a, float b ) { return { a.x * b, a.y * b, a.z * b }; }
		inline float dot ( const vector& a, const vector& b ) { return a.x * b.x + a.y * b.y + a.z * b.z; }
		inline vector at ( const ray& one, float time ) { return one.from + one.along * time; }
		extern "C" void moved ( vector* out, const ray* one, float time ) { *out = at ( *one, time ); }
		extern "C" float reached ( const ray* one, float time ) { ray copy = *one; copy.from = at ( copy, time ); vector end = copy.from; return dot ( end, copy.along ); }
		extern "C" float walked ( const vector* list, int count ) { vector sum = { }; for ( int i = 0; i < count; i++ ) sum = sum + list [ i ]; return dot ( sum, { 1, 10, 100 } ); }
	)", program, report ) ) {

		void ( *moved ) ( float*, const float*, float ) = reinterpret_cast < void ( * ) ( float*, const float*, float ) > ( back_function ( program, "moved" ) );
		float ( *reached ) ( const float*, float ) = reinterpret_cast < float ( * ) ( const float*, float ) > ( back_function ( program, "reached" ) );
		float ( *walked ) ( const float*, int32_t ) = reinterpret_cast < float ( * ) ( const float*, int32_t ) > ( back_function ( program, "walked" ) );
		const float ray [ 6 ] = { 1.0f, 2.0f, 3.0f, 0.5f, 0.25f, 2.0f };
		float out [ 3 ] = { };

		moved ( out, ray, 4.0f );
		report.expect ( out [ 0 ] == 3.0f && out [ 1 ] == 3.0f && out [ 2 ] == 11.0f, "1 + 2, 2 + 1 and 3 + 8" );
		report.expect ( reached ( ray, 4.0f ) == 24.25f, "1.5 + 0.75 + 22" );
		report.expect ( walked ( ray, 2 ) == 524.0f, "1.5 + 22.5 + 500" );
		report.same ( split_class_slots ( program, "moved" ), 0, "sums and products of vectors need no memory of their own" );
		report.same ( split_class_slots ( program, "reached" ), 0, "nor do classes of classes copied whole and in part" );
		report.same ( split_class_slots ( program, "walked" ), 0, "nor does a vector that lives through a loop" );

	}

	back_release ( program );

}

void tests::split_classes_keep_their_meaning ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		union seen { float real; unsigned bits; };
		union halves { long long whole; int half [ 2 ]; };
		struct mixed { char a; int b; short c; double d; };
		struct outer { int before; mixed held; int after; };
		extern "C" unsigned bits ( float value ) { seen one; one.real = value; return one.bits; }
		extern "C" int upper ( long long value ) { halves one; one.whole = value; one.half [ 0 ]++; return one.half [ 1 ] * 10 + one.half [ 0 ]; }
		extern "C" void carried ( mixed* to, const mixed* from ) { mixed one = *from; one.b += 5; mixed two = one; *to = two; }
		extern "C" int nested ( int a ) { outer one = { a, { 1, 2, 3, 4.0 }, 5 }; mixed part = one.held; part.c += 10; one.held = part; outer two = one; return two.before * 1000 + two.held.a * 100 + two.held.c * 10 + two.after + static_cast < int > ( two.held.d ); }
		extern "C" int chosen ( int which ) { mixed one = { 1, 2, 3, 4 }; mixed two = { 5, 6, 7, 8 }; mixed* at = which ? &one : &two; at->b = 9; return one.b * 10 + two.b; }
		extern "C" int cleared ( int a ) { mixed one = { 1, a, 3, 4 }; one = mixed { }; one.c = 7; return one.a + one.b + one.c; }
	)", program, report ) ) {

		uint32_t ( *bits ) ( float ) = reinterpret_cast < uint32_t ( * ) ( float ) > ( back_function ( program, "bits" ) );
		int32_t ( *upper ) ( int64_t ) = reinterpret_cast < int32_t ( * ) ( int64_t ) > ( back_function ( program, "upper" ) );
		void ( *carried ) ( void*, const void* ) = reinterpret_cast < void ( * ) ( void*, const void* ) > ( back_function ( program, "carried" ) );
		int32_t ( *nested ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "nested" ) );
		int32_t ( *chosen ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "chosen" ) );
		int32_t ( *cleared ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "cleared" ) );
		int32_t from [ 6 ] = { 0x11223344, 7, 0x55667788, 0x01020304, 0x05060708, 0x090A0B0C };
		int32_t to [ 6 ] = { };

		carried ( to, from );
		report.same ( split_class_slots ( program, "bits" ), 0, "a float read back as an integer moves between registers" );
		report.expect ( bits ( 1.5f ) == 0x3FC00000u, "1.5 has the bits 3FC00000" );
		report.same ( upper ( ( 3ll << 32 ) + 4 ), 35, "3 above, 4 + 1 below" );
		report.expect ( to [ 0 ] == from [ 0 ] && to [ 1 ] == 12 && to [ 2 ] == from [ 2 ] && to [ 4 ] == from [ 4 ] && to [ 5 ] == from [ 5 ], "fields and the bytes between them are carried through" );
		report.same ( split_class_slots ( program, "nested" ), 0, "a class inside another is split with it" );
		report.same ( nested ( 6 ), 6239, "6000 + 100 + 130 + 5 + 4" );
		report.same ( chosen ( 1 ), 96, "a class reached through a chosen pointer stays whole" );
		report.same ( chosen ( 0 ), 29, "and the other one too" );
		report.same ( cleared ( 5 ), 7, "every field is cleared" );

	}

	back_release ( program );

}

void tests::split_classes_are_cleared_and_copied_in_part ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct request { short kind; int data; int bytes; int after; };
		struct wide { long long first; long long second; };
		struct pair { int one; int two; };
		inline void* operator new ( unsigned long long, void* at ) { return at; }
		extern "C" int last ( int a ) { request one = { }; one.data = a; return one.data; }
		extern "C" int first ( int a ) { request one = { }; one.kind = 3; one.after = a; request two = one; return two.kind + two.data + two.bytes + two.after; }
		extern "C" long long upper ( long long a ) { wide one = { a, a }; new ( reinterpret_cast < char* > ( &one ) + 4 ) pair ( ); return one.first * 3 + one.second; }
		extern "C" long long inner ( const pair* from ) { wide one = { -1, -1 }; *reinterpret_cast < pair* > ( reinterpret_cast < char* > ( &one ) + 4 ) = *from; return one.first + one.second; }
		extern "C" void outer ( pair* to, long long a ) { wide one = { a, a + 1 }; *to = *reinterpret_cast < pair* > ( reinterpret_cast < char* > ( &one ) + 4 ); }
	)", program, report ) ) {

		int32_t ( *last ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "last" ) );
		int32_t ( *first ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "first" ) );
		int64_t ( *upper ) ( int64_t ) = reinterpret_cast < int64_t ( * ) ( int64_t ) > ( back_function ( program, "upper" ) );
		int64_t ( *inner ) ( const int32_t* ) = reinterpret_cast < int64_t ( * ) ( const int32_t* ) > ( back_function ( program, "inner" ) );
		void ( *outer ) ( int32_t*, int64_t ) = reinterpret_cast < void ( * ) ( int32_t*, int64_t ) > ( back_function ( program, "outer" ) );
		const int32_t from [ 2 ] = { 5, 6 };
		int32_t to [ 3 ] = { 0, 0, 77 };

		outer ( to, 0x0000000900000001ll );
		report.same ( split_class_slots ( program, "last" ), 0, "a class whose fields are cleared one by one needs no memory, whichever of them are read" );
		report.same ( last ( 41 ), 41, "clearing the fields nothing reads stays inside the class" );
		report.same ( split_class_slots ( program, "first" ), 0, "nor does its copy" );
		report.same ( first ( 20 ), 23, "3 + 0 + 0 + 20" );
		report.same ( upper ( 0x1111111122222222ll ), 0x1111111166666666ll, "zeros over the upper half of one field and the lower half of the next leave 3 * 22222222 + 1111111100000000" );
		report.same ( inner ( from ), ( ( 5ll << 32 ) + 0xFFFFFFFFll ) + ( ( -1ll << 32 ) + 6 ), "8 bytes copied across two fields change half of each" );
		report.expect ( to [ 0 ] == 9 && to [ 1 ] == 2 && to [ 2 ] == 77, "and copied out they are the upper half of one and the lower half of the next" );

	}

	back_release ( program );

}

void tests::whole_copies_stay_in_one_piece ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct part { long long a [ 6 ]; };
		extern "C" void swapped ( part* one, part* two ) { part held = *one; *one = *two; *two = held; }
	)", program, report ) ) {

		void ( *swapped ) ( int64_t*, int64_t* ) = reinterpret_cast < void ( * ) ( int64_t*, int64_t* ) > ( back_function ( program, "swapped" ) );
		int64_t one [ 6 ] = { 1, 2, 3, 4, 5, 6 };
		int64_t two [ 6 ] = { 7, 8, 9, 10, 11, 12 };
		int64_t sum = 0;

		swapped ( one, two );

		for ( int32_t i = 0; i < 6; i++ )
			sum = sum * 3 + one [ i ] - two [ i ];

		report.same ( sum, 2184, "every difference is 6, and 6 * ( 3^6 - 1 ) / 2 is 2184" );
		report.same ( repeats_count ( program, "swapped", code::ir_op::COPY_MEMORY ), 3, "three copies of the whole" );

	}

	back_release ( program );

}

void tests::split_class_tests ( suite& into ) {

	into.add ( "small_classes_stay_out_of_memory", small_classes_stay_out_of_memory );
	into.add ( "split_classes_keep_their_meaning", split_classes_keep_their_meaning );
	into.add ( "split_classes_are_cleared_and_copied_in_part", split_classes_are_cleared_and_copied_in_part );
	into.add ( "whole_copies_stay_in_one_piece", whole_copies_stay_in_one_piece );

}