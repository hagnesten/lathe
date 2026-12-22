#include "play/gesturing/gesturing.h"
#include "play/arriving/arriving.h"
#include "play/characters/characters.h"
#include "play/pacing/pacing.h"
#include "animation/skeletal/poses/poses.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"

void play::gesturing_tick ( world::world& in, float step ) {

	stock::list < world::entity > playing;
	animation::animator_scratch scratch;
	animation::pose posed;

	if ( in.types.gesture_3d < 0 || in.types.animator_3d < 0 )
		return;

	characters_gather ( in, in.types.gesture_3d, playing );

	for ( world::entity one : playing ) {

		character_work work;
		lathe::gesture_3d run;
		lathe::skeleton_3d kept;

		if ( !world::cells_read ( in, one, in.types.gesture_3d, run ) || !characters_work_read ( in, one, work ) || !work.made || !world::cells_read ( in, one, in.types.skeleton_3d, kept ) )
			continue;

		if ( !run.start && run.now_gesture == 0 )
			continue;

		if ( run.start )
			gesturing_start ( *work.made, run );

		lathe::gesture_3d before = run;
		arriving_span span;

		gesturing_step ( *work.model, *work.made, step, run, work.out );
		world::cells_write ( in, one, in.types.gesture_3d, run );
		characters_heard ( in, one, work.out.heard );

		int32_t found = animation::gestures_find ( *work.made, run.now_gesture );

		if ( found >= 0 && pacing_poses ( in, one ) && characters_pose_read ( in, one, work.model->bones, posed ) ) {

			gesturing_pose ( *work.model, *work.made, run, scratch, posed );
			characters_pose_write ( in, one, posed );

		}

		if ( found >= 0 && work.made->gestures [ found ].root_motion ) {

			stock::vector3 walked = { kept.moved.x, kept.moved.y, kept.moved.z };
			stock::vector3 change = ( work.out.moved - walked ) * run.weight;
			stock::vector3 whole = walked + change;

			if ( !work.input.root_motion )
				change = work.out.moved * run.weight;

			characters_move ( in, one, change, run.weight );
			stock::bytes_copy ( world::world_write ( in, one, in.types.skeleton_3d ) + TYPES_SKELETON_3D_MOVED, &whole, 12 );

		}

		if ( in.types.arrive_3d >= 0 && world::world_has ( in, one, in.types.arrive_3d ) && arriving_covers ( *work.model, *work.made, before, run, step, span ) )
			arriving_move ( in, one, span );

	}

}

void play::gesturing_repose ( world::world& in ) {

	stock::list < world::entity > playing;
	animation::animator_scratch scratch;
	animation::pose posed;

	if ( in.types.gesture_3d < 0 || in.types.animator_3d < 0 )
		return;

	characters_gather ( in, in.types.gesture_3d, playing );

	for ( world::entity one : playing ) {

		character_work work;
		lathe::gesture_3d run;

		if ( !world::cells_read ( in, one, in.types.gesture_3d, run ) || run.now_gesture == 0 || !characters_work_read ( in, one, work ) || !work.made || !characters_pose_read ( in, one, work.model->bones, posed ) )
			continue;

		gesturing_pose ( *work.model, *work.made, run, scratch, posed );
		characters_pose_write ( in, one, posed );

	}

}

play::gesture_place play::gesturing_at ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section ) {

	gesture_place out;
	int32_t found = animation::gestures_find ( made, gesture );
	int32_t part = found >= 0 ? animation::gestures_section_find ( made.gestures [ found ], section ) : -1;

	if ( part < 0 )
		return out;

	out.gesture = &made.gestures [ found ];
	out.section = &out.gesture->sections [ part ];
	out.clip = animation::animators_clip ( model, out.section->clip.get ( ) );

	float length = out.clip >= 0 ? model.clips [ out.clip ].length : 0.0f;

	out.end = out.section->to > 0.0f ? stock::min ( out.section->to, length ) : length;

	return out;

}

void play::gesturing_start ( const animation::machine& made, lathe::gesture_3d& run ) {

	int32_t found = animation::gestures_find ( made, run.gesture );
	int32_t part = found >= 0 && run.section != 0 ? animation::gestures_section_find ( made.gestures [ found ], run.section ) : 0;

	run.start = false;

	if ( found < 0 || part < 0 ) {

		run.playing = false;

		return;

	}

	gesturing_enter ( run, run.gesture, made.gestures [ found ].sections [ part ], 0.0f );
	run.playing = true;
	run.ending = false;

}

void play::gesturing_enter ( lathe::gesture_3d& run, uint32_t gesture, const animation::machine_section& section, float past ) {

	run.left_gesture = run.weight > 0.0f ? run.now_gesture : 0;
	run.left_section = run.now_section;
	run.left_time = run.time;
	run.faded = 0.0f;
	run.now_gesture = gesture;
	run.now_section = section.key;
	run.time = section.from + past;

}

void play::gesturing_step ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run, animation::animator_output& out ) {

	out.moved = { 0.0f, 0.0f, 0.0f };
	out.heard.clear ( );

	int32_t found = animation::gestures_find ( made, run.now_gesture );

	if ( found < 0 ) {

		run.now_gesture = 0;
		run.weight = 0.0f;
		run.playing = false;

		return;

	}

	gesturing_advance ( model, made, step, run, out );
	gesturing_fade ( made.gestures [ found ], step, run );

}

void play::gesturing_advance ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run, animation::animator_output& out ) {

	int32_t root = animation::animators_root ( model, &made );
	float left = stock::max ( step * run.speed, 0.0f );

	for ( int32_t turn = 0; turn < GESTURING_TURNS; turn++ ) {

		gesture_place at = gesturing_at ( model, made, run.now_gesture, run.now_section );

		if ( !at.section || at.clip < 0 || at.end <= at.section->from ) {

			run.playing = false;
			run.ending = true;

			return;

		}

		float before = run.time;
		float room = ( at.end - before ) / at.section->speed;
		bool passes = left >= room;
		animation::machine_point point;

		run.time = passes ? at.end : before + left * at.section->speed;
		point.clip = at.section->clip;
		animation::animators_hear ( made, point, before, run.time, false, model.clips [ at.clip ].length, out.heard );

		if ( root >= 0 && at.gesture->root_motion )
			out.moved = out.moved + animation::animators_root_moved ( model, at.clip, root, before, run.time, false );

		out.moved.y = 0.0f;

		int32_t queued = animation::gestures_section_find ( *at.gesture, run.next );
		int32_t next = queued >= 0 ? queued : at.section->next;

		if ( next < 0 ) {

			if ( ( at.end - run.time ) / stock::max ( at.section->speed * run.speed, GESTURING_SHORTEST ) <= at.gesture->out )
				run.ending = true;

			run.playing = run.playing && !run.ending;

			return;

		}

		if ( !passes || run.ending || !run.playing )
			return;

		const animation::machine_section& into = at.gesture->sections [ next ];
		bool joined = into.key == at.section->key || ( into.clip == at.section->clip && into.from == at.end );

		left = stock::max ( left - stock::max ( room, 0.0f ), 0.0f );
		run.next = queued >= 0 ? 0 : run.next;

		if ( joined ) {

			run.now_section = into.key;
			run.time = into.from;

		} else {

			gesturing_enter ( run, run.now_gesture, into, 0.0f );

		}

	}

}

void play::gesturing_fade ( const animation::machine_gesture& of, float step, lathe::gesture_3d& run ) {

	if ( !run.playing )
		run.ending = true;

	float length = run.ending ? of.out : of.in;
	float change = length > 0.0f ? step / length : 1.0f;

	run.weight = stock::clamp ( run.weight + ( run.ending ? -change : change ), 0.0f, 1.0f );
	run.faded += step;

	if ( run.faded >= of.between )
		run.left_gesture = 0;

	if ( !run.ending || run.weight > 0.0f )
		return;

	run.now_gesture = 0;
	run.now_section = 0;
	run.left_gesture = 0;
	run.time = 0.0f;
	run.next = 0;
	run.ending = false;

}

bool play::gesturing_sample ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section, float time, const animation::machine_gesture& over, animation::pose& out ) {

	gesture_place at = gesturing_at ( model, made, gesture, section );

	if ( !at.section || at.clip < 0 )
		return false;

	animation::animators_sample ( model, at.clip, time, out );

	if ( over.root_motion )
		animation::animators_root_take ( model, animation::animators_root ( model, &made ), out );

	if ( over.layer.additive )
		animation::poses_difference ( out, model.rest, out );

	return true;

}

void play::gesturing_pose ( const animation::shelf_model& model, const animation::machine& made, const lathe::gesture_3d& run, animation::animator_scratch& scratch, animation::pose& posed ) {

	int32_t found = animation::gestures_find ( made, run.now_gesture );

	if ( found < 0 || run.weight <= 0.0f )
		return;

	const animation::machine_gesture& over = made.gestures [ found ];

	if ( !gesturing_sample ( model, made, run.now_gesture, run.now_section, run.time, over, scratch.layer ) )
		return;

	if ( run.left_gesture != 0 && over.between > 0.0f && gesturing_sample ( model, made, run.left_gesture, run.left_section, run.left_time, over, scratch.fading ) )
		animation::poses_blend ( scratch.layer, scratch.fading, 1.0f - stock::clamp ( run.faded / over.between, 0.0f, 1.0f ), nullptr );

	animation::animators_lay ( model, over.layer, run.weight, scratch, posed );

}