#include "play/passing/passing.h"
#include "play/gesturing/gesturing.h"
#include "animation/skeletal/sending/sending.h"
#include "stock/math/scalar/scalar.h"

play::passing_place play::passing_find ( const animation::machine& made, uint32_t gesture, uint32_t section ) {

	passing_place out;

	out.gesture = gesture != 0 ? animation::gestures_find ( made, gesture ) : -1;

	if ( out.gesture >= 0 )
		out.section = section != 0 ? animation::gestures_section_find ( made.gestures [ out.gesture ], section ) : 0;

	return out;

}

void play::passing_write ( const animation::machine& made, const lathe::gesture_3d& run, stock::pack_writer& out ) {

	passing_place asked = passing_find ( made, run.start ? run.gesture : 0, run.section );
	passing_place now = passing_find ( made, run.now_gesture, run.now_section );
	passing_place left = passing_find ( made, run.left_gesture, run.left_section );
	bool starts = asked.section >= 0;
	bool goes = now.section >= 0;

	out.flag ( starts || goes );

	if ( !starts && !goes )
		return;

	out.flag ( starts );

	if ( starts )
		passing_write_section ( asked, out );

	out.flag ( run.speed != 1.0f );

	if ( run.speed != 1.0f )
		out.f32 ( run.speed );

	out.flag ( goes );

	if ( !goes )
		return;

	passing_write_section ( now, out );
	out.f32 ( run.time );
	out.flag ( run.playing );
	out.flag ( run.ending );
	out.flag ( run.weight < 1.0f );

	if ( run.weight < 1.0f )
		out.f32 ( run.weight );

	int32_t next = run.next != 0 ? animation::gestures_section_find ( made.gestures [ now.gesture ], run.next ) : -1;

	out.flag ( next >= 0 );

	if ( next >= 0 )
		out.bits ( static_cast < uint32_t > ( next ), PASSING_SECTION_BITS );

	out.flag ( left.section >= 0 );

	if ( left.section < 0 )
		return;

	passing_write_section ( left, out );
	out.f32 ( run.left_time );
	out.f32 ( run.faded );

}

void play::passing_write_section ( const passing_place& at, stock::pack_writer& out ) {

	out.bits ( static_cast < uint32_t > ( at.gesture ), PASSING_GESTURE_BITS );
	out.bits ( static_cast < uint32_t > ( at.section ), PASSING_SECTION_BITS );

}

bool play::passing_read ( const animation::shelf_model& model, const animation::machine& made, stock::pack_reader& from, lathe::gesture_3d& run ) {

	lathe::gesture_3d taken;

	taken.gesture = run.gesture;
	taken.section = run.section;
	taken.start = false;

	if ( !from.flag ( ) ) {

		taken.speed = run.speed;

		if ( !from.failed )
			run = taken;

		return !from.failed;

	}

	taken.start = from.flag ( );

	if ( taken.start )
		passing_read_section ( made, from, taken.gesture, taken.section );

	taken.speed = from.flag ( ) ? animation::sending_number_read ( from, -stock::float_most, stock::float_most ) : 1.0f;

	if ( from.flag ( ) ) {

		passing_read_section ( made, from, taken.now_gesture, taken.now_section );
		taken.time = passing_read_time ( model, made, taken.now_gesture, taken.now_section, from );
		taken.playing = from.flag ( );
		taken.ending = from.flag ( );
		taken.weight = from.flag ( ) ? animation::sending_number_read ( from, 0.0f, 1.0f ) : 1.0f;

		if ( from.flag ( ) ) {

			int32_t next = static_cast < int32_t > ( from.bits ( PASSING_SECTION_BITS ) );
			int32_t found = animation::gestures_find ( made, taken.now_gesture );

			if ( found < 0 || next >= made.gestures [ found ].sections.count ( ) )
				from.failed = true;
			else
				taken.next = made.gestures [ found ].sections [ next ].key;

		}

		if ( from.flag ( ) ) {

			passing_read_section ( made, from, taken.left_gesture, taken.left_section );
			taken.left_time = passing_read_time ( model, made, taken.left_gesture, taken.left_section, from );
			taken.faded = animation::sending_number_read ( from, 0.0f, stock::float_most );

		}

	}

	if ( from.failed )
		return false;

	run = taken;

	return true;

}

void play::passing_read_section ( const animation::machine& made, stock::pack_reader& from, uint32_t& gesture, uint32_t& section ) {

	int32_t found = static_cast < int32_t > ( from.bits ( PASSING_GESTURE_BITS ) );
	int32_t part = static_cast < int32_t > ( from.bits ( PASSING_SECTION_BITS ) );

	if ( found >= made.gestures.count ( ) || part >= made.gestures [ found ].sections.count ( ) ) {

		from.failed = true;

		return;

	}

	gesture = made.gestures [ found ].key;
	section = made.gestures [ found ].sections [ part ].key;

}

float play::passing_read_time ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section, stock::pack_reader& from ) {

	gesture_place at = gesturing_at ( model, made, gesture, section );
	float first = at.section ? at.section->from : 0.0f;

	return animation::sending_number_read ( from, first, stock::max ( first, at.end ) );

}

bool play::passing_going ( const lathe::gesture_3d& run ) {

	return run.start || run.now_gesture != 0;

}

void play::passing_step ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run ) {

	animation::animator_output unheard;

	if ( run.start )
		gesturing_start ( made, run );

	if ( run.now_gesture != 0 )
		gesturing_step ( model, made, step, run, unheard );

}

bool play::passing_close ( const lathe::gesture_3d& a, const lathe::gesture_3d& b, float time, float fade ) {

	auto near = [ ] ( float x, float y, float apart ) { return x == y || stock::abs ( x - y ) <= apart; };

	if ( a.start != b.start || a.now_gesture != b.now_gesture )
		return false;

	if ( a.start && ( a.gesture != b.gesture || a.section != b.section ) )
		return false;

	if ( passing_going ( a ) && a.speed != b.speed )
		return false;

	if ( a.now_gesture == 0 )
		return true;

	if ( a.now_section != b.now_section || a.next != b.next || a.playing != b.playing || a.ending != b.ending || a.left_gesture != b.left_gesture )
		return false;

	if ( !near ( a.time, b.time, time ) || !near ( a.weight, b.weight, fade ) )
		return false;

	return a.left_gesture == 0 || ( a.left_section == b.left_section && near ( a.left_time, b.left_time, time ) && near ( a.faded, b.faded, fade ) );

}