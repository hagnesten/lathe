#include "tests/profiler_files_tests/profiler_files_tests.h"
#include "tests/profiler_tests/profiler_tests.h"
#include "tools/profiler/marks/marks.h"
#include "tools/profiler/summary/summary.h"
#include "tools/profiler/saving/saving.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::profiler_sample ( tools::profile_capture& capture ) {

	if ( !tools::capture_start ( capture, 8 ) )
		return false;

	for ( int32_t f = 0; f < 4; f++ ) {

		{

			tools::mark_scope outer ( "sample outer", tools::mark_group::TICK );
			tools::mark_scope inner ( "sample system", tools::mark_group::SYSTEM, 7 );

			profiler_wait ( 100000 );

		}

		tools::profile_counts counts;

		counts.draws = 10 + f;
		counts.triangles = 1000 + f;
		counts.entities = 5;
		counts.gpu_frame = static_cast < uint64_t > ( 100 + f );
		counts.voices = 3 + f;
		counts.silent_voices = f;

		tools::profile_level level;

		level.name = tools::capture_name ( capture, "music" );
		level.decibels = -6.5f - static_cast < float > ( f );
		counts.levels.push ( level );
		tools::capture_frame ( capture, counts );

	}

	tools::gpu_pass_in passes [ 2 ];

	passes [ 0 ].name = "shadows";
	passes [ 0 ].start = 0;
	passes [ 0 ].length = 120000;
	passes [ 1 ].name = "scene";
	passes [ 1 ].start = 130000;
	passes [ 1 ].length = 450000;

	bool fine = tools::capture_gpu ( capture, 102, passes, 2 );

	tools::capture_pause ( capture );

	return fine;

}

void tests::profiler_reseal ( stock::list < uint8_t >& bytes ) {

	bytes.cut ( bytes.count ( ) - 4 );
	tools::saving_seal ( bytes );

}

bool tests::profiler_refused ( const stock::list < uint8_t >& bytes, const char* phrase, stock::text& why ) {

	tools::profile_capture read;

	why = stock::text ( );

	return !tools::saving_read ( bytes.data ( ), bytes.count ( ), read, why ) && why.find ( phrase ) >= 0;

}

bool tests::profiler_same ( const tools::profile_capture& a, const tools::profile_capture& b ) {

	if ( tools::capture_count ( a ) != tools::capture_count ( b ) || a.lanes.count ( ) != b.lanes.count ( ) || a.tags != b.tags || !( a.gpu_note == b.gpu_note ) || !( a.network_note == b.network_note ) )
		return false;

	for ( int32_t l = 0; l < a.lanes.count ( ); l++ )
		if ( !( a.lanes [ l ].name == b.lanes [ l ].name ) || a.lanes [ l ].thread != b.lanes [ l ].thread )
			return false;

	for ( int32_t t = 0; t < a.tags; t++ )
		if ( !( a.tag_names [ t ] == b.tag_names [ t ] ) )
			return false;

	for ( int32_t i = 0; i < tools::capture_count ( a ); i++ ) {

		const tools::profile_frame& x = *tools::capture_at ( a, i );
		const tools::profile_frame& y = *tools::capture_at ( b, i );

		if ( x.number != y.number || x.start != y.start || x.length != y.length || x.counts.draws != y.counts.draws || x.counts.triangles != y.counts.triangles || x.counts.entities != y.counts.entities || x.counts.ticks != y.counts.ticks || x.counts.gpu_frame != y.counts.gpu_frame || x.counts.voices != y.counts.voices || x.counts.silent_voices != y.counts.silent_voices || x.gpu_done != y.gpu_done || x.gpu_length != y.gpu_length )
			return false;

		if ( x.marks.count ( ) != y.marks.count ( ) || x.passes.count ( ) != y.passes.count ( ) || x.counts.levels.count ( ) != y.counts.levels.count ( ) )
			return false;

		for ( int32_t l = 0; l < x.counts.levels.count ( ); l++ )
			if ( x.counts.levels [ l ].decibels != y.counts.levels [ l ].decibels || !stock::equal ( tools::capture_name_text ( a, x.counts.levels [ l ].name ), tools::capture_name_text ( b, y.counts.levels [ l ].name ) ) )
				return false;

		for ( int32_t t = 0; t < a.tags; t++ )
			if ( x.memory [ t ] != y.memory [ t ] || x.blocks [ t ] != y.blocks [ t ] )
				return false;

		for ( int32_t m = 0; m < x.marks.count ( ); m++ ) {

			const tools::profile_mark& p = x.marks [ m ];
			const tools::profile_mark& q = y.marks [ m ];

			if ( p.start != q.start || p.length != q.length || p.self != q.self || p.lane != q.lane || p.depth != q.depth || p.group != q.group || p.value != q.value || p.flags != q.flags || !stock::equal ( tools::capture_name_text ( a, p.name ), tools::capture_name_text ( b, q.name ) ) )
				return false;

		}

		for ( int32_t p = 0; p < x.passes.count ( ); p++ )
			if ( x.passes [ p ].start != y.passes [ p ].start || x.passes [ p ].length != y.passes [ p ].length || x.passes [ p ].depth != y.passes [ p ].depth || !stock::equal ( tools::capture_name_text ( a, x.passes [ p ].name ), tools::capture_name_text ( b, y.passes [ p ].name ) ) )
				return false;

	}

	return true;

}

void tests::profiler_captures_round_trip ( check& report ) {

	tools::profile_capture capture;
	tools::profile_capture read;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !report.expect ( profiler_sample ( capture ), "a capture of four frames is recorded" ) ) {

		tools::capture_stop ( capture );

		return;

	}

	tools::saving_write ( capture, bytes );
	report.expect ( tools::saving_read ( bytes.data ( ), bytes.count ( ), read, why ), why.get ( ) );
	report.expect ( profiler_same ( capture, read ) && read.opened_file && !read.recording, "every frame, marker, pass, count and memory sample reads back the same" );

	stock::text root;

	if ( report.expect ( os::folder_temp_make ( "lathe-profile", root ) == os::file_error::NONE, "a temporary folder is made" ) ) {

		stock::text path = stock::path_join ( root, stock::text ( "run.profile" ) );
		tools::profile_capture opened;

		report.expect ( tools::saving_save ( capture, path, why ) && tools::saving_open ( path, opened, why ) && profiler_same ( capture, opened ), why.empty ( ) ? "a saved capture opens again the same" : why.get ( ) );
		os::folder_remove_tree ( root );

	}

	tools::capture_stop ( capture );

}

void tests::profiler_refuses_long_files_before_reading ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-profile", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.profile" );
	stock::text why;
	tools::profile_capture opened;
	os::file made;

	report.expect ( made.open ( path, os::file_mode::WRITE ) == os::file_error::NONE && made.truncate ( PROFILER_TESTS_LONG ) == os::file_error::NONE, "a file of 3 GB with nothing in it is made" );
	made.close ( );
	report.expect ( !tools::saving_open ( path, opened, why ), "a file past the limit is refused" );
	report.same ( why, stock::writer ( ).add ( path ).add ( " is 3.0 GB; a profile is at most 1.0 GB" ).get ( ), "and the reason names its size and the limit, though it is longer than a file that loads whole" );
	os::folder_remove_tree ( root );

}

void tests::profiler_refuses_damaged_captures_with_reasons ( check& report ) {

	tools::profile_capture capture;
	stock::list < uint8_t > good;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !report.expect ( profiler_sample ( capture ), "a capture is recorded" ) ) {

		tools::capture_stop ( capture );

		return;

	}

	tools::saving_write ( capture, good );

	bytes = good;
	bytes.cut ( 20 );
	report.expect ( profiler_refused ( bytes, "shorter than a Lathe profile header", why ), why.get ( ) );

	bytes = good;
	bytes [ 0 ] = 'X';
	report.expect ( profiler_refused ( bytes, "magic number", why ), why.get ( ) );

	bytes = good;
	stock::write_le32 ( bytes.data ( ) + 8, PROFILE_VERSION + 1 );
	report.expect ( profiler_refused ( bytes, "version 5", why ), why.get ( ) );

	bytes = good;
	bytes [ bytes.count ( ) / 2 ] ^= 0x5A;
	report.expect ( profiler_refused ( bytes, "checksum", why ), why.get ( ) );

	bytes = good;
	stock::write_le32 ( bytes.data ( ) + 12, 5000 );
	profiler_reseal ( bytes );
	report.expect ( profiler_refused ( bytes, "5000 frames, more than 4000", why ), why.get ( ) );

	bytes = good;
	bytes.cut ( bytes.count ( ) - 8 );
	tools::saving_seal ( bytes );
	report.expect ( profiler_refused ( bytes, "claims 1 bus levels, more than the file has left", why ), why.get ( ) );

	bytes = good;
	bytes.cut ( bytes.count ( ) - 14 );
	tools::saving_seal ( bytes );
	report.expect ( profiler_refused ( bytes, "cut short", why ), why.get ( ) );

	bytes = good;
	bytes.cut ( bytes.count ( ) - 4 );

	const uint8_t extra [ 4 ] = { 1, 2, 3, 4 };

	bytes.add ( extra, 4 );
	tools::saving_seal ( bytes );
	report.expect ( profiler_refused ( bytes, "left over", why ), why.get ( ) );

	tools::profile_frame& first = *tools::capture_at ( capture, 0 );
	tools::profile_mark kept = first.marks [ 0 ];

	first.marks [ 0 ].name = 999;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "names entry 999", why ), why.get ( ) );

	first.marks [ 0 ] = kept;
	first.marks [ 0 ].lane = 77;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "is on lane 77", why ), why.get ( ) );

	first.marks [ 0 ] = kept;
	first.marks [ 0 ].start = first.length + 5;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "does not fit inside its frame", why ), why.get ( ) );

	first.marks [ 0 ] = kept;
	first.marks [ 0 ].self = first.marks [ 0 ].length + 1;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "does not fit inside its frame", why ), why.get ( ) );

	first.marks [ 0 ] = kept;
	first.marks [ 0 ].group = 40;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "kind or flags", why ), why.get ( ) );

	first.marks [ 0 ] = kept;

	uint64_t number = first.number;

	first.number = tools::capture_at ( capture, 1 )->number;
	tools::saving_write ( capture, bytes );
	report.expect ( profiler_refused ( bytes, "not after the frame before it", why ), why.get ( ) );

	first.number = number;
	tools::saving_write ( capture, bytes );
	report.expect ( !profiler_refused ( bytes, "", why ), "and the capture put back is read again" );

	tools::capture_stop ( capture );

}

void tests::profiler_survives_mutated_captures ( check& report ) {

	tools::profile_capture capture;
	stock::list < uint8_t > good;
	stock::random_state dice = stock::random_seeded ( 0x9F0F11E, 3 );
	int32_t read = 0;
	int32_t refused = 0;
	int32_t deeper = 0;
	bool quiet = true;

	if ( !report.expect ( profiler_sample ( capture ), "a capture is recorded" ) ) {

		tools::capture_stop ( capture );

		return;

	}

	tools::saving_write ( capture, good );

	for ( int32_t round = 0; round < PROFILER_TESTS_MUTATIONS; round++ ) {

		stock::list < uint8_t > bytes = good;
		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( dice, 4 ) );

		for ( int32_t c = 0; c < changes; c++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 7 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		if ( round % 2 == 1 && bytes.count ( ) > 4 )
			profiler_reseal ( bytes );

		tools::profile_capture opened;
		stock::text why;

		if ( tools::saving_read ( bytes.data ( ), bytes.count ( ), opened, why ) ) {

			read++;

			stock::list < tools::summary_row > rows;
			tools::summary_frames recent;

			for ( int32_t i = 0; i < tools::capture_count ( opened ); i++ )
				tools::summary_rows ( *tools::capture_at ( opened, i ), SUMMARY_ALL_LANES, rows );

			tools::summary_recent ( opened, tools::capture_count ( opened ) - 1, 30, recent );

		} else {

			refused++;
			quiet = quiet && !why.empty ( );
			deeper += why.find ( "checksum" ) < 0 && why.find ( "header" ) < 0 ? 1 : 0;

		}

	}

	stock::writer said;

	said.add ( "3000 damaged copies are read or refused with a reason, never crashing: " ).number ( read ).add ( " read, " ).number ( refused ).add ( " refused, " ).number ( deeper ).add ( " of them past the checksum" );
	report.expect ( quiet && read + refused == PROFILER_TESTS_MUTATIONS && refused > 0 && deeper > 100, said.get ( ) );

	tools::capture_stop ( capture );

}

void tests::profiler_files_tests ( suite& into ) {

	into.add ( "profiler_captures_round_trip", profiler_captures_round_trip );
	into.add ( "profiler_refuses_long_files_before_reading", profiler_refuses_long_files_before_reading );
	into.add ( "profiler_refuses_damaged_captures_with_reasons", profiler_refuses_damaged_captures_with_reasons );
	into.add ( "profiler_survives_mutated_captures", profiler_survives_mutated_captures );

}