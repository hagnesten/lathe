#include "animation/skeletal/wiring/wiring.h"
#include "animation/skeletal/limbs/limbs.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/ties/ties.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

constinit const animation::wiring_shape animation::wiring_shapes [ WIRING_KINDS ] = {

	{ .name = "joint", .tip = "Where a joint is in the character's space, and how it is turned", .joint = true },
	{ .name = "time", .tip = "The seconds the game has played" },
	{ .name = "add", .tip = "One value plus another", .slots = { { "a" }, { "b" } } },
	{ .name = "subtract", .tip = "One value less another", .slots = { { "a" }, { "b" } } },
	{ .name = "multiply", .tip = "One value times another", .slots = { { "a", { 1.0f, 1.0f, 1.0f, 1.0f } }, { "b", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "mix", .tip = "Goes from one value to another by an amount", .slots = { { "a" }, { "b", { 1.0f, 1.0f, 1.0f, 1.0f } }, { "amount", { 0.5f, 0.5f, 0.5f, 0.5f } } } },
	{ .name = "limit", .tip = "Keeps a value between two others", .slots = { { "value" }, { "least" }, { "most", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "remap", .tip = "Moves a value from one range to another, kept inside it", .slots = { { "value" }, { "from" }, { "to", { 1.0f, 1.0f, 1.0f, 1.0f } }, { "into" }, { "onto", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "sine", .tip = "A wave between -1 and 1 that repeats each time its value grows by 1", .slots = { { "value" } } },
	{ .name = "length", .tip = "How long a vector is", .slots = { { "value" } } },
	{ .name = "combine", .tip = "A vector from three numbers", .slots = { { "x" }, { "y" }, { "z" } } },
	{ .name = "angle", .tip = "A turn about an axis, in degrees", .slots = { { "axis", { 1.0f, 0.0f, 0.0f, 0.0f }, false }, { "degrees" } } },
	{ .name = "turn_by", .tip = "One turn after another", .slots = { { "a", { 0.0f, 0.0f, 0.0f, 1.0f }, false }, { "b", { 0.0f, 0.0f, 0.0f, 1.0f }, false } } },
	{ .name = "turned", .tip = "A vector turned by a turn", .slots = { { "value" }, { "by", { 0.0f, 0.0f, 0.0f, 1.0f }, false } } },
	{ .name = "move", .tip = "Moves a joint, in the character's space", .joint = true, .slots = { { "by" }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "turn", .tip = "Turns a joint further, about its own axes", .joint = true, .slots = { { "by", { 0.0f, 0.0f, 0.0f, 1.0f }, false }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "place", .tip = "Puts a joint somewhere in the character's space", .joint = true, .slots = { { "at" }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "face", .tip = "Gives a joint a turn in the character's space", .joint = true, .slots = { { "turn", { 0.0f, 0.0f, 0.0f, 1.0f }, false }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "reach", .tip = "Bends the two joints above a joint so that it gets to a place", .joint = true, .slots = { { "at" }, { "pole" }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "point", .tip = "Turns a joint so that an axis of it points at a place", .joint = true, .slots = { { "at" }, { "axis", { 0.0f, 0.0f, 1.0f, 0.0f }, false }, { "up", { 0.0f, 1.0f, 0.0f, 0.0f }, false }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } },
	{ .name = "follow", .tip = "Takes a joint along with another as they are in the rest pose", .joint = true, .source = true, .slots = { { "offset" }, { "weight", { 1.0f, 1.0f, 1.0f, 1.0f } } } }

};

const animation::wiring_shape& animation::wiring_shape_of ( wiring_kind kind ) {

	return wiring_shapes [ static_cast < int32_t > ( kind ) ];

}

bool animation::wiring_kind_find ( const char* name, wiring_kind& out ) {

	for ( int32_t k = 0; name && k < WIRING_KINDS; k++ ) {

		if ( !( stock::text ( name ) == wiring_shapes [ k ].name ) )
			continue;

		out = static_cast < wiring_kind > ( k );

		return true;

	}

	return false;

}

int32_t animation::wiring_slots ( wiring_kind kind ) {

	int32_t count = 0;

	while ( count < WIRING_SLOTS && wiring_shape_of ( kind ).slots [ count ].name )
		count++;

	return count;

}

bool animation::wiring_read ( const char* letters, int32_t size, wiring& out, stock::text& why ) {

	stock::json_document json;

	out = wiring ( );

	if ( size > WIRING_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > WIRING_FILE_MOST ? "a rig file is at most 1 MB" : "the rig file is not JSON" );

		return false;

	}

	int32_t controls = stock::json_member ( json, 0, "controls" );
	int32_t nodes = stock::json_member ( json, 0, "nodes" );

	for ( int32_t c = 0; stock::json_item ( json, controls, c ) >= 0; c++ )
		if ( !wiring_read_control ( json, stock::json_item ( json, controls, c ), out, why ) )
			return false;

	for ( int32_t n = 0; stock::json_item ( json, nodes, n ) >= 0; n++ )
		if ( !wiring_read_node ( json, stock::json_item ( json, nodes, n ), out, why ) )
			return false;

	return true;

}

bool animation::wiring_name_fine ( const wiring& in, const char* name, stock::text& why ) {

	stock::text wanted = stock::text ( name ? name : "" );

	if ( wanted.empty ( ) )
		why = stock::text ( "a control or a node of a rig needs a name" );
	else if ( wanted.find ( "." ) >= 0 )
		why = stock::writer ( ).add ( wanted ).add ( " has a dot, which picks a part of a value" ).take ( );
	else if ( wiring_control_find ( in, name ) >= 0 || wiring_node_find ( in, name ) >= 0 )
		why = stock::writer ( ).add ( "the rig already has something named " ).add ( wanted ).take ( );
	else
		return true;

	return false;

}

bool animation::wiring_read_control ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	wiring_control made;

	if ( !wiring_name_fine ( into, name, why ) )
		return false;

	made.name = stock::text ( name );
	made.key = machines_key ( name );
	made.value = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "value" ), 0.0 ) );
	made.least = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "least" ), 0.0 ) );
	made.most = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "most" ), 1.0 ) );

	if ( into.controls.count ( ) >= WIRING_CONTROLS_MOST || !stock::is_finite ( made.value ) || !stock::is_finite ( made.least ) || !stock::is_finite ( made.most ) || made.least >= made.most || made.value < made.least || made.value > made.most ) {

		why = stock::writer ( ).add ( "control " ).add ( made.name ).add ( into.controls.count ( ) >= WIRING_CONTROLS_MOST ? " is past the 64 a rig takes" : " needs a least below its most and a value between them" ).take ( );

		return false;

	}

	into.controls.push ( stock::move ( made ) );

	return true;

}

void animation::wiring_node_start ( wiring_node& into, wiring_kind kind, int32_t index ) {

	into.kind = kind;
	into.place [ 0 ] = static_cast < float > ( index % WIRING_ROW ) * WIRING_ACROSS;
	into.place [ 1 ] = static_cast < float > ( index / WIRING_ROW ) * WIRING_DOWN;

	for ( int32_t s = 0; s < WIRING_SLOTS; s++ ) {

		const wiring_slot& slot = wiring_shape_of ( kind ).slots [ s ];

		into.inputs [ s ] = wiring_input ( );
		into.inputs [ s ].spread = slot.spread;

		for ( int32_t v = 0; v < 4; v++ )
			into.inputs [ s ].value [ v ] = slot.value [ v ];

	}

}

bool animation::wiring_read_node ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* kind = stock::json_text_of ( json, stock::json_member ( json, node, "kind" ) );
	const char* joint = stock::json_text_of ( json, stock::json_member ( json, node, "joint" ) );
	const char* source = stock::json_text_of ( json, stock::json_member ( json, node, "source" ) );
	int32_t place = stock::json_member ( json, node, "place" );
	wiring_node made;
	wiring_kind wanted = wiring_kind::ADD;

	if ( !wiring_name_fine ( into, name, why ) )
		return false;

	made.name = stock::text ( name );

	if ( into.nodes.count ( ) >= WIRING_NODES_MOST || !wiring_kind_find ( kind, wanted ) ) {

		why = stock::writer ( ).add ( "node " ).add ( made.name ).add ( into.nodes.count ( ) >= WIRING_NODES_MOST ? " is past the 256 a rig takes" : " has no kind a rig knows" ).take ( );

		return false;

	}

	wiring_node_start ( made, wanted, into.nodes.count ( ) );
	made.joint = stock::text ( joint ? joint : "" );
	made.source = stock::text ( source ? source : "" );

	for ( int32_t s = 0; s < wiring_slots ( wanted ); s++ ) {

		const char* slot = wiring_shape_of ( wanted ).slots [ s ].name;
		int32_t given = stock::json_member ( json, node, slot );

		if ( given < 0 || wiring_read_input ( json, given, into, made.inputs [ s ] ) )
			continue;

		const char* words = stock::json_text_of ( json, given );

		why = stock::writer ( ).add ( slot ).add ( " of node " ).add ( made.name ).add ( words ? " takes " : " is not a number, three or four numbers, or a name" ).add ( words ? words : "" ).add ( words ? ", which is no control and no earlier node" : "" ).take ( );

		return false;

	}

	for ( int32_t a = 0; a < 2; a++ )
		made.place [ a ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, place, a ), static_cast < double > ( made.place [ a ] ) ) );

	into.nodes.push ( stock::move ( made ) );

	return true;

}

bool animation::wiring_read_input ( const stock::json_document& json, int32_t node, const wiring& in, wiring_input& out ) {

	const char* words = stock::json_text_of ( json, node );

	if ( words )
		return wiring_refer ( in, words, out );

	if ( stock::json_kind_of ( json, node ) == stock::json_kind::NUMBER ) {

		float value = static_cast < float > ( stock::json_number_of ( json, node, 0.0 ) );

		out.from = wiring_from::FIXED;
		out.spread = true;

		for ( float& part : out.value )
			part = value;

		return stock::is_finite ( value );

	}

	int32_t count = 0;

	while ( count < 5 && stock::json_kind_of ( json, stock::json_item ( json, node, count ) ) == stock::json_kind::NUMBER )
		count++;

	if ( count < 3 || count > 4 || stock::json_item ( json, node, count ) >= 0 )
		return false;

	out.from = wiring_from::FIXED;
	out.spread = false;
	out.value [ 3 ] = 0.0f;

	for ( int32_t v = 0; v < count; v++ ) {

		out.value [ v ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, node, v ), 0.0 ) );

		if ( !stock::is_finite ( out.value [ v ] ) )
			return false;

	}

	return true;

}

bool animation::wiring_refer ( const wiring& in, const char* words, wiring_input& out ) {

	const char* parts [ ] = { "", "x", "y", "z", "turn" };
	stock::text whole = stock::text ( words ? words : "" );
	int32_t dot = whole.find ( "." );
	stock::text name = dot < 0 ? whole : whole.part ( 0, dot );
	stock::text part = dot < 0 ? stock::text ( ) : whole.part ( dot + 1, whole.size ( ) - dot - 1 );
	int32_t control = wiring_control_find ( in, name.get ( ) );
	int32_t node = wiring_node_find ( in, name.get ( ) );

	if ( ( dot >= 0 && part.empty ( ) ) || ( control < 0 && node < 0 ) )
		return false;

	for ( int32_t p = 0; p < 5; p++ ) {

		if ( !( part == parts [ p ] ) )
			continue;

		if ( static_cast < wiring_part > ( p ) == wiring_part::TURN && ( node < 0 || in.nodes [ node ].kind != wiring_kind::JOINT ) )
			return false;

		out.from = control >= 0 ? wiring_from::CONTROL : wiring_from::NODE;
		out.index = control >= 0 ? control : node;
		out.part = static_cast < wiring_part > ( p );

		return true;

	}

	return false;

}

stock::text animation::wiring_reference ( const wiring& in, const wiring_input& input ) {

	const char* parts [ ] = { "", ".x", ".y", ".z", ".turn" };

	if ( input.from == wiring_from::FIXED )
		return stock::text ( );

	return stock::writer ( ).add ( input.from == wiring_from::CONTROL ? in.controls [ input.index ].name : in.nodes [ input.index ].name ).add ( parts [ static_cast < int32_t > ( input.part ) ] ).take ( );

}

void animation::wiring_write ( const wiring& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "controls" );
	stock::json_begin_list ( to );

	for ( const wiring_control& one : from.controls ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "value" );
		stock::json_write_number ( to, one.value );
		stock::json_key ( to, "least" );
		stock::json_write_number ( to, one.least );
		stock::json_key ( to, "most" );
		stock::json_write_number ( to, one.most );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "nodes" );
	stock::json_begin_list ( to );

	for ( const wiring_node& one : from.nodes ) {

		const wiring_shape& shape = wiring_shape_of ( one.kind );

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "kind" );
		stock::json_write_text ( to, shape.name );

		if ( shape.joint ) {

			stock::json_key ( to, "joint" );
			stock::json_write_text ( to, one.joint.get ( ) );

		}

		if ( shape.source ) {

			stock::json_key ( to, "source" );
			stock::json_write_text ( to, one.source.get ( ) );

		}

		for ( int32_t s = 0; s < wiring_slots ( one.kind ); s++ ) {

			stock::json_key ( to, shape.slots [ s ].name );
			wiring_write_input ( to, from, one.inputs [ s ] );

		}

		stock::json_key ( to, "place" );
		stock::json_begin_list ( to );
		stock::json_write_number ( to, one.place [ 0 ] );
		stock::json_write_number ( to, one.place [ 1 ] );
		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void animation::wiring_write_input ( stock::json_writer& to, const wiring& in, const wiring_input& input ) {

	if ( input.from != wiring_from::FIXED ) {

		stock::json_write_text ( to, wiring_reference ( in, input ).get ( ) );

		return;

	}

	if ( input.spread ) {

		stock::json_write_number ( to, input.value [ 0 ] );

		return;

	}

	stock::json_begin_list ( to );

	for ( float part : input.value )
		stock::json_write_number ( to, part );

	stock::json_end ( to );

}

int32_t animation::wiring_control_find ( const wiring& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.controls.count ( ); i++ )
		if ( in.controls [ i ].name == name )
			return i;

	return -1;

}

int32_t animation::wiring_node_find ( const wiring& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.nodes.count ( ); i++ )
		if ( in.nodes [ i ].name == name )
			return i;

	return -1;

}

bool animation::wiring_missing ( const wiring& in, const skeleton& bones, stock::text& why ) {

	for ( const wiring_node& one : in.nodes ) {

		const wiring_shape& shape = wiring_shape_of ( one.kind );
		bool joint = !shape.joint || skeletons_find ( bones, one.joint.get ( ) ) >= 0;
		bool source = !shape.source || skeletons_find ( bones, one.source.get ( ) ) >= 0;

		if ( joint && source )
			continue;

		const stock::text& lost = joint ? one.source : one.joint;

		why = stock::writer ( ).add ( "node " ).add ( one.name ).add ( lost.empty ( ) ? " names no joint" : " names a joint the model does not have: " ).add ( lost ).take ( );

		return true;

	}

	return false;

}

stock::vector3 animation::wiring_vector ( const wiring_value& from ) {

	return { from.whole [ 0 ], from.whole [ 1 ], from.whole [ 2 ] };

}

animation::wiring_value animation::wiring_input_value ( const wiring_input& input, const float* controls, const stock::list < wiring_value >& values ) {

	wiring_value made;

	if ( input.from == wiring_from::NODE )
		made = values [ input.index ];

	for ( int32_t v = 0; v < 4 && input.from != wiring_from::NODE; v++ )
		made.whole [ v ] = input.from == wiring_from::CONTROL ? controls [ input.index ] : input.value [ v ];

	if ( input.part == wiring_part::TURN ) {

		made.whole [ 0 ] = made.turn.x;
		made.whole [ 1 ] = made.turn.y;
		made.whole [ 2 ] = made.turn.z;
		made.whole [ 3 ] = made.turn.w;

	} else if ( input.part != wiring_part::WHOLE ) {

		float part = made.whole [ static_cast < int32_t > ( input.part ) - 1 ];

		for ( float& one : made.whole )
			one = part;

	}

	made.turn = stock::normalize ( stock::quaternion { made.whole [ 0 ], made.whole [ 1 ], made.whole [ 2 ], made.whole [ 3 ] } );

	return made;

}

void animation::wiring_run ( const wiring& in, const skeleton& bones, const float* controls, float time, float weight, pose& posed, stock::list < wiring_value >& values ) {

	values.clear ( );

	if ( !skeletons_fits ( bones, posed ) )
		return;

	for ( const wiring_node& one : in.nodes ) {

		wiring_value inputs [ WIRING_SLOTS ];
		wiring_value made;

		for ( int32_t s = 0; s < wiring_slots ( one.kind ); s++ )
			inputs [ s ] = wiring_input_value ( one.inputs [ s ], controls, values );

		wiring_node_run ( one, bones, inputs, time, weight, posed, made );
		values.push ( made );

	}

}

void animation::wiring_node_run ( const wiring_node& one, const skeleton& bones, const wiring_value* inputs, float time, float weight, pose& posed, wiring_value& out ) {

	const float* a = inputs [ 0 ].whole;
	const float* b = inputs [ 1 ].whole;
	const float* c = inputs [ 2 ].whole;

	if ( one.kind >= wiring_kind::MOVE ) {

		wiring_joint_run ( one, bones, inputs, weight, posed );

		return;

	}

	if ( one.kind == wiring_kind::JOINT ) {

		stock::list < stock::transform > places;
		int32_t joint = skeletons_find ( bones, one.joint.get ( ) );

		if ( joint < 0 )
			return;

		skeletons_places ( bones, posed, places );
		out.whole [ 0 ] = places [ joint ].position.x;
		out.whole [ 1 ] = places [ joint ].position.y;
		out.whole [ 2 ] = places [ joint ].position.z;
		out.turn = places [ joint ].rotation;

		return;

	}

	if ( one.kind == wiring_kind::ANGLE || one.kind == wiring_kind::TURN_BY ) {

		stock::vector3 axis = wiring_vector ( inputs [ 0 ] );
		stock::quaternion turn = stock::normalize ( inputs [ 0 ].turn * inputs [ 1 ].turn );

		if ( one.kind == wiring_kind::ANGLE )
			turn = stock::length ( axis ) < LIMBS_SHORTEST ? stock::quaternion ( ) : stock::axis_angle ( stock::normalize ( axis ), b [ 0 ] * stock::pi_float / 180.0f );

		out.whole [ 0 ] = turn.x;
		out.whole [ 1 ] = turn.y;
		out.whole [ 2 ] = turn.z;
		out.whole [ 3 ] = turn.w;

		return;

	}

	stock::vector3 turned = stock::rotate ( inputs [ 1 ].turn, wiring_vector ( inputs [ 0 ] ) );
	const float around [ 4 ] = { turned.x, turned.y, turned.z, 0.0f };
	const float joined [ 4 ] = { a [ 0 ], b [ 0 ], c [ 0 ], 0.0f };
	float length = stock::length ( wiring_vector ( inputs [ 0 ] ) );

	for ( int32_t v = 0; v < 4; v++ ) {

		float made = 0.0f;
		float span = c [ v ] - b [ v ];

		switch ( one.kind ) {

			case wiring_kind::TIME: made = time; break;
			case wiring_kind::ADD: made = a [ v ] + b [ v ]; break;
			case wiring_kind::SUBTRACT: made = a [ v ] - b [ v ]; break;
			case wiring_kind::MULTIPLY: made = a [ v ] * b [ v ]; break;
			case wiring_kind::MIX: made = a [ v ] + ( b [ v ] - a [ v ] ) * c [ v ]; break;
			case wiring_kind::LIMIT: made = stock::min ( stock::max ( a [ v ], b [ v ] ), c [ v ] ); break;
			case wiring_kind::REMAP: made = inputs [ 3 ].whole [ v ] + ( inputs [ 4 ].whole [ v ] - inputs [ 3 ].whole [ v ] ) * ( span == 0.0f ? 0.0f : stock::clamp ( ( a [ v ] - b [ v ] ) / span, 0.0f, 1.0f ) ); break;
			case wiring_kind::SINE: made = stock::sin ( ( a [ v ] - stock::floor ( a [ v ] ) ) * stock::pi_float * 2.0f ); break;
			case wiring_kind::LENGTH: made = length; break;
			case wiring_kind::COMBINE: made = joined [ v ]; break;
			default: made = around [ v ]; break;

		}

		out.whole [ v ] = stock::is_finite ( made ) ? made : 0.0f;

	}

}

void animation::wiring_joint_run ( const wiring_node& one, const skeleton& bones, const wiring_value* inputs, float weight, pose& posed ) {

	int32_t joint = skeletons_find ( bones, one.joint.get ( ) );
	stock::list < stock::transform > places;
	stock::vector3 given = wiring_vector ( inputs [ 0 ] );
	float amount = stock::clamp ( inputs [ wiring_slots ( one.kind ) - 1 ].whole [ 0 ], 0.0f, 1.0f ) * weight;

	if ( joint < 0 || !( amount > 0.0f ) )
		return;

	if ( one.kind == wiring_kind::REACH ) {

		limbs_two_bone ( bones, posed, joint, given, wiring_vector ( inputs [ 1 ] ), amount );

		return;

	}

	if ( one.kind == wiring_kind::POINT || one.kind == wiring_kind::FOLLOW ) {

		tie_rule rule;

		rule.kind = one.kind == wiring_kind::POINT ? TIES_POINT : TIES_FOLLOW;
		rule.joint = joint;
		rule.weight = amount;

		if ( one.kind == wiring_kind::POINT ) {

			rule.place.position = given;
			rule.axis = wiring_vector ( inputs [ 1 ] );
			rule.up = wiring_vector ( inputs [ 2 ] );

		} else {

			rule.source = skeletons_find ( bones, one.source.get ( ) );
			rule.offset = given;

			if ( rule.source < 0 )
				return;

		}

		ties_solve ( bones, posed, rule );

		return;

	}

	if ( one.kind == wiring_kind::TURN ) {

		posed.locals [ joint ].rotation = stock::normalize ( posed.locals [ joint ].rotation * stock::slerp ( stock::quaternion ( ), inputs [ 0 ].turn, amount ) );

		return;

	}

	skeletons_places ( bones, posed, places );

	stock::transform here = places [ joint ];

	if ( one.kind == wiring_kind::MOVE )
		here.position = here.position + given * amount;
	else if ( one.kind == wiring_kind::PLACE )
		here.position = stock::lerp ( here.position, given, amount );
	else
		here.rotation = stock::slerp ( here.rotation, inputs [ 0 ].turn, amount );

	wiring_joint_write ( bones, places, joint, here.position, here.rotation, posed );

}

void animation::wiring_joint_write ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint, stock::vector3 position, stock::quaternion rotation, pose& posed ) {

	int32_t parent = bones.joints [ joint ].parent;
	stock::transform above = parent >= 0 ? places [ parent ] : stock::transform ( );

	posed.locals [ joint ].position = stock::transform_point ( stock::transform_inverse ( above ), position );
	posed.locals [ joint ].rotation = stock::normalize ( stock::conjugate ( above.rotation ) * rotation );

}