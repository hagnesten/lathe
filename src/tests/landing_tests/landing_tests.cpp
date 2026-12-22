#include "tests/landing_tests/landing_tests.h"
#include "code/compile/back/landings/landings.h"
#include "code/compile/debug/frames/frames.h"
#include "stock/memory/bytes/bytes.h"

void tests::landings_list_calls_and_what_they_catch ( check& report ) {

	const uint8_t wanted [ ] = {

		0xFF, 0x9B, 52,
		0x01, 30,
		0, 9, 0, 0,
		9, 1, 100, 1,
		10, 9, 0, 0,
		19, 1, 110, 7,
		20, 4, 0, 0,
		24, 1, 0x8A, 0x01, 0,
		25, 0xAF, 0x01, 0, 0,
		1, 1, 2, 1, 0, 0,
		3, 0,
		0, 0, 0, 0,
		4, 0, 0, 0,
		4, 0, 0, 0

	};
	const int32_t calls [ 9 ] = { 10, 100, 0, 20, 110, 1, 25, 138, 2 };
	code::ir_function from;
	code::assembled_function out;

	from.handler = 9;
	from.catches.push ( { 7, 0, 1 } );
	from.catches.push ( { 8, 0, 2 } );
	from.catches.push ( { -1, IR_CATCH_ENDS, 0 } );
	from.pads.push ( { 0, 0, 2 } );
	from.pads.push ( { 1, 2, 1 } );
	from.pads.push ( { 2, 3, 0 } );
	out.bytes.fill ( 200, 0x90 );

	out.landing.add ( calls, 9 );

	code::landings_write ( from, out );

	report.expect ( out.unwind.count ( ) == sizeof ( wanted ) && stock::bytes_equal ( out.unwind.data ( ), wanted, sizeof ( wanted ) ), "each call has its landing pad and the types it takes, and the code between the calls has none" );
	report.expect ( out.handler == 9 && out.unwind_relocations.count ( ) == 2 && out.unwind_relocations [ 0 ].offset == 47 && out.unwind_relocations [ 0 ].symbol == 8 && out.unwind_relocations [ 1 ].offset == 51 && out.unwind_relocations [ 1 ].symbol == 7, "the types stand in reverse at the end of the table" );

}

void tests::frames_follow_the_stack ( check& report ) {

	const uint8_t wanted [ ] = {

		0x41, 0x0E, 16, 0x83, 2,
		0x47, 0x0E, 80,
		0x43, 0x0D, 6,
		0x04, 89, 0, 0, 0, 0x0A,
		0x47, 0x0C, 7, 16,
		0x41, 0x0E, 8, 0xC3,
		0x41, 0x0B

	};
	stock::list < code::encoded_move > moves;
	stock::list < uint8_t > out;

	moves.push ( { 1, code::frame_move::PUSHED, MACHINE_RBX, 16 } );
	moves.push ( { 8, code::frame_move::GROWN, -1, 80 } );
	moves.push ( { 11, code::frame_move::BASED, MACHINE_RBP, 0 } );
	moves.push ( { 100, code::frame_move::LEAVING, -1, 0 } );
	moves.push ( { 107, code::frame_move::SHRUNK, -1, 16 } );
	moves.push ( { 108, code::frame_move::POPPED, MACHINE_RBX, 8 } );
	moves.push ( { 109, code::frame_move::LEFT, -1, 0 } );
	code::frames_moves ( moves, out );

	report.expect ( out.count ( ) == sizeof ( wanted ) && stock::bytes_equal ( out.data ( ), wanted, sizeof ( wanted ) ), "the caller's frame is measured from rsp, then from rbp once it is set, and from rsp again on the way out" );

}

void tests::landing_tests ( suite& into ) {

	into.add ( "landings_list_calls_and_what_they_catch", landings_list_calls_and_what_they_catch );
	into.add ( "frames_follow_the_stack", frames_follow_the_stack );

}