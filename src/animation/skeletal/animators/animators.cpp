#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/composing/composing.h"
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
		animators_place_unpack ( one.state, one.state, one.choice );
		animators_place_unpack ( one.previous, one.previous, one.previous_choice );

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
		int32_t state = animators_place_pack ( one.state, one.choice );
		int32_t previous = animators_place_pack ( one.previous, one.previous_choice );

		stock::bytes_copy ( at, &state, 4 );
		stock::bytes_copy ( at + 4, &one.phase, 4 );
		stock::bytes_copy ( at + 8, &previous, 4 );
		stock::bytes_copy ( at + 12, &one.previous_phase, 4 );
		stock::bytes_copy ( at + 16, &one.faded, 4 );
		stock::bytes_copy ( at + 20, &one.blend, 4 );

	}

}

int32_t animation::animators_place_pack ( int32_t state, int32_t choice ) {

	return state < 0 ? state : state | ( choice + 1 ) << ANIMATORS_CHOICE_SHIFT;

}

void animation::animators_place_unpack ( int32_t packed, int32_t& state, int32_t& choice ) {

	state = packed < 0 ? packed : packed & ANIMATORS_STATE_BITS;
	choice = packed < 0 ? MACHINES_NONE : ( packed >> ANIMATORS_CHOICE_SHIFT ) - 1;

}

float animation::animators_value ( const animator_input& input, const machine& made, int32_t parameter ) {

	if ( parameter < 0 || parameter >= made.parameters.count ( ) )
		return 0.0f;

	uint32_t key = made.parameters [ parameter ].key;

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ )
		if ( input.keys [ i ] == key && stock::is_finite ( input.values [ i ] ) )
			return input.values [ i ];

	return made.parameters [ parameter ].value;

}

void animation::animators_settle ( animator_input& input ) {

	float* numbers [ 5 ] = { &input.time, &input.speed, &input.next_time, &input.fade, &input.faded };

	for ( float* one : numbers )
		if ( !stock::is_finite ( *one ) )
			*one = 0.0f;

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

bool animation::animators_value_own ( const animator_input& input, uint32_t key ) {

	for ( uint32_t one : input.keys )
		if ( one == key )
			return true;

	return false;

}

void animation::animators_value_clear ( animator_input& input, uint32_t key ) {

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ ) {

		if ( input.keys [ i ] != key )
			continue;

		input.keys [ i ] = 0;
		input.values [ i ] = 0.0f;

	}

}

void animation::animators_reset ( const machine& made, animator_run& run ) {

	run.stamp = made.stamp;
	run.layers.clear ( );

	for ( const machine_layer& layer : made.layers ) {

		animator_layer one;

		one.state = layer.start;
		run.layers.push ( one );

	}

}

bool animation::animators_fits ( const machine& made, const animator_run& run ) {

	if ( run.stamp != made.stamp || run.layers.count ( ) != made.layers.count ( ) )
		return false;

	for ( int32_t l = 0; l < run.layers.count ( ); l++ ) {

		const animator_layer& one = run.layers [ l ];
		int32_t states = made.layers [ l ].states.count ( );

		if ( one.state < 0 || one.state >= states || one.previous < MACHINES_NONE || one.previous >= states )
			return false;

		if ( one.choice >= made.layers [ l ].states [ one.state ].points.count ( ) || ( one.previous >= 0 && one.previous_choice >= made.layers [ l ].states [ one.previous ].points.count ( ) ) )
			return false;

	}

	return true;

}

int32_t animation::animators_clip ( const shelf_model& model, const char* name ) {

	return shelf_clip_find ( model, name );

}

int32_t animation::animators_pick ( const machine_state& state, const machine& made, const animator_input& input ) {

	if ( !state.picks )
		return MACHINES_NONE;

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		bool holds = true;

		for ( const machine_condition& condition : state.points [ i ].conditions )
			holds = holds && machines_holds ( condition, animators_value ( input, made, condition.parameter ) );

		if ( holds )
			return i;

	}

	return state.points.count ( ) - 1;

}

void animation::animators_weights ( const machine_state& state, const machine& made, const animator_input& input, int32_t choice, float* out ) {

	if ( state.picks ) {

		int32_t picked = choice >= 0 ? choice : animators_pick ( state, made, input );

		for ( int32_t i = 0; i < state.points.count ( ); i++ )
			out [ i ] = i == picked ? 1.0f : 0.0f;

		return;

	}

	float x = state.x >= 0 ? animators_value ( input, made, state.x ) : 0.0f;
	float y = state.y >= 0 ? animators_value ( input, made, state.y ) : 0.0f;

	spaces_weights ( state, x, y, out );

}

float animation::animators_length ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights ) {

	float total = 0.0f;
	float held = 0.0f;

	if ( state.points.empty ( ) )
		return ANIMATORS_EMPTY_LENGTH;

	if ( marks_wanted ( made, state ) )
		return animators_seconds ( model, made, state, weights, 1.0f );

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		int32_t clip = animators_clip ( model, state.points [ i ].clip.get ( ) );

		if ( clip < 0 || weights [ i ] <= 0.0f )
			continue;

		total += weights [ i ] * model.clips [ clip ].length / stock::max ( stock::abs ( state.points [ i ].speed ), ANIMATORS_SHORTEST );
		held += weights [ i ];

	}

	return held > 0.0f ? total / held : 0.0f;

}

float animation::animators_seconds ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float phase ) {

	if ( !marks_wanted ( made, state ) )
		return phase * animators_length ( model, made, state, weights );

	mark_table table;

	marks_table ( model, made, state, table );

	return marks_seconds ( table, weights, phase );

}

float animation::animators_phase ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float seconds ) {

	float length = animators_length ( model, made, state, weights );

	if ( !( length > ANIMATORS_SHORTEST ) )
		return 0.0f;

	if ( !marks_wanted ( made, state ) )
		return seconds / length;

	mark_table table;

	marks_table ( model, made, state, table );

	return marks_phase ( table, weights, seconds );

}

void animation::animators_sample ( const shelf_model& model, int32_t clip, float time, pose& out ) {

	if ( clip < 0 ) {

		poses_copy ( model.rest, out );

		return;

	}

	poses_copy ( model.held [ clip ], out );
	packing_move ( model.bones, model.packed [ clip ], time, out );

}

void animation::animators_state_pose ( const shelf_model& model, const machine& made, const machine_layer& layer, int32_t state, int32_t choice, const animator_input& input, float phase, animator_scratch& scratch, pose& out ) {

	float weights [ MACHINES_POINTS_MOST ] = { };

	animators_weights ( layer.states [ state ], made, input, choice, weights );
	animators_spread_pose ( model, made, layer.states [ state ], weights, phase, layer.additive, scratch, out );

}

void animation::animators_spread_pose ( const shelf_model& model, const machine& made, const machine_state& state, const float* weights, float phase, bool additive, animator_scratch& scratch, pose& out ) {

	float shares [ MACHINES_POINTS_MOST ] = { };
	float total = 0.0f;

	marks_shares ( model, made, state, phase, shares );

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		int32_t clip = weights [ i ] > 0.0f ? animators_clip ( model, state.points [ i ].clip.get ( ) ) : -1;

		if ( clip < 0 )
			continue;

		pose& into = total > 0.0f ? scratch.sample : out;

		animators_sample ( model, clip, shares [ i ] * model.clips [ clip ].length, into );

		if ( state.points [ i ].mirror ) {

			mirroring_pose ( model.mirrors, into, scratch.mirrored );
			stock::swap ( into, scratch.mirrored );

		}

		if ( additive )
			poses_difference ( into, model.rest, into );

		if ( total > 0.0f )
			poses_blend ( out, into, weights [ i ] / ( total + weights [ i ] ), nullptr );

		total += weights [ i ];

	}

	if ( total > 0.0f )
		return;

	if ( additive )
		poses_difference ( model.rest, model.rest, out );
	else
		poses_copy ( model.rest, out );

}

float animation::animators_carry ( const shelf_model& model, const machine& made, const machine_state& from, float phase, const machine_state& to ) {

	if ( made.marks.empty ( ) )
		return phase;

	mark_table old;
	mark_table next;

	marks_table ( model, made, from, old );
	marks_table ( model, made, to, next );

	return marks_carry ( old, phase, next );

}

bool animation::animators_transition ( const shelf_model& model, const machine& made, const machine_layer& layer, animator_input& input, animator_layer& run ) {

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

		run.previous_choice = one.blend > 0.0f ? run.choice : MACHINES_NONE;
		run.choice = animators_pick ( layer.states [ one.to ], made, input );

		for ( const machine_condition& condition : one.conditions )
			if ( made.parameters [ condition.parameter ].kind == machine_value::TRIGGER )
				animators_value_set ( input, made.parameters [ condition.parameter ].key, 0.0f );

		run.previous = one.blend > 0.0f ? run.state : MACHINES_NONE;
		run.previous_phase = run.phase;
		run.phase = one.sync ? animators_carry ( model, made, layer.states [ run.state ], run.phase, layer.states [ one.to ] ) : 0.0f;
		run.state = one.to;
		run.faded = 0.0f;
		run.blend = one.blend;

		return true;

	}

	return false;

}

void animation::animators_advance ( const shelf_model& model, const machine& made, const machine_layer& layer, int32_t state, int32_t choice, const animator_input& input, float step, float& phase, bool& wrapped, float& length ) {

	const machine_state& one = layer.states [ state ];
	float weights [ MACHINES_POINTS_MOST ] = { };
	float rate = input.playing ? one.speed * input.speed * ( one.speed_parameter >= 0 ? animators_value ( input, made, one.speed_parameter ) : 1.0f ) : 0.0f;

	animators_weights ( one, made, input, choice, weights );
	length = animators_length ( model, made, one, weights );
	wrapped = false;

	if ( !( length > ANIMATORS_SHORTEST ) || rate == 0.0f )
		return;

	bool marked = marks_wanted ( made, one );
	float next = ( marked ? animators_seconds ( model, made, one, weights, phase ) / length : phase ) + step * rate / length;

	if ( !stock::is_finite ( next ) )
		return;

	if ( one.loop ) {

		wrapped = next >= 1.0f || next < 0.0f;
		next = stock::wrap ( next, 0.0f, 1.0f );

	} else {

		next = stock::clamp ( next, 0.0f, 1.0f );

	}

	phase = marked ? animators_phase ( model, made, one, weights, next * length ) : next;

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

stock::vector3 animation::animators_travel ( const shelf_model& model, const machine_state& state, const float* weights, int32_t root, const mark_span* spans ) {

	stock::vector3 moved;

	for ( int32_t i = 0; i < state.points.count ( ); i++ ) {

		int32_t clip = animators_clip ( model, state.points [ i ].clip.get ( ) );

		if ( clip < 0 || weights [ i ] <= 0.0f )
			continue;

		stock::vector3 part = animators_root_moved ( model, clip, root, spans [ i ].from * model.clips [ clip ].length, spans [ i ].to * model.clips [ clip ].length, spans [ i ].wrapped ) * weights [ i ];

		if ( state.points [ i ].mirror )
			part.x = -part.x;

		moved = moved + part;

	}

	return moved;

}

stock::vector3 animation::animators_root_moved ( const shelf_model& model, int32_t clip, int32_t root, float from, float to, bool wrapped ) {

	if ( !wrapped )
		return animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, from );

	float length = model.clips [ clip ].length;

	if ( to < from )
		return animators_root_at ( model, clip, root, length ) - animators_root_at ( model, clip, root, from ) + animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, 0.0f );

	return animators_root_at ( model, clip, root, 0.0f ) - animators_root_at ( model, clip, root, from ) + animators_root_at ( model, clip, root, to ) - animators_root_at ( model, clip, root, length );

}

void animation::animators_root_take ( const shelf_model& model, int32_t root, pose& posed ) {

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

void animation::animators_hear ( const machine& made, const machine_point& point, float from, float to, bool wrapped, float length, stock::list < animator_heard >& out ) {

	if ( wrapped && to > from )
		return;

	for ( const machine_event& one : made.events ) {

		if ( !( one.clip == point.clip ) || out.count ( ) >= ANIMATORS_HEARD_MOST )
			continue;

		bool passed = wrapped ? ( one.time >= from && one.time <= length ) || one.time < to : one.time >= from && one.time < to;

		if ( !passed )
			continue;

		animator_heard heard;

		heard.clip = machines_key ( point.clip.get ( ) );
		heard.key = point.mirror ? one.across : one.key;
		heard.time = one.time;
		out.push ( heard );

	}

}

float animation::animators_share ( const animator_layer& run ) {

	return run.previous >= 0 && run.blend > 0.0f ? stock::clamp ( run.faded / run.blend, 0.0f, 1.0f ) : 1.0f;

}

float animation::animators_layer_weight ( const machine& made, const machine_layer& layer, const animator_input& input ) {

	return stock::clamp ( layer.weight * ( layer.weight_parameter >= 0 ? animators_value ( input, made, layer.weight_parameter ) : 1.0f ), 0.0f, 1.0f );

}

void animation::animators_step_machine ( const shelf_model& model, const machine& made, animator_input& input, animator_run& run, float step, animator_output& out ) {

	animators_settle ( input );

	if ( !animators_fits ( made, run ) )
		animators_reset ( made, run );

	int32_t root = animators_root ( model, &made );

	out.moved = { 0.0f, 0.0f, 0.0f };
	out.heard.clear ( );

	for ( int32_t l = 0; l < made.layers.count ( ); l++ ) {

		const machine_layer& layer = made.layers [ l ];
		animator_layer& now = run.layers [ l ];
		float weights [ MACHINES_POINTS_MOST ] = { };
		float fading_weights [ MACHINES_POINTS_MOST ] = { };
		bool wrapped = false;
		bool fading_wrapped = false;
		float length = 0.0f;
		float fading_length = 0.0f;
		mark_span spans [ MACHINES_POINTS_MOST ];
		mark_span fading_spans [ MACHINES_POINTS_MOST ];

		if ( now.choice < 0 )
			now.choice = animators_pick ( layer.states [ now.state ], made, input );

		animators_transition ( model, made, layer, input, now );

		float phase_before = now.phase;
		float fading_before = now.previous_phase;

		animators_advance ( model, made, layer, now.state, now.choice, input, step, now.phase, wrapped, length );
		animators_weights ( layer.states [ now.state ], made, input, now.choice, weights );
		marks_spans ( model, made, layer.states [ now.state ], { phase_before, now.phase, wrapped }, spans );

		if ( now.previous >= 0 ) {

			animators_advance ( model, made, layer, now.previous, now.previous_choice, input, step, now.previous_phase, fading_wrapped, fading_length );
			animators_weights ( layer.states [ now.previous ], made, input, now.previous_choice, fading_weights );
			marks_spans ( model, made, layer.states [ now.previous ], { fading_before, now.previous_phase, fading_wrapped }, fading_spans );
			now.faded += input.playing ? step : 0.0f;

		}

		if ( l == 0 && input.root_motion && root >= 0 ) {

			float share = animators_share ( now );

			out.moved = animators_travel ( model, layer.states [ now.state ], weights, root, spans ) * share;

			if ( now.previous >= 0 )
				out.moved = out.moved + animators_travel ( model, layer.states [ now.previous ], fading_weights, root, fading_spans ) * ( 1.0f - share );

			out.moved.y = 0.0f;

		}

		if ( input.playing && !layer.states [ now.state ].points.empty ( ) && length > ANIMATORS_SHORTEST && animators_layer_weight ( made, layer, input ) > 0.0f ) {

			const machine_state& state = layer.states [ now.state ];
			int32_t strongest = 0;

			for ( int32_t i = 1; i < state.points.count ( ); i++ )
				if ( weights [ i ] > weights [ strongest ] )
					strongest = i;

			int32_t clip = animators_clip ( model, state.points [ strongest ].clip.get ( ) );

			if ( clip >= 0 )
				animators_hear ( made, state.points [ strongest ], spans [ strongest ].from * model.clips [ clip ].length, spans [ strongest ].to * model.clips [ clip ].length, spans [ strongest ].wrapped, model.clips [ clip ].length, out.heard );

		}

		if ( now.previous >= 0 && now.faded >= now.blend )
			now.previous = MACHINES_NONE;

	}

}

const stock::list < float >* animation::animators_mask_of ( const shelf_model& model, const stock::list < stock::text >& mask, animator_scratch& scratch ) {

	if ( mask.empty ( ) )
		return nullptr;

	for ( const animator_mask& one : scratch.masks )
		if ( one.on == &model && one.of == &mask )
			return &one.shares;

	animator_mask made;

	made.on = &model;
	made.of = &mask;
	poses_mask ( model.bones, mask, made.shares );
	scratch.masks.push ( stock::move ( made ) );

	return &scratch.masks.back ( ).shares;

}

void animation::animators_lay ( const shelf_model& model, const machine_layer& layer, float weight, animator_scratch& scratch, pose& out ) {

	const stock::list < float >* mask = animators_mask_of ( model, layer.mask, scratch );

	if ( layer.additive )
		poses_add ( out, scratch.layer, weight, mask );
	else
		poses_blend ( out, scratch.layer, weight, mask );

}

void animation::animators_layer_pose ( const shelf_model& model, const machine& made, int32_t layer, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out ) {

	const machine_layer& of = made.layers [ layer ];
	const animator_layer& now = run.layers [ layer ];
	bool over = layer > 0 && made.result < 0;

	if ( over && now.previous >= 0 && of.states [ now.state ].points.empty ( ) ) {

		animators_state_pose ( model, made, of, now.previous, now.previous_choice, input, now.previous_phase, scratch, out );

		return;

	}

	animators_state_pose ( model, made, of, now.state, now.choice, input, now.phase, scratch, out );

	if ( now.previous < 0 || ( over && of.states [ now.previous ].points.empty ( ) ) )
		return;

	animators_state_pose ( model, made, of, now.previous, now.previous_choice, input, now.previous_phase, scratch, scratch.fading );
	poses_blend ( out, scratch.fading, 1.0f - animators_share ( now ), nullptr );

}

float animation::animators_layer_cover ( const machine_layer& layer, const animator_layer& run ) {

	float share = animators_share ( run );
	float now = layer.states [ run.state ].points.empty ( ) ? 0.0f : 1.0f;
	float before = run.previous >= 0 && layer.states [ run.previous ].points.empty ( ) ? 0.0f : 1.0f;

	return run.previous >= 0 ? before + ( now - before ) * share : now;

}

void animation::animators_pose_machine ( const shelf_model& model, const machine& made, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out ) {

	if ( made.result >= 0 )
		composing_pose ( model, made, input, run, scratch, out );

	for ( int32_t l = 0; l < made.layers.count ( ) && made.result < 0; l++ ) {

		const machine_layer& layer = made.layers [ l ];
		float weight = animators_layer_weight ( made, layer, input ) * animators_layer_cover ( layer, run.layers [ l ] );

		if ( l > 0 && weight <= 0.0f )
			continue;

		animators_layer_pose ( model, made, l, input, run, scratch, l == 0 ? out : scratch.layer );

		if ( l > 0 )
			animators_lay ( model, layer, weight, scratch, out );

	}

	if ( input.root_motion )
		animators_root_take ( model, animators_root ( model, &made ), out );

}

int32_t animation::animators_plain_clip ( const shelf_model& model, const animator_input& input ) {

	if ( input.clip.empty ( ) )
		return model.clips.empty ( ) ? -1 : 0;

	return animators_clip ( model, input.clip.get ( ) );

}

void animation::animators_step_plain ( const shelf_model& model, animator_input& input, float step, animator_output& out ) {

	animators_settle ( input );

	int32_t clip = animators_plain_clip ( model, input );
	int32_t root = animators_root ( model, nullptr );
	float played = input.playing ? step * input.speed : 0.0f;

	out.moved = { 0.0f, 0.0f, 0.0f };
	out.heard.clear ( );

	if ( clip < 0 )
		return;

	float length = model.clips [ clip ].length;
	float before = sampling_time ( input.time, length, input.loop );
	float moved = input.time + played;
	bool wrapped = input.loop && length > 0.0f && ( moved >= length || moved < 0.0f );

	input.time = sampling_time ( moved, length, input.loop );

	float share = 0.0f;
	int32_t next = input.next.empty ( ) ? -1 : animators_clip ( model, input.next.get ( ) );

	if ( next >= 0 ) {

		float next_length = model.clips [ next ].length;
		float next_before = sampling_time ( input.next_time, next_length, input.loop );
		float next_moved = input.next_time + played;
		bool next_wrapped = input.loop && next_length > 0.0f && ( next_moved >= next_length || next_moved < 0.0f );

		input.next_time = sampling_time ( next_moved, next_length, input.loop );
		input.faded += input.playing ? step : 0.0f;
		share = animators_plain_share ( input );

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

		out.moved = out.moved + animators_root_moved ( model, clip, root, before, sampling_time ( moved, length, input.loop ), wrapped ) * ( 1.0f - share );
		out.moved.y = 0.0f;

	}

}

float animation::animators_plain_share ( const animator_input& input ) {

	return input.fade > 0.0f ? stock::clamp ( input.faded / input.fade, 0.0f, 1.0f ) : 1.0f;

}

void animation::animators_pose_plain ( const shelf_model& model, const animator_input& input, animator_scratch& scratch, pose& out ) {

	int32_t clip = animators_plain_clip ( model, input );
	int32_t next = clip < 0 || input.next.empty ( ) ? -1 : animators_clip ( model, input.next.get ( ) );

	animators_sample ( model, clip, input.time, out );

	if ( next >= 0 ) {

		animators_sample ( model, next, input.next_time, scratch.fading );
		poses_blend ( out, scratch.fading, animators_plain_share ( input ), nullptr );

	}

	if ( input.root_motion && clip >= 0 )
		animators_root_take ( model, animators_root ( model, nullptr ), out );

}