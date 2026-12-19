#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/spaces/spaces.h"
#include "animation/skeletal/poses/poses.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"

bool animation::animators_run_read ( const uint8_t* bytes, int32_t size, animator_run& out ) {

	uint32_t layers = 0;

	out.layers.clear ( );
	out.stamp = 0;

	if ( size < ANIMATORS_HEAD_BYTES || !bytes )
		return false;

	stock::bytes_copy ( &out.stamp, bytes, 8 );
	stock::bytes_copy ( &layers, bytes + 8, 4 );

	if ( layers > MACHINES_LAYERS_MOST || size != ANIMATORS_HEAD_BYTES + static_cast < int32_t > ( layers ) * ANIMATORS_LAYER_BYTES )
		return false;

	out.layers.resize ( static_cast < int32_t > ( layers ) );

	for ( int32_t l = 0; l < out.layers.count ( ); l++ ) {

		const uint8_t* at = bytes + ANIMATORS_HEAD_BYTES + l * ANIMATORS_LAYER_BYTES;
		animator_layer& one = out.layers [ l ];

		stock::bytes_copy ( &one.state, at, 4 );
		stock::bytes_copy ( &one.phase, at + 4, 4 );
		stock::bytes_copy ( &one.previous, at + 8, 4 );
		stock::bytes_copy ( &one.previous_phase, at + 12, 4 );
		stock::bytes_copy ( &one.faded, at + 16, 4 );
		stock::bytes_copy ( &one.blend, at + 20, 4 );
		stock::bytes_copy ( &one.weight, at + 24, 4 );
		stock::bytes_copy ( &one.spare, at + 28, 4 );

	}

	return true;

}

void animation::animators_run_write ( const animator_run& from, stock::list < uint8_t >& out ) {

	uint32_t layers = static_cast < uint32_t > ( from.layers.count ( ) );
	uint32_t spare = 0;

	out.clear ( );
	out.resize ( ANIMATORS_HEAD_BYTES + from.layers.count ( ) * ANIMATORS_LAYER_BYTES );
	stock::bytes_copy ( out.data ( ), &from.stamp, 8 );
	stock::bytes_copy ( out.data ( ) + 8, &layers, 4 );
	stock::bytes_copy ( out.data ( ) + 12, &spare, 4 );

	for ( int32_t l = 0; l < from.layers.count ( ); l++ ) {

		uint8_t* at = out.data ( ) + ANIMATORS_HEAD_BYTES + l * ANIMATORS_LAYER_BYTES;
		const animator_layer& one = from.layers [ l ];

		stock::bytes_copy ( at, &one.state, 4 );
		stock::bytes_copy ( at + 4, &one.phase, 4 );
		stock::bytes_copy ( at + 8, &one.previous, 4 );
		stock::bytes_copy ( at + 12, &one.previous_phase, 4 );
		stock::bytes_copy ( at + 16, &one.faded, 4 );
		stock::bytes_copy ( at + 20, &one.blend, 4 );
		stock::bytes_copy ( at + 24, &one.weight, 4 );
		stock::bytes_copy ( at + 28, &one.spare, 4 );

	}

}

float animation::animators_value ( const animator_input& input, const machine& made, int32_t parameter ) {

	if ( parameter < 0 || parameter >= made.parameters.count ( ) )
		return 0.0f;

	uint32_t key = made.parameters [ parameter ].key;

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ )
		if ( input.keys [ i ] == key )
			return input.values [ i ];

	return made.parameters [ parameter ].value;

}

void animation::animators_value_set ( animator_input& input, uint32_t key, float value ) {

	int32_t empty = -1;

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ ) {

		if ( input.keys [ i ] == key ) {

			input.values [ i ] = value;

			return;

		}

		if ( empty < 0 && input.keys [ i ] == 0 )
			empty = i;

	}

	if ( empty < 0 )
		return;

	input.keys [ empty ] = key;
	input.values [ empty ] = value;

}

void animation::animators_reset ( const machine& made, animator_run& run ) {

	run.stamp = made.stamp;
	run.layers.clear ( );

	for ( const machine_layer& layer : made.layers ) {

		animator_layer one;

		one.state = layer.start;
		one.weight = layer.weight;
		run.layers.push ( one );

	}

}

int32_t animation::animators_clip ( const shelf_model& model, const char* name ) {

	return shelf_clip_find ( model, name );

}

void animation::animators_weights ( const machine_state& state, const machine& made, const animator_input& input, float* out ) {

	float x = state.x >= 0 ? animators_value ( input, made, state.x ) : 0.0f;
	float y = state.y >= 0 ? animators_value ( input, made, state.y ) : 0.0f;

	spaces_weights ( state, x, y, out );

}

float animation::animators_length ( const shelf_model& model, const machine_state& state, const float* weights ) {

	float total = 0.0f;
	float held = 0.0f;

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		int32_t clip = animators_clip ( model, state.points [ i ].clip.get ( ) );

		if ( clip < 0 || weights [ i ] <= 0.0f )
			continue;

		total += weights [ i ] * model.clips [ clip ].length / stock::max ( stock::abs ( state.points [ i ].speed ), ANIMATORS_SHORTEST );
		held += weights [ i ];

	}

	return held > 0.0f ? total / held : 0.0f;

}

void animation::animators_sample ( const shelf_model& model, int32_t clip, float time, pose& into ) {

	if ( clip >= 0 && clip < model.packed.count ( ) )
		packing_sample ( model.bones, model.packed [ clip ], time, into );

}

void animation::animators_state_pose ( const shelf_model& model, const machine_state& state, const float* weights, float phase, bool additive, animator_scratch& scratch, pose& out ) {

	float total = 0.0f;

	skeletons_rest ( model.bones, out );

	if ( additive )
		poses_difference ( out, out, out );

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		int32_t clip = animators_clip ( model, state.points [ i ].clip.get ( ) );

		if ( clip < 0 || weights [ i ] <= 0.0f )
			continue;

		float length = model.clips [ clip ].length;

		skeletons_rest ( model.bones, scratch.sample );
		animators_sample ( model, clip, phase * length, scratch.sample );

		if ( additive ) {

			skeletons_rest ( model.bones, scratch.start );
			poses_difference ( scratch.sample, scratch.start, scratch.sample );

		}

		total += weights [ i ];

		if ( total <= weights [ i ] )
			poses_copy ( scratch.sample, out );
		else
			poses_blend ( out, scratch.sample, weights [ i ] / total, nullptr );

	}

}

bool animation::animators_transition ( const machine& made, const machine_layer& layer, animator_input& input, animator_layer& run ) {

	for ( const machine_transition& one : layer.transitions ) {

		if ( one.from == MACHINES_ANY ? one.to == run.state : one.from != run.state )
			continue;

		if ( one.conditions.empty ( ) && one.exit < 0.0f )
			continue;

		if ( one.exit >= 0.0f && run.phase < one.exit )
			continue;

		bool holds = true;

		for ( const machine_condition& condition : one.conditions )
			holds = holds && machines_holds ( condition, animators_value ( input, made, condition.parameter ) );

		if ( !holds )
			continue;

		for ( const machine_condition& condition : one.conditions )
			if ( made.parameters [ condition.parameter ].kind == machine_value::TRIGGER )
				animators_value_set ( input, made.parameters [ condition.parameter ].key, 0.0f );

		run.previous = one.blend > 0.0f ? run.state : MACHINES_NONE;
		run.previous_phase = run.phase;
		run.state = one.to;
		run.phase = one.sync ? run.phase : 0.0f;
		run.faded = 0.0f;
		run.blend = one.blend;

		return true;

	}

	return false;

}

void animation::animators_advance ( const shelf_model& model, const machine& made, const machine_layer& layer, int32_t state, const animator_input& input, float step, float& phase, bool& wrapped, float& length ) {

	const machine_state& one = layer.states [ state ];
	float weights [ MACHINES_POINTS_MOST ] = { };
	float rate = input.playing ? one.speed * input.speed * ( one.speed_parameter >= 0 ? animators_value ( input, made, one.speed_parameter ) : 1.0f ) : 0.0f;

	animators_weights ( one, made, input, weights );
	length = animators_length ( model, one, weights );
	wrapped = false;

	if ( !( length > ANIMATORS_SHORTEST ) || rate == 0.0f )
		return;

	float next = phase + step * rate / length;

	if ( one.loop ) {

		wrapped = next >= 1.0f || next < 0.0f;
		phase = stock::wrap ( next, 0.0f, 1.0f );

	} else {

		phase = stock::clamp ( next, 0.0f, 1.0f );

	}

}

int32_t animation::animators_root ( const shelf_model& model, const machine* made ) {

	if ( made && !made->root.empty ( ) ) {

		int32_t found = skeletons_find ( model.bones, made->root.get ( ) );

		if ( found >= 0 )
			return found;

	}

	return model.motion_root;

}

stock::vector3 animation::animators_root_at ( const shelf_model& model, int32_t clip, int32_t root, float time ) {

	stock::vector3 local = model.bones.joints [ root ].rest.position;
	int32_t track = clip >= 0 && clip < model.packed.count ( ) ? shelf_track_find ( model.packed [ clip ], root, MODEL_MOVE ) : -1;

	if ( track >= 0 ) {

		float value [ 3 ] = { };

		packing_track_sample ( model.packed [ clip ], model.packed [ clip ].tracks [ track ], time, value );
		local = { value [ 0 ], value [ 1 ], value [ 2 ] };

	}

	int32_t parent = model.bones.joints [ root ].parent;

	return parent >= 0 && parent < model.rest_worlds.count ( ) ? stock::transform_point ( model.rest_worlds [ parent ], local ) : local;

}

stock::vector3 animation::animators_root_moved ( const shelf_model& model, int32_t clip, int32_t root, float from, float to, bool wrapped ) {

	if ( !wrapped )
		return animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, from );

	float length = model.clips [ clip ].length;

	if ( to < from )
		return animators_root_at ( model, clip, root, length ) - animators_root_at ( model, clip, root, from ) + animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, 0.0f );

	return animators_root_at ( model, clip, root, 0.0f ) - animators_root_at ( model, clip, root, from ) + animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, length );

}

void animation::animators_root_take ( const shelf_model& model, int32_t root, pose& posed, stock::vector3& moved ) {

	moved.y = 0.0f;

	if ( root < 0 || root >= posed.locals.count ( ) )
		return;

	int32_t parent = model.bones.joints [ root ].parent;
	stock::matrix4 above = parent >= 0 && parent < model.rest_worlds.count ( ) ? model.rest_worlds [ parent ] : stock::matrix4 ( );
	stock::matrix4 back;

	if ( !stock::invert ( above, back ) )
		return;

	stock::vector3 now = stock::transform_point ( above, posed.locals [ root ].position );
	stock::vector3 rest = stock::transform_point ( above, model.bones.joints [ root ].rest.position );

	now.x = rest.x;
	now.z = rest.z;
	posed.locals [ root ].position = stock::transform_point ( back, now );

}

void animation::animators_hear ( const machine& made, const stock::text& clip, float from, float to, bool wrapped, float length, stock::list < animator_heard >& out ) {

	if ( wrapped && to > from )
		return;

	for ( const machine_event& one : made.events ) {

		if ( !( one.clip == clip ) || out.count ( ) >= ANIMATORS_HEARD_MOST )
			continue;

		bool passed = wrapped ? ( one.time >= from && one.time <= length ) || one.time < to : one.time >= from && one.time < to;

		if ( !passed )
			continue;

		animator_heard heard;

		heard.clip = machines_key ( clip.get ( ) );
		heard.key = one.key;
		heard.time = one.time;
		out.push ( heard );

	}

}

void animation::animators_step_machine ( const shelf_model& model, const machine& made, animator_input& input, animator_run& run, float step, animator_scratch& scratch, animator_output& out ) {

	if ( run.stamp != made.stamp || run.layers.count ( ) != made.layers.count ( ) )
		animators_reset ( made, run );

	int32_t root = animators_root ( model, &made );
	float played = input.playing ? step : 0.0f;

	out.moved = { 0.0f, 0.0f, 0.0f };
	out.heard.clear ( );
	skeletons_rest ( model.bones, out.posed );

	for ( int32_t l = 0; l < made.layers.count ( ); l++ ) {

		const machine_layer& layer = made.layers [ l ];
		animator_layer& now = run.layers [ l ];
		float weights [ MACHINES_POINTS_MOST ] = { };
		float fading_weights [ MACHINES_POINTS_MOST ] = { };
		bool wrapped = false;
		bool fading_wrapped = false;
		float length = 0.0f;
		float fading_length = 0.0f;

		if ( now.state < 0 || now.state >= layer.states.count ( ) )
			now = animator_layer ( );

		if ( now.previous >= layer.states.count ( ) )
			now.previous = MACHINES_NONE;

		animators_transition ( made, layer, input, now );

		float phase_before = now.phase;
		float fading_before = now.previous_phase;

		animators_advance ( model, made, layer, now.state, input, step, now.phase, wrapped, length );
		animators_weights ( layer.states [ now.state ], made, input, weights );

		if ( now.previous >= 0 ) {

			animators_advance ( model, made, layer, now.previous, input, step, now.previous_phase, fading_wrapped, fading_length );
			animators_weights ( layer.states [ now.previous ], made, input, fading_weights );
			now.faded += played;

		}

		float share = now.previous >= 0 && now.blend > 0.0f ? stock::clamp ( now.faded / now.blend, 0.0f, 1.0f ) : 1.0f;

		animators_state_pose ( model, layer.states [ now.state ], weights, now.phase, layer.additive, scratch, scratch.layer );

		if ( now.previous >= 0 ) {

			animators_state_pose ( model, layer.states [ now.previous ], fading_weights, now.previous_phase, layer.additive, scratch, scratch.fading );
			poses_blend ( scratch.fading, scratch.layer, share, nullptr );
			poses_copy ( scratch.fading, scratch.layer );

		}

		if ( l == 0 && input.root_motion && root >= 0 ) {

			const machine_state& state = layer.states [ now.state ];

			for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

				int32_t clip = animators_clip ( model, state.points [ i ].clip.get ( ) );

				if ( clip >= 0 && weights [ i ] > 0.0f )
					out.moved = out.moved + animators_root_moved ( model, clip, root, phase_before * model.clips [ clip ].length, now.phase * model.clips [ clip ].length, wrapped ) * ( weights [ i ] * share );

			}

			if ( now.previous >= 0 ) {

				const machine_state& fading = layer.states [ now.previous ];

				for ( int32_t i = 0; i < fading.points.count ( ); i++ ) {

					int32_t clip = animators_clip ( model, fading.points [ i ].clip.get ( ) );

					if ( clip >= 0 && fading_weights [ i ] > 0.0f )
						out.moved = out.moved + animators_root_moved ( model, clip, root, fading_before * model.clips [ clip ].length, now.previous_phase * model.clips [ clip ].length, fading_wrapped ) * ( fading_weights [ i ] * ( 1.0f - share ) );

				}

			}

		}

		float weight = stock::clamp ( layer.weight * ( layer.weight_parameter >= 0 ? animators_value ( input, made, layer.weight_parameter ) : 1.0f ), 0.0f, 1.0f );

		now.weight = l == 0 ? 1.0f : weight;

		if ( input.playing && weight > 0.0f && length > ANIMATORS_SHORTEST ) {

			const machine_state& state = layer.states [ now.state ];
			int32_t strongest = 0;

			for ( int32_t i = 1; i < state.points.count ( ); i++ )
				if ( weights [ i ] > weights [ strongest ] )
					strongest = i;

			int32_t clip = animators_clip ( model, state.points [ strongest ].clip.get ( ) );

			if ( clip >= 0 )
				animators_hear ( made, state.points [ strongest ].clip, phase_before * model.clips [ clip ].length, now.phase * model.clips [ clip ].length, wrapped, model.clips [ clip ].length, out.heard );

		}

		if ( l == 0 ) {

			poses_copy ( scratch.layer, out.posed );

		} else {

			poses_mask ( model.bones, layer.mask, scratch.mask );

			if ( layer.additive )
				poses_add ( out.posed, scratch.layer, weight, layer.mask.empty ( ) ? nullptr : &scratch.mask );
			else
				poses_blend ( out.posed, scratch.layer, weight, layer.mask.empty ( ) ? nullptr : &scratch.mask );

		}

		if ( now.previous >= 0 && now.faded >= now.blend )
			now.previous = MACHINES_NONE;

	}

	if ( input.root_motion )
		animators_root_take ( model, root, out.posed, out.moved );

}

void animation::animators_step_plain ( const shelf_model& model, animator_input& input, float step, animator_scratch& scratch, animator_output& out ) {

	int32_t clip = input.clip.empty ( ) ? ( model.clips.empty ( ) ? -1 : 0 ) : animators_clip ( model, input.clip.get ( ) );
	int32_t root = animators_root ( model, nullptr );
	float played = input.playing ? step * input.speed : 0.0f;

	out.moved = { 0.0f, 0.0f, 0.0f };
	out.heard.clear ( );
	skeletons_rest ( model.bones, out.posed );

	if ( clip < 0 )
		return;

	float length = model.clips [ clip ].length;
	float before = sampling_time ( input.time, length, input.loop );
	float moved = input.time + played;
	bool wrapped = input.loop && length > 0.0f && ( moved >= length || moved < 0.0f );

	input.time = sampling_time ( moved, length, input.loop );
	animators_sample ( model, clip, input.time, out.posed );

	float share = 0.0f;
	int32_t next = input.next.empty ( ) ? -1 : animators_clip ( model, input.next.get ( ) );

	if ( next >= 0 ) {

		float next_length = model.clips [ next ].length;
		float next_before = sampling_time ( input.next_time, next_length, input.loop );
		float next_moved = input.next_time + played;
		bool next_wrapped = input.loop && next_length > 0.0f && ( next_moved >= next_length || next_moved < 0.0f );

		input.next_time = sampling_time ( next_moved, next_length, input.loop );
		input.faded += input.playing ? step : 0.0f;
		share = input.fade > 0.0f ? stock::clamp ( input.faded / input.fade, 0.0f, 1.0f ) : 1.0f;
		skeletons_rest ( model.bones, scratch.fading );
		animators_sample ( model, next, input.next_time, scratch.fading );
		poses_blend ( out.posed, scratch.fading, share, nullptr );

		if ( input.root_motion && root >= 0 )
			out.moved = animators_root_moved ( model, next, root, next_before, input.next_time, next_wrapped ) * share;

		if ( share >= 1.0f ) {

			input.clip = input.next;
			input.time = input.next_time;
			input.next = stock::text ( );
			input.next_time = 0.0f;
			input.faded = 0.0f;

		}

	}

	if ( input.root_motion && root >= 0 ) {

		out.moved = out.moved + animators_root_moved ( model, clip, root, before, next >= 0 && share >= 1.0f ? sampling_time ( moved, length, input.loop ) : input.time, wrapped ) * ( 1.0f - share );
		animators_root_take ( model, root, out.posed, out.moved );

	}

}