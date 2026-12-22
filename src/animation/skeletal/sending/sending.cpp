#include "animation/skeletal/sending/sending.h"
#include "stock/math/scalar/scalar.h"

void animation::sending_machine_write ( const machine& made, const animator_input& input, const animator_run& run, stock::pack_writer& out ) {

	sending_play_write ( input, out );

	for ( int32_t p = 0; p < made.parameters.count ( ); p++ ) {

		float value = animators_value ( input, made, p );
		bool changed = value != made.parameters [ p ].value;

		out.flag ( changed );

		if ( changed )
			out.f32 ( value );

	}

	for ( int32_t l = 0; l < run.layers.count ( ); l++ ) {

		const animator_layer& layer = run.layers [ l ];
		const stock::list < machine_state >& states = made.layers [ l ].states;

		out.bits ( static_cast < uint32_t > ( layer.state ), SENDING_STATE_BITS );
		sending_choice_write ( states [ layer.state ], made, input, layer.choice, out );
		out.f32 ( layer.phase );
		out.flag ( layer.previous >= 0 );

		if ( layer.previous < 0 )
			continue;

		out.bits ( static_cast < uint32_t > ( layer.previous ), SENDING_STATE_BITS );
		sending_choice_write ( states [ layer.previous ], made, input, layer.previous_choice, out );
		out.f32 ( layer.previous_phase );
		out.f32 ( layer.faded );
		out.f32 ( layer.blend );

	}

}

bool animation::sending_machine_read ( const machine& made, stock::pack_reader& from, animator_input& input, animator_run& run ) {

	animator_input given = input;
	animator_run taken;

	sending_play_read ( from, given );

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ ) {

		given.keys [ i ] = 0;
		given.values [ i ] = 0.0f;

	}

	for ( const machine_parameter& parameter : made.parameters )
		if ( from.flag ( ) )
			animators_value_set ( given, parameter.key, sending_number_read ( from, -stock::float_most, stock::float_most ) );

	animators_reset ( made, taken );

	for ( int32_t l = 0; l < made.layers.count ( ); l++ ) {

		animator_layer& layer = taken.layers [ l ];

		layer.state = sending_state_read ( from, made.layers [ l ] );
		layer.choice = sending_choice_read ( from, made.layers [ l ].states [ layer.state ] );
		layer.phase = sending_number_read ( from, 0.0f, 1.0f );

		if ( !from.flag ( ) )
			continue;

		layer.previous = sending_state_read ( from, made.layers [ l ] );
		layer.previous_choice = sending_choice_read ( from, made.layers [ l ].states [ layer.previous ] );
		layer.previous_phase = sending_number_read ( from, 0.0f, 1.0f );
		layer.faded = sending_number_read ( from, 0.0f, stock::float_most );
		layer.blend = sending_number_read ( from, 0.0f, stock::float_most );

	}

	if ( from.failed )
		return false;

	input = given;
	run = taken;

	return true;

}

void animation::sending_plain_write ( const shelf_model& model, const animator_input& input, stock::pack_writer& out ) {

	sending_play_write ( input, out );
	out.flag ( input.loop );
	out.varint ( static_cast < uint64_t > ( shelf_clip_find ( model, input.clip.get ( ) ) + 1 ) );
	out.f32 ( input.time );
	out.flag ( !input.next.empty ( ) );

	if ( input.next.empty ( ) )
		return;

	out.varint ( static_cast < uint64_t > ( shelf_clip_find ( model, input.next.get ( ) ) + 1 ) );
	out.f32 ( input.next_time );
	out.f32 ( input.fade );
	out.f32 ( input.faded );

}

bool animation::sending_plain_read ( const shelf_model& model, stock::pack_reader& from, animator_input& input ) {

	animator_input given = input;

	sending_play_read ( from, given );
	given.loop = from.flag ( );

	int32_t clip = sending_clip_read ( model, from );

	given.clip = clip >= 0 ? model.clips [ clip ].name : stock::text ( );
	given.time = sending_number_read ( from, -stock::float_most, stock::float_most );
	given.next = stock::text ( );
	given.next_time = 0.0f;
	given.faded = 0.0f;

	if ( from.flag ( ) ) {

		int32_t next = sending_clip_read ( model, from );

		given.next = next >= 0 ? model.clips [ next ].name : stock::text ( );
		given.next_time = sending_number_read ( from, -stock::float_most, stock::float_most );
		given.fade = sending_number_read ( from, 0.0f, stock::float_most );
		given.faded = sending_number_read ( from, 0.0f, stock::float_most );

	}

	if ( from.failed )
		return false;

	input = given;

	return true;

}

void animation::sending_play_write ( const animator_input& input, stock::pack_writer& out ) {

	out.flag ( input.playing );
	out.flag ( input.root_motion );
	out.flag ( input.speed != 1.0f );

	if ( input.speed != 1.0f )
		out.f32 ( input.speed );

}

void animation::sending_play_read ( stock::pack_reader& from, animator_input& input ) {

	input.playing = from.flag ( );
	input.root_motion = from.flag ( );
	input.speed = from.flag ( ) ? sending_number_read ( from, -stock::float_most, stock::float_most ) : 1.0f;

}

float animation::sending_number_read ( stock::pack_reader& from, float least, float most ) {

	float value = from.f32 ( );

	if ( value >= least && value <= most )
		return value;

	from.failed = true;

	return 0.0f;

}

int32_t animation::sending_state_read ( stock::pack_reader& from, const machine_layer& layer ) {

	int32_t state = static_cast < int32_t > ( from.bits ( SENDING_STATE_BITS ) );

	if ( state < layer.states.count ( ) )
		return state;

	from.failed = true;

	return 0;

}

void animation::sending_choice_write ( const machine_state& state, const machine& made, const animator_input& input, int32_t choice, stock::pack_writer& out ) {

	if ( state.picks )
		out.bits ( static_cast < uint32_t > ( choice >= 0 ? choice : animators_pick ( state, made, input ) ), SENDING_CHOICE_BITS );

}

int32_t animation::sending_choice_read ( stock::pack_reader& from, const machine_state& state ) {

	if ( !state.picks )
		return MACHINES_NONE;

	int32_t choice = static_cast < int32_t > ( from.bits ( SENDING_CHOICE_BITS ) );

	if ( choice < state.points.count ( ) )
		return choice;

	from.failed = true;

	return 0;

}

int32_t animation::sending_clip_read ( const shelf_model& model, stock::pack_reader& from ) {

	uint64_t place = from.varint ( );

	if ( place <= static_cast < uint64_t > ( model.clips.count ( ) ) )
		return static_cast < int32_t > ( place ) - 1;

	from.failed = true;

	return -1;

}