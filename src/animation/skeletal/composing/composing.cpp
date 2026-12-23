#include "animation/skeletal/composing/composing.h"
#include "animation/skeletal/mirroring/mirroring.h"
#include "animation/skeletal/poses/poses.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constexpr animation::pose_shape animation::composing_shapes [ COMPOSING_KINDS ] = {
	{ .name = "layer", .tip = "What a layer plays, with its fades. The layer's own weight, joints and adding are left to the nodes after it", .layer = true },
	{ .name = "clip", .tip = "A clip held at a time, moved through by a parameter from 0 to 1, or kept in step with a layer", .layer = true, .clip = true, .amount = true },
	{ .name = "rest", .tip = "The model at rest" },
	{ .name = "blend", .tip = "Goes from one pose to another by an amount from 0 to 1, on the joints given or on all", .slots = { "from", "to" }, .amount = true, .mask = true },
	{ .name = "add", .tip = "Adds a difference on top of a pose, by an amount from 0 to 1, on the joints given or on all", .slots = { "pose", "added" }, .amount = true, .mask = true },
	{ .name = "difference", .tip = "What has to be added to the second pose to get the first", .slots = { "pose", "without" } },
	{ .name = "among", .tip = "Picks among up to four poses: 0 is the first, 1 the second, and values between blend two neighbors", .slots = { "first", "second", "third", "fourth" }, .amount = true },
	{ .name = "mirror", .tip = "A pose with left and right changed over", .slots = { "pose" } }
};

const animation::pose_shape& animation::composing_shape ( pose_kind kind ) {

	return composing_shapes [ static_cast < int32_t > ( kind ) ];

}

bool animation::composing_kind_find ( const char* name, pose_kind& out ) {

	for ( int32_t k = 0; name && k < COMPOSING_KINDS; k++ ) {

		if ( !stock::equal ( composing_shapes [ k ].name, name ) )
			continue;

		out = static_cast < pose_kind > ( k );

		return true;

	}

	return false;

}

int32_t animation::composing_slots ( pose_kind kind ) {

	const pose_shape& shape = composing_shape ( kind );
	int32_t count = 0;

	while ( count < MACHINES_POSE_SLOTS && shape.slots [ count ] )
		count++;

	return count;

}

int32_t animation::composing_slot_find ( pose_kind kind, const char* name ) {

	for ( int32_t s = 0; name && s < composing_slots ( kind ); s++ )
		if ( stock::equal ( composing_shape ( kind ).slots [ s ], name ) )
			return s;

	return MACHINES_NONE;

}

int32_t animation::composing_find ( const machine& in, const char* name ) {

	for ( int32_t n = 0; name && n < in.nodes.count ( ); n++ )
		if ( in.nodes [ n ].name == name )
			return n;

	return MACHINES_NONE;

}

void animation::composing_place ( pose_node& node, int32_t index ) {

	node.place [ 0 ] = static_cast < float > ( index % COMPOSING_ROW ) * COMPOSING_ACROSS;
	node.place [ 1 ] = static_cast < float > ( index / COMPOSING_ROW ) * COMPOSING_DOWN;

}

bool animation::composing_read ( const stock::json_document& json, machine& out, stock::text& why ) {

	int32_t nodes = stock::json_member ( json, 0, "poses" );
	const char* result = stock::json_text_of ( json, stock::json_member ( json, 0, "result" ) );

	for ( int32_t n = 0; stock::json_item ( json, nodes, n ) >= 0; n++ )
		if ( !composing_read_node ( json, stock::json_item ( json, nodes, n ), out, why ) )
			return false;

	for ( int32_t n = 0; n < out.nodes.count ( ); n++ )
		if ( !composing_read_inputs ( json, stock::json_item ( json, nodes, n ), out, out.nodes [ n ], why ) )
			return false;

	out.result = result ? composing_find ( out, result ) : MACHINES_NONE;

	if ( result && out.result < 0 ) {

		why = stock::writer ( ).add ( "the machine shows pose " ).add ( result ).add ( ", which it does not have" ).take ( );

		return false;

	}

	return composing_sort ( out, why );

}

bool animation::composing_read_node ( const stock::json_document& json, int32_t at, machine& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, at, "name" ) );
	const char* kind = stock::json_text_of ( json, stock::json_member ( json, at, "kind" ) );
	const char* layer = stock::json_text_of ( json, stock::json_member ( json, at, "layer" ) );
	const char* clip = stock::json_text_of ( json, stock::json_member ( json, at, "clip" ) );
	const char* parameter = stock::json_text_of ( json, stock::json_member ( json, at, "parameter" ) );
	int32_t mask = stock::json_member ( json, at, "mask" );
	int32_t place = stock::json_member ( json, at, "place" );
	pose_node made;

	if ( !name || !name [ 0 ] || into.nodes.count ( ) >= MACHINES_POSES_MOST ) {

		stock::writer said;

		said.add ( "pose " ).number ( into.nodes.count ( ) );

		if ( !name || !name [ 0 ] )
			said.add ( " has no name" );
		else
			said.add ( " is past the " ).number ( MACHINES_POSES_MOST ).add ( " a machine takes" );

		why = said.take ( );

		return false;

	}

	composing_place ( made, into.nodes.count ( ) );
	made.name = stock::text ( name );
	made.clip = stock::text ( clip ? clip : "" );
	made.layer = layer ? machines_layer_find ( into, layer ) : MACHINES_NONE;
	made.parameter = parameter ? machines_parameter_find ( into, parameter ) : MACHINES_NONE;
	made.place [ 0 ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, place, 0 ), static_cast < double > ( made.place [ 0 ] ) ) );
	made.place [ 1 ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, place, 1 ), static_cast < double > ( made.place [ 1 ] ) ) );

	if ( !composing_kind_find ( kind, made.kind ) ) {

		why = stock::writer ( ).add ( "pose " ).add ( made.name ).add ( " is not a layer, clip, rest, blend, add, difference, among or mirror" ).take ( );

		return false;

	}

	made.amount = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, at, "amount" ), static_cast < double > ( composing_amount ( made.kind ) ) ) );

	if ( ( layer && made.layer < 0 ) || ( parameter && made.parameter < 0 ) ) {

		why = stock::writer ( ).add ( "pose " ).add ( made.name ).add ( " names a layer or a parameter the machine does not have" ).take ( );

		return false;

	}

	for ( int32_t m = 0; stock::json_item ( json, mask, m ) >= 0; m++ ) {

		const char* joint = stock::json_text_of ( json, stock::json_item ( json, mask, m ) );

		if ( joint )
			made.mask.push ( stock::text ( joint ) );

	}

	into.nodes.push ( stock::move ( made ) );

	return true;

}

bool animation::composing_read_inputs ( const stock::json_document& json, int32_t at, machine& into, pose_node& node, stock::text& why ) {

	int32_t inputs = stock::json_member ( json, at, "inputs" );

	for ( int32_t s = 0; s < composing_slots ( node.kind ); s++ ) {

		const char* name = stock::json_text_of ( json, stock::json_member ( json, inputs, composing_shape ( node.kind ).slots [ s ] ) );

		if ( !name )
			continue;

		node.inputs [ s ] = composing_find ( into, name );

		if ( node.inputs [ s ] >= 0 )
			continue;

		why = stock::writer ( ).add ( "pose " ).add ( node.name ).add ( " takes " ).add ( name ).add ( ", which the machine does not have" ).take ( );

		return false;

	}

	return true;

}

bool animation::composing_sort ( machine& in, stock::text& why ) {

	int32_t count = in.nodes.count ( );
	stock::list < int32_t > moved;
	stock::list < int32_t > order;
	stock::list < pose_node > sorted;

	moved.fill ( count, MACHINES_NONE );

	while ( order.count ( ) < count ) {

		int32_t next = MACHINES_NONE;

		for ( int32_t n = 0; n < count && next < 0; n++ ) {

			bool ready = moved [ n ] < 0;

			for ( int32_t input : in.nodes [ n ].inputs )
				ready = ready && ( input < 0 || moved [ input ] >= 0 );

			if ( ready )
				next = n;

		}

		if ( next < 0 ) {

			why = stock::text ( "the poses go around in a circle: one of them would need itself" );

			return false;

		}

		moved [ next ] = order.count ( );
		order.push ( next );

	}

	for ( int32_t n : order ) {

		pose_node& one = sorted.push ( stock::move ( in.nodes [ n ] ) );

		for ( int32_t& input : one.inputs )
			input = input >= 0 ? moved [ input ] : MACHINES_NONE;

	}

	in.nodes = stock::move ( sorted );
	in.result = in.result >= 0 ? moved [ in.result ] : MACHINES_NONE;

	return true;

}

bool animation::composing_check ( const machine& made, stock::text& why ) {

	for ( int32_t n = 0; n < made.nodes.count ( ); n++ ) {

		const pose_node& node = made.nodes [ n ];

		if ( composing_find ( made, node.name.get ( ) ) != n ) {

			why = stock::writer ( ).add ( "two poses are named " ).add ( node.name ).take ( );

			return false;

		}

		if ( stock::is_finite ( node.amount ) && stock::is_finite ( node.place [ 0 ] ) && stock::is_finite ( node.place [ 1 ] ) )
			continue;

		why = stock::writer ( ).add ( "pose " ).add ( node.name ).add ( " has a number that is not one" ).take ( );

		return false;

	}

	return true;

}

void animation::composing_write ( stock::json_writer& to, const machine& from ) {

	if ( from.nodes.empty ( ) )
		return;

	if ( from.result >= 0 ) {

		stock::json_key ( to, "result" );
		stock::json_write_text ( to, from.nodes [ from.result ].name.get ( ) );

	}

	stock::json_key ( to, "poses" );
	stock::json_begin_list ( to );

	for ( const pose_node& node : from.nodes )
		composing_write_node ( to, from, node );

	stock::json_end ( to );

}

void animation::composing_write_node ( stock::json_writer& to, const machine& from, const pose_node& node ) {

	const pose_shape& shape = composing_shape ( node.kind );
	bool linked = false;

	for ( int32_t input : node.inputs )
		linked = linked || input >= 0;

	stock::json_begin_object ( to );
	stock::json_key ( to, "name" );
	stock::json_write_text ( to, node.name.get ( ) );
	stock::json_key ( to, "kind" );
	stock::json_write_text ( to, shape.name );

	if ( linked ) {

		stock::json_key ( to, "inputs" );
		stock::json_begin_object ( to );

		for ( int32_t s = 0; s < composing_slots ( node.kind ); s++ ) {

			if ( node.inputs [ s ] < 0 )
				continue;

			stock::json_key ( to, shape.slots [ s ] );
			stock::json_write_text ( to, from.nodes [ node.inputs [ s ] ].name.get ( ) );

		}

		stock::json_end ( to );

	}

	if ( shape.layer && node.layer >= 0 ) {

		stock::json_key ( to, "layer" );
		stock::json_write_text ( to, from.layers [ node.layer ].name.get ( ) );

	}

	if ( shape.clip ) {

		stock::json_key ( to, "clip" );
		stock::json_write_text ( to, node.clip.get ( ) );

	}

	if ( shape.amount ) {

		stock::json_key ( to, "amount" );
		stock::json_write_number ( to, node.amount );

	}

	if ( shape.amount && node.parameter >= 0 ) {

		stock::json_key ( to, "parameter" );
		stock::json_write_text ( to, from.parameters [ node.parameter ].name.get ( ) );

	}

	if ( shape.mask && !node.mask.empty ( ) ) {

		stock::json_key ( to, "mask" );
		stock::json_begin_list ( to );

		for ( const stock::text& joint : node.mask )
			stock::json_write_text ( to, joint.get ( ) );

		stock::json_end ( to );

	}

	stock::json_key ( to, "place" );
	stock::json_begin_list ( to );
	stock::json_write_number ( to, node.place [ 0 ] );
	stock::json_write_number ( to, node.place [ 1 ] );
	stock::json_end ( to );
	stock::json_end ( to );

}

void animation::composing_drop ( machine& from, int32_t node ) {

	for ( pose_node& one : from.nodes )
		for ( int32_t& input : one.inputs )
			input = input == node ? MACHINES_NONE : input > node ? input - 1 : input;

	from.result = from.result == node ? MACHINES_NONE : from.result > node ? from.result - 1 : from.result;
	from.nodes.remove ( node );

}

void animation::composing_drop_layer ( machine& from, int32_t layer ) {

	for ( pose_node& one : from.nodes )
		one.layer = one.layer == layer ? MACHINES_NONE : one.layer > layer ? one.layer - 1 : one.layer;

}

float animation::composing_amount ( pose_kind kind ) {

	return kind == pose_kind::CLIP || kind == pose_kind::AMONG ? 0.0f : 1.0f;

}

float animation::composing_value ( const machine& made, const pose_node& node, const animator_input& input ) {

	if ( node.parameter < 0 )
		return node.amount;

	float value = animators_value ( input, made, node.parameter );

	return composing_amount ( node.kind ) > 0.0f ? value * node.amount : value + node.amount;

}

float animation::composing_weight ( const machine& made, const pose_node& node, const animator_input& input ) {

	return stock::clamp ( composing_value ( made, node, input ), 0.0f, 1.0f );

}

float animation::composing_among ( const machine& made, const pose_node& node, const animator_input& input ) {

	int32_t last = 0;

	for ( int32_t s = 1; s < MACHINES_POSE_SLOTS; s++ )
		last = node.inputs [ s ] >= 0 ? s : last;

	return stock::clamp ( composing_value ( made, node, input ), 0.0f, static_cast < float > ( last ) );

}

bool animation::composing_uses ( const machine& made, const pose_node& node, int32_t slot, const animator_input& input ) {

	if ( node.inputs [ slot ] < 0 )
		return false;

	if ( node.kind == pose_kind::BLEND && slot == 0 )
		return !node.mask.empty ( ) || composing_weight ( made, node, input ) < 1.0f;

	if ( ( node.kind == pose_kind::BLEND || node.kind == pose_kind::ADD ) && slot == 1 )
		return composing_weight ( made, node, input ) > 0.0f;

	return node.kind != pose_kind::AMONG || stock::abs ( composing_among ( made, node, input ) - static_cast < float > ( slot ) ) < 1.0f;

}

void animation::composing_needs ( const machine& made, const animator_input& input, uint8_t* needed ) {

	needed [ made.result ] = 1;

	for ( int32_t n = made.result; n >= 0; n-- )
		for ( int32_t s = 0; needed [ n ] && s < MACHINES_POSE_SLOTS; s++ )
			if ( composing_uses ( made, made.nodes [ n ], s, input ) )
				needed [ made.nodes [ n ].inputs [ s ] ] = 1;

}

float animation::composing_time ( const machine& made, const pose_node& node, const animator_input& input, const animator_run& run, float length ) {

	if ( node.layer >= 0 )
		return run.layers [ node.layer ].phase * length;

	return stock::clamp ( composing_value ( made, node, input ) * ( node.parameter >= 0 ? length : 1.0f ), 0.0f, length );

}

void animation::composing_node_pose ( const shelf_model& model, const machine& made, int32_t index, const animator_input& input, const animator_run& run, animator_scratch& scratch ) {

	const pose_node& node = made.nodes [ index ];
	pose& out = scratch.nodes [ index ];

	auto given = [ & ] ( int32_t slot ) -> const pose& {

		return node.inputs [ slot ] >= 0 ? scratch.nodes [ node.inputs [ slot ] ] : model.rest;

	};

	switch ( node.kind ) {

		case pose_kind::LAYER: {

			if ( node.layer >= 0 )
				animators_layer_pose ( model, made, node.layer, input, run, scratch, out );
			else
				poses_copy ( model.rest, out );

			break;

		}

		case pose_kind::CLIP: {

			int32_t clip = animators_clip ( model, node.clip.get ( ) );

			if ( clip >= 0 )
				animators_sample ( model, clip, composing_time ( made, node, input, run, model.clips [ clip ].length ), out );
			else
				poses_copy ( model.rest, out );

			break;

		}

		case pose_kind::REST: {

			poses_copy ( model.rest, out );

			break;

		}

		case pose_kind::BLEND: {

			float weight = composing_weight ( made, node, input );

			if ( weight >= 1.0f && node.mask.empty ( ) ) {

				poses_copy ( given ( 1 ), out );

				break;

			}

			poses_copy ( given ( 0 ), out );

			if ( weight > 0.0f )
				poses_blend ( out, given ( 1 ), weight, animators_mask_of ( model, node.mask, scratch ) );

			break;

		}

		case pose_kind::ADD: {

			float weight = composing_weight ( made, node, input );

			poses_copy ( given ( 0 ), out );

			if ( weight > 0.0f && node.inputs [ 1 ] >= 0 )
				poses_add ( out, given ( 1 ), weight, animators_mask_of ( model, node.mask, scratch ) );

			break;

		}

		case pose_kind::DIFFERENCE: {

			poses_difference ( given ( 0 ), given ( 1 ), out );

			break;

		}

		case pose_kind::AMONG: {

			float value = composing_among ( made, node, input );
			int32_t low = static_cast < int32_t > ( value );
			float share = value - static_cast < float > ( low );

			poses_copy ( given ( low ), out );

			if ( share > 0.0f )
				poses_blend ( out, given ( low + 1 ), share, nullptr );

			break;

		}

		case pose_kind::MIRROR: {

			mirroring_pose ( model.mirrors, given ( 0 ), out );

			break;

		}

	}

}

void animation::composing_pose ( const shelf_model& model, const machine& made, const animator_input& input, const animator_run& run, animator_scratch& scratch, pose& out ) {

	uint8_t needed [ MACHINES_POSES_MOST ] = { };

	composing_needs ( made, input, needed );

	if ( scratch.nodes.count ( ) < made.nodes.count ( ) )
		scratch.nodes.resize ( made.nodes.count ( ) );

	for ( int32_t n = 0; n <= made.result; n++ )
		if ( needed [ n ] )
			composing_node_pose ( model, made, n, input, run, scratch );

	poses_copy ( scratch.nodes [ made.result ], out );

}