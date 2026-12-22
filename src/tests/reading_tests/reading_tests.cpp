#include "tests/reading_tests/reading_tests.h"
#include "tests/files_tests/files_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/files/reading/reading.h"
#include "os/memory/pages/pages.h"
#include "stock/containers/list/list.h"

uint8_t tests::reading_byte ( int64_t at ) {

	uint64_t mixed = static_cast < uint64_t > ( at ) * 0x9E3779B97F4A7C15ull;

	return static_cast < uint8_t > ( ( mixed >> 56 ) ^ static_cast < uint64_t > ( at ) );

}

bool tests::reading_sample ( check& report, stock::text& folder, stock::text& path ) {

	if ( !files_scratch ( report, folder ) )
		return false;

	stock::list < uint8_t > bytes;

	bytes.resize ( READING_TESTS_FILE_SIZE );

	for ( int32_t i = 0; i < bytes.count ( ); i++ )
		bytes [ i ] = reading_byte ( i );

	path = files_in ( folder, "sample.bin" );

	return report.expect ( os::file_save ( path, bytes ) == os::file_error::NONE, "the sample file is written" );

}

bool tests::reading_matches ( const uint8_t* got, int64_t from, int64_t size ) {

	for ( int64_t i = 0; i < size; i++ )
		if ( got [ i ] != reading_byte ( from + i ) )
			return false;

	return true;

}

void tests::reads_land_whole_at_their_offsets ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	int64_t size = 0;

	report.expect ( reader.start ( ) == os::file_error::NONE && reader.running ( ), "a reader starts" );
	report.expect ( reader.open ( path, file ) == os::file_error::NONE && file >= 0, "the file opens" );
	report.expect ( reader.file_size ( file, size ) == os::file_error::NONE && size == READING_TESTS_FILE_SIZE, "its size is known" );

	int64_t offsets [ 4 ] = { 0, 4096, 1000003, READING_TESTS_FILE_SIZE - 70000 };
	int64_t sizes [ 4 ] = { 512, 65536, 1500000, 70000 };
	stock::list < uint8_t > buffers [ 4 ];
	uint64_t tickets [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ ) {

		buffers [ i ].resize ( static_cast < int32_t > ( sizes [ i ] ) );
		report.expect ( reader.queue ( file, offsets [ i ], buffers [ i ].data ( ), sizes [ i ], 0, tickets [ i ] ) == os::file_error::NONE && tickets [ i ] != 0, "a read is queued" );

	}

	for ( int32_t i = 3; i >= 0; i-- ) {

		os::read_result got;

		report.expect ( reader.wait ( tickets [ i ], got ), "the read finishes" );
		report.expect ( got.error == os::file_error::NONE && got.got == sizes [ i ], "all of it arrives" );
		report.expect ( reading_matches ( buffers [ i ].data ( ), offsets [ i ], sizes [ i ] ), "the bytes are the file's bytes at that offset" );

	}

	os::read_result again;

	report.expect ( reader.poll ( tickets [ 0 ], again ) && again.error == os::file_error::BAD_REQUEST, "a ticket is good for one result" );
	report.same ( reader.unfinished ( ), 0, "nothing is left unfinished" );
	report.expect ( reader.close ( file ) == os::file_error::NONE, "the file closes" );
	reader.stop ( );
	report.expect ( !reader.running ( ), "the reader stops" );
	files_clean ( report, folder );

}

void tests::reads_past_the_end_stop_short ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	stock::list < uint8_t > buffer;
	uint64_t ticket = 0;
	os::read_result got;

	reader.start ( );
	reader.open ( path, file );
	buffer.resize ( 10000 );
	reader.queue ( file, READING_TESTS_FILE_SIZE - 300, buffer.data ( ), 10000, 0, ticket );
	report.expect ( reader.wait ( ticket, got ) && got.error == os::file_error::NONE && got.got == 300, "a read over the end gets what is there" );
	report.expect ( reading_matches ( buffer.data ( ), READING_TESTS_FILE_SIZE - 300, 300 ), "and it is right" );
	reader.queue ( file, READING_TESTS_FILE_SIZE + 5000, buffer.data ( ), 100, 0, ticket );
	report.expect ( reader.wait ( ticket, got ) && got.error == os::file_error::NONE && got.got == 0, "a read wholly past the end gets nothing" );
	reader.queue ( file, 10, buffer.data ( ), 0, 0, ticket );
	report.expect ( reader.poll ( ticket, got ) && got.error == os::file_error::NONE && got.got == 0, "an empty read is finished at once" );
	reader.close ( file );
	reader.stop ( );
	files_clean ( report, folder );

}

void tests::bad_reads_are_refused ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	uint8_t byte = 0;
	uint64_t ticket = 0;

	report.expect ( reader.open ( path, file ) == os::file_error::CLOSED, "a reader that is not started refuses" );
	reader.start ( );
	report.expect ( reader.open ( files_in ( folder, "missing.bin" ), file ) == os::file_error::NOT_FOUND && file == -1, "a missing file is not found" );
	reader.open ( path, file );
	report.expect ( reader.queue ( file + 7, 0, &byte, 1, 0, ticket ) == os::file_error::BAD_REQUEST, "an unknown file is refused" );
	report.expect ( reader.queue ( file, -1, &byte, 1, 0, ticket ) == os::file_error::BAD_REQUEST, "a negative offset is refused" );
	report.expect ( reader.queue ( file, 0, nullptr, 1, 0, ticket ) == os::file_error::BAD_REQUEST, "a missing buffer is refused" );
	report.expect ( reader.queue ( file, 0, &byte, -4, 0, ticket ) == os::file_error::BAD_REQUEST, "a negative size is refused" );

	os::read_result got;

	report.expect ( reader.poll ( 0x77700000001ull, got ) && got.error == os::file_error::BAD_REQUEST, "an unknown ticket is refused" );
	report.expect ( reader.close ( file ) == os::file_error::NONE && reader.close ( file ) == os::file_error::BAD_REQUEST, "a file closes once" );
	reader.stop ( );
	files_clean ( report, folder );

}

void tests::waiting_reads_go_by_priority_then_order ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	stock::list < uint8_t > buffers [ 5 ];
	uint64_t tickets [ 5 ] = { };
	int32_t priorities [ 5 ] = { 0, 0, 0, 9, 4 };

	reader.start ( 1 );
	reader.open ( path, file );

	for ( int32_t i = 0; i < 5; i++ ) {

		buffers [ i ].resize ( 300000 );
		reader.queue ( file, i * 300000, buffers [ i ].data ( ), 300000, priorities [ i ], tickets [ i ] );

	}

	report.same ( reader.unfinished ( ), 5, "five reads are waiting or running" );

	int64_t order [ 5 ] = { };

	for ( int32_t i = 0; i < 5; i++ ) {

		os::read_result got;

		reader.wait ( tickets [ i ], got );
		order [ i ] = got.order;
		report.expect ( got.got == 300000 && reading_matches ( buffers [ i ].data ( ), i * 300000, 300000 ), "every read is whole and right" );

	}

	report.expect ( order [ 0 ] < order [ 3 ] && order [ 3 ] < order [ 4 ] && order [ 4 ] < order [ 1 ] && order [ 1 ] < order [ 2 ], "the first runs at once, then the highest priority, then the rest in queue order" );
	reader.close ( file );
	reader.stop ( );
	files_clean ( report, folder );

}

void tests::reads_can_be_canceled_waiting_or_running ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;
	uint64_t running = 0;
	uint64_t waiting = 0;
	os::read_result got;

	reader.start ( 1 );
	reader.open ( path, file );
	first.resize ( READING_TESTS_FILE_SIZE );
	second.resize ( 4096 );
	reader.queue ( file, 0, first.data ( ), READING_TESTS_FILE_SIZE, 0, running );
	reader.queue ( file, 0, second.data ( ), 4096, 0, waiting );
	report.expect ( reader.cancel ( waiting ), "a waiting read can be canceled" );
	report.expect ( reader.poll ( waiting, got ) && got.error == os::file_error::CANCELED && got.got == 0, "it finishes as canceled without reading" );
	reader.cancel ( running );
	report.expect ( reader.wait ( running, got ), "a running read finishes after a cancel" );
	report.expect ( got.error == os::file_error::CANCELED || ( got.error == os::file_error::NONE && got.got == READING_TESTS_FILE_SIZE ), "either canceled or, if it was already done, whole" );
	report.expect ( !reader.cancel ( running ), "a collected read cannot be canceled" );
	report.same ( reader.unfinished ( ), 0, "nothing is left" );
	reader.close ( file );
	reader.stop ( );
	files_clean ( report, folder );

}

void tests::many_small_reads_all_arrive ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	stock::list < uint8_t > buffer;
	stock::list < uint64_t > tickets;
	stock::list < int64_t > offsets;
	uint64_t state = 12345;
	int32_t wrong = 0;

	reader.start ( 16 );
	reader.open ( path, file );
	buffer.resize ( 2000 * 777 );

	for ( int32_t i = 0; i < 2000; i++ ) {

		state = state * 6364136223846793005ull + 1442695040888963407ull;

		int64_t offset = static_cast < int64_t > ( ( state >> 20 ) % static_cast < uint64_t > ( READING_TESTS_FILE_SIZE - 777 ) );
		uint64_t ticket = 0;

		reader.queue ( file, offset, buffer.data ( ) + i * 777, 777, static_cast < int32_t > ( state & 3 ), ticket );
		tickets.push ( ticket );
		offsets.push ( offset );

	}

	for ( int32_t i = 0; i < 2000; i++ ) {

		os::read_result got;

		if ( !reader.wait ( tickets [ i ], got ) || got.got != 777 || !reading_matches ( buffer.data ( ) + i * 777, offsets [ i ], 777 ) )
			wrong++;

	}

	report.same ( wrong, 0, "two thousand reads at random offsets all arrive right" );
	reader.close ( file );
	reader.stop ( );
	files_clean ( report, folder );

}

void tests::uncached_reads_need_aligned_pieces ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	os::file_reader reader;
	int32_t file = -1;
	uint64_t ticket = 0;
	uint8_t* aligned = static_cast < uint8_t* > ( os::pages_take ( 65536 ) );
	os::read_result got;

	reader.start ( );
	report.expect ( reader.open ( path, file, true ) == os::file_error::NONE, "a file opens without the system cache" );
	report.expect ( reader.queue ( file, 100, aligned, 4096, 0, ticket ) == os::file_error::BAD_REQUEST, "an unaligned offset is refused" );
	report.expect ( reader.queue ( file, 4096, aligned, 1000, 0, ticket ) == os::file_error::BAD_REQUEST, "an unaligned size is refused" );
	report.expect ( reader.queue ( file, 4096, aligned + 8, 4096, 0, ticket ) == os::file_error::BAD_REQUEST, "an unaligned buffer is refused" );
	report.expect ( reader.queue ( file, 8192, aligned, 65536, 0, ticket ) == os::file_error::NONE, "an aligned read is queued" );
	report.expect ( reader.wait ( ticket, got ) && got.error == os::file_error::NONE && got.got == 65536, "and arrives whole" );
	report.expect ( reading_matches ( aligned, 8192, 65536 ), "with the right bytes" );
	reader.close ( file );
	reader.stop ( );
	os::pages_give ( aligned, 65536 );
	files_clean ( report, folder );

}

void tests::readers_stop_with_reads_in_flight ( check& report ) {

	stock::text folder;
	stock::text path;

	if ( !reading_sample ( report, folder, path ) )
		return;

	stock::list < uint8_t > buffer;
	os::file alone;
	int32_t file = -1;
	uint64_t ticket = 0;

	buffer.resize ( READING_TESTS_FILE_SIZE * 2 );

	{

		os::file_reader reader;

		reader.start ( 4 );
		reader.open ( path, file );

		for ( int32_t i = 0; i < 8; i++ )
			reader.queue ( file, 0, buffer.data ( ) + ( i % 2 ) * READING_TESTS_FILE_SIZE, READING_TESTS_FILE_SIZE, 0, ticket );

		report.expect ( reader.close ( file ) == os::file_error::BUSY, "a file with reads in flight cannot close" );
		report.expect ( alone.open ( path, os::file_mode::UPDATE, os::file_share::NONE ) == os::file_error::BUSY, "the reader holds its files while it runs" );

	}

	report.expect ( alone.open ( path, os::file_mode::UPDATE, os::file_share::NONE ) == os::file_error::NONE, "and a reader going out of scope lets go of them" );
	alone.close ( );
	files_clean ( report, folder );

}

void tests::reading_tests ( suite& into ) {

	into.add ( "reads_land_whole_at_their_offsets", reads_land_whole_at_their_offsets );
	into.add ( "reads_past_the_end_stop_short", reads_past_the_end_stop_short );
	into.add ( "bad_reads_are_refused", bad_reads_are_refused );
	into.add ( "waiting_reads_go_by_priority_then_order", waiting_reads_go_by_priority_then_order );
	into.add ( "reads_can_be_canceled_waiting_or_running", reads_can_be_canceled_waiting_or_running );
	into.add ( "many_small_reads_all_arrive", many_small_reads_all_arrive );
	into.add ( "uncached_reads_need_aligned_pieces", uncached_reads_need_aligned_pieces );
	into.add ( "readers_stop_with_reads_in_flight", readers_stop_with_reads_in_flight );

}