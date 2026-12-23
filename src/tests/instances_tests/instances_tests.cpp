#include "tests/instances_tests/instances_tests.h"
#include "gpu/frames/frames.h"
#include "gpu/resources/resources.h"
#include "graphics/instances/instances.h"
#include "stock/strings/writer/writer.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"

void tests::instances_leave_the_frame_before_alone ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::instance_memory memory;
	uint8_t* taken [ INSTANCES_TEST_FRAMES ] [ 2 ] = { };
	bool kept = true;
	bool apart = true;

	for ( int32_t f = 0; f < INSTANCES_TEST_FRAMES; f++ ) {

		gpu::frame_begin ( on );

		for ( int32_t i = 0; i < 2; i++ ) {

			int64_t offset = 0;

			taken [ f ] [ i ] = graphics::instances_take ( on, memory, INSTANCES_TEST_BYTES, offset );

			for ( int32_t b = 0; taken [ f ] [ i ] && b < INSTANCES_TEST_BYTES; b++ )
				taken [ f ] [ i ] [ b ] = static_cast < uint8_t > ( f * 2 + i + 1 );

		}

		apart = apart && taken [ f ] [ 0 ] && taken [ f ] [ 1 ] && taken [ f ] [ 0 ] != taken [ f ] [ 1 ];

		for ( int32_t i = 0; f > 0 && i < 2; i++ )
			for ( int32_t b = 0; b < INSTANCES_TEST_BYTES; b++ )
				kept = kept && taken [ f - 1 ] [ i ] && taken [ f - 1 ] [ i ] [ b ] == static_cast < uint8_t > ( f * 2 + i - 1 );

		gpu::frame_end ( on );

	}

	report.expect ( apart, "two takes in one frame are given different places" );
	report.expect ( kept, "what the frame before wrote is still there while the next frame is written, as the graphics card may still be reading it" );
	report.expect ( taken [ 5 ] [ 0 ] == taken [ 3 ] [ 0 ] && taken [ 4 ] [ 0 ] == taken [ 2 ] [ 0 ], "and the same two rooms are used in turn, so later frames make no more memory" );
	graphics::instances_drop ( on, memory );
	gpu::device_close ( on );

}

void tests::instances_shrink_after_a_large_scene ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::instance_memory memory;
	int64_t large = 0;
	uint32_t steady = 0;
	bool same = true;

	for ( int32_t f = 0; f < INSTANCES_SETTLE_FRAMES * 4; f++ ) {

		int64_t offset = 0;

		gpu::frame_begin ( on );
		graphics::instances_take ( on, memory, f < 4 ? INSTANCES_TEST_LARGE : INSTANCES_TEST_BYTES, offset );
		gpu::frame_end ( on );

		if ( f == 3 )
			large = memory.capacity + memory.resting_capacity;

		if ( f == INSTANCES_SETTLE_FRAMES * 3 )
			steady = memory.buffer.value;

		if ( f > INSTANCES_SETTLE_FRAMES * 3 )
			same = same && ( f % 2 == 0 ? memory.buffer.value : memory.resting.value ) == steady;

	}

	report.expect ( large >= INSTANCES_TEST_LARGE * 2 && large <= INSTANCES_TEST_LARGE * 5 / 2, "a large scene has a quarter to spare for each of the two frames and no more" );
	report.same ( memory.capacity + memory.resting_capacity, INSTANCES_FIRST_BYTES * 2, "and gives its memory back once it is gone" );
	report.expect ( same, "a scene that stays the same keeps its memory" );
	graphics::instances_drop ( on, memory );
	gpu::device_close ( on );

}

void tests::instances_tell_what_a_frame_still_reads ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	gpu::buffer_desc desc;
	const bool expected [ 4 ] = { false, true, false, false };

	desc.size = INSTANCES_TEST_BYTES;
	desc.uses = GPU_BUFFER_COPY_SOURCE;
	desc.memory = gpu::memory_kind::UPLOAD;

	gpu::buffer from = gpu::buffer_make ( on, desc );

	desc.uses = GPU_BUFFER_COPY_TARGET;
	desc.memory = gpu::memory_kind::GPU;

	gpu::buffer into = gpu::buffer_make ( on, desc );

	for ( int32_t f = 0; f < 4; f++ ) {

		gpu::frame_begin ( on );
		report.expect ( gpu::buffer_in_flight ( on, from ) == expected [ f ], stock::writer ( ).add ( "frame " ).number ( f + 1 ).add ( expected [ f ] ? " may not write what the frame before reads" : " may write" ).take ( ).get ( ) );

		gpu::commands list = gpu::commands_begin ( on );

		if ( f == 0 )
			report.expect ( gpu::copy_buffer ( list, from, 0, into, 0, INSTANCES_TEST_BYTES ), "the first frame reads the buffer" );

		gpu::commands_submit ( on, list );
		gpu::frame_end ( on );

	}

	gpu::buffer_destroy ( on, from );
	gpu::buffer_destroy ( on, into );
	gpu::device_close ( on );

}

void tests::instances_tests ( suite& into ) {

	into.add ( "instances_leave_the_frame_before_alone", instances_leave_the_frame_before_alone );
	into.add ( "instances_shrink_after_a_large_scene", instances_shrink_after_a_large_scene );
	into.add ( "instances_tell_what_a_frame_still_reads", instances_tell_what_a_frame_still_reads );

}