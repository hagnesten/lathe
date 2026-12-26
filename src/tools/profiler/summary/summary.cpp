#include "tools/profiler/summary/summary.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"

bool tools::summary_order::operator ( ) ( const summary_row& a, const summary_row& b ) const {

	if ( column == SUMMARY_NAME ) {

		const char* left = of ? capture_name_text ( *of, a.name ) : "";
		const char* right = of ? capture_name_text ( *of, b.name ) : "";
		int32_t i = 0;

		while ( left [ i ] && stock::lower ( left [ i ] ) == stock::lower ( right [ i ] ) )
			i++;

		uint8_t l = static_cast < uint8_t > ( stock::lower ( left [ i ] ) );
		uint8_t r = static_cast < uint8_t > ( stock::lower ( right [ i ] ) );

		return down ? l > r : l < r;

	}

	int64_t x = column == SUMMARY_CALLS ? a.calls : column == SUMMARY_SELF ? a.self : a.total;
	int64_t y = column == SUMMARY_CALLS ? b.calls : column == SUMMARY_SELF ? b.self : b.total;

	return down ? x > y : x < y;

}

void tools::summary_add ( stock::list < summary_row >& rows, const profile_mark& mark ) {

	for ( summary_row& row : rows ) {

		if ( row.name != mark.name || row.group != mark.group )
			continue;

		row.calls += ( mark.flags & FRAMES_BEGAN_BEFORE ) ? 0 : 1;
		row.self += mark.self;
		row.total += mark.length;

		return;

	}

	summary_row made;

	made.name = mark.name;
	made.group = mark.group;
	made.calls = ( mark.flags & FRAMES_BEGAN_BEFORE ) ? 0 : 1;
	made.self = mark.self;
	made.total = mark.length;
	rows.push ( made );

}

void tools::summary_rows ( const profile_frame& frame, int32_t lane, stock::list < summary_row >& out ) {

	out.clear ( );

	for ( const profile_mark& mark : frame.marks )
		if ( lane == SUMMARY_ALL_LANES || mark.lane == lane )
			summary_add ( out, mark );

}

void tools::summary_sort ( const profile_capture& of, stock::list < summary_row >& rows, int32_t column, bool down ) {

	summary_order order;

	order.of = &of;
	order.column = column;
	order.down = down;
	stock::sort_stable ( rows, order );

}

int64_t tools::summary_group_time ( const profile_frame& frame, mark_group group ) {

	int64_t total = 0;
	uint8_t wanted = static_cast < uint8_t > ( group );

	for ( const profile_mark& mark : frame.marks )
		if ( mark.group == wanted )
			total += mark.length;

	return total;

}

int64_t tools::summary_memory ( const profile_capture& of, const profile_frame& frame ) {

	int64_t total = 0;

	for ( int32_t t = 0; t < of.tags && t < FRAMES_TAGS; t++ )
		total += frame.memory [ t ];

	return total;

}

void tools::summary_recent ( const profile_capture& of, int32_t last, int32_t frames, summary_frames& out ) {

	out = summary_frames ( );

	if ( last < 0 || last >= capture_count ( of ) || frames <= 0 )
		return;

	int32_t first = stock::max ( 0, last - frames + 1 );
	int64_t spent = 0;
	int64_t slowest = 0;
	int64_t ticking = 0;
	int64_t ticks = 0;
	int64_t gpu = 0;
	int32_t gpu_frames = 0;
	int64_t draws = 0;
	int64_t triangles = 0;

	for ( int32_t i = first; i <= last; i++ ) {

		const profile_frame& one = *capture_at ( of, i );

		spent += one.length;
		slowest = stock::max ( slowest, one.length );
		ticking += summary_group_time ( one, mark_group::TICK );
		ticks += one.counts.ticks;
		draws += one.counts.draws;
		triangles += one.counts.triangles;

		for ( int32_t w = 0; w < static_cast < int32_t > ( profile_left::COUNT ); w++ )
			out.left [ w ] += static_cast < double > ( one.counts.left [ w ] );

		if ( one.gpu_done ) {

			gpu += one.gpu_length;
			gpu_frames++;

		}

		for ( const profile_mark& mark : one.marks )
			if ( mark.group == static_cast < uint8_t > ( mark_group::SYSTEM ) )
				summary_add ( out.systems, mark );

	}

	const profile_frame& newest = *capture_at ( of, last );
	double count = static_cast < double > ( last - first + 1 );

	out.frames = last - first + 1;
	out.frame_ms = static_cast < double > ( spent ) / count / 1.0e6;
	out.slowest_ms = static_cast < double > ( slowest ) / 1.0e6;
	out.fps = spent > 0 ? count * 1.0e9 / static_cast < double > ( spent ) : 0.0;
	out.tick_ms = ticks > 0 ? static_cast < double > ( ticking ) / static_cast < double > ( ticks ) / 1.0e6 : 0.0;
	out.ticks = static_cast < double > ( ticks ) / count;
	out.gpu_seen = gpu_frames > 0;
	out.gpu_ms = gpu_frames > 0 ? static_cast < double > ( gpu ) / static_cast < double > ( gpu_frames ) / 1.0e6 : 0.0;
	out.draws = static_cast < double > ( draws ) / count;
	out.triangles = static_cast < double > ( triangles ) / count;

	for ( double& left : out.left )
		left /= count;

	out.entities = newest.counts.entities;
	out.memory = summary_memory ( of, newest );

	for ( summary_row& row : out.systems ) {

		row.self = static_cast < int64_t > ( static_cast < double > ( row.self ) / count );
		row.total = static_cast < int64_t > ( static_cast < double > ( row.total ) / count );

	}

	summary_sort ( of, out.systems, SUMMARY_TOTAL, true );

}

const char* tools::summary_column_name ( int32_t column ) {

	const char* names [ SUMMARY_COLUMNS ] = { "name", "calls", "self", "total" };

	return column >= 0 && column < SUMMARY_COLUMNS ? names [ column ] : "total";

}

bool tools::summary_column_find ( const char* name, int32_t& column ) {

	for ( int32_t i = 0; i < SUMMARY_COLUMNS; i++ ) {

		if ( stock::equal ( summary_column_name ( i ), name ? name : "" ) ) {

			column = i;

			return true;

		}

	}

	return false;

}