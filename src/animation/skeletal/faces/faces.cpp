#include "animation/skeletal/faces/faces.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/machines/machines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* animation::faces_channel_name ( face_channel channel ) {

	const char* names [ static_cast < int32_t > ( face_channel::COUNT ) ] = { "weight", "turn_x", "turn_y", "turn_z", "move_x", "move_y", "move_z" };

	return names [ static_cast < int32_t > ( channel ) ];

}

const char* animation::faces_channel_title ( face_channel channel ) {

	const char* titles [ static_cast < int32_t > ( face_channel::COUNT ) ] = { "weight", "turn x", "turn y", "turn z", "move x", "move y", "move z" };

	return titles [ static_cast < int32_t > ( channel ) ];

}

bool animation::faces_channel_find ( const char* name, face_channel& out ) {

	for ( int32_t c = 0; name && c < static_cast < int32_t > ( face_channel::COUNT ); c++ ) {

		if ( !stock::equal ( name, faces_channel_name ( static_cast < face_channel > ( c ) ) ) )
			continue;

		out = static_cast < face_channel > ( c );

		return true;

	}

	return false;

}

bool animation::faces_turns ( face_channel channel ) {

	return channel >= face_channel::TURN_X && channel <= face_channel::TURN_Z;

}

int32_t animation::faces_axis ( face_channel channel ) {

	return ( static_cast < int32_t > ( channel ) - static_cast < int32_t > ( face_channel::TURN_X ) ) % 3;

}

bool animation::faces_same ( const face_control& a, const face_control& b ) {

	return a.channel == b.channel && a.name == b.name;

}

int32_t animation::faces_find ( const stock::list < face_map >& in, const char* path ) {

	for ( int32_t i = 0; path && i < in.count ( ); i++ )
		if ( in [ i ].path == path )
			return i;

	return -1;

}

int32_t animation::faces_row_find ( const face_map& in, const face_control& to ) {

	for ( int32_t r = 0; r < in.rows.count ( ); r++ )
		if ( faces_same ( in.rows [ r ].to, to ) )
			return r;

	return -1;

}

int32_t animation::faces_source_find ( const face_row& in, const face_control& of ) {

	for ( int32_t s = 0; s < in.from.count ( ); s++ )
		if ( faces_same ( in.from [ s ].of, of ) )
			return s;

	return -1;

}

bool animation::faces_read_control ( const stock::json_document& json, int32_t node, const char* member, face_control& out ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, member ) );
	int32_t channel = stock::json_member ( json, node, "channel" );

	if ( !name || !name [ 0 ] || ( channel >= 0 && !faces_channel_find ( stock::json_text_of ( json, channel ), out.channel ) ) )
		return false;

	out.name = stock::text ( name );

	return true;

}

bool animation::faces_read_row ( const stock::json_document& json, int32_t node, face_row& out ) {

	int32_t from = stock::json_member ( json, node, "from" );

	if ( !faces_read_control ( json, node, "to", out.to ) || stock::json_kind_of ( json, from ) != stock::json_kind::LIST )
		return false;

	for ( int32_t i = 0; stock::json_item ( json, from, i ) >= 0; i++ ) {

		int32_t item = stock::json_item ( json, from, i );
		face_source made;
		const char* names [ 4 ] = { "low", "high", "least", "most" };
		float* values [ 4 ] = { &made.low, &made.high, &made.least, &made.most };

		if ( i >= FACES_SOURCES_MOST || !faces_read_control ( json, item, "of", made.of ) || faces_source_find ( out, made.of ) >= 0 )
			return false;

		for ( int32_t v = 0; v < 4; v++ ) {

			double read = stock::json_number_of ( json, stock::json_member ( json, item, names [ v ] ), static_cast < double > ( *values [ v ] ) );

			if ( !( stock::abs ( read ) <= static_cast < double > ( FACES_VALUE_MOST ) ) )
				return false;

			*values [ v ] = static_cast < float > ( read );

		}

		if ( made.low == made.high )
			return false;

		out.from.push ( stock::move ( made ) );

	}

	return !out.from.empty ( );

}

bool animation::faces_read ( const stock::json_document& json, int32_t node, stock::list < face_map >& out, stock::text& why ) {

	out.clear ( );

	for ( int32_t i = 0; stock::json_item ( json, node, i ) >= 0; i++ ) {

		int32_t item = stock::json_item ( json, node, i );
		int32_t rows = stock::json_member ( json, item, "rows" );
		const char* path = stock::json_text_of ( json, stock::json_member ( json, item, "of" ) );
		face_map made;

		if ( !path || !path [ 0 ] || faces_find ( out, path ) >= 0 ) {

			why = stock::text ( "each face table needs the model it reads, and one model has one table" );

			return false;

		}

		made.path = stock::text ( path );

		for ( int32_t r = 0; stock::json_item ( json, rows, r ) >= 0; r++ ) {

			face_row row;

			if ( r >= FACES_ROWS_MOST || !faces_read_row ( json, stock::json_item ( json, rows, r ), row ) || faces_row_find ( made, row.to ) >= 0 ) {

				why = stock::writer ( ).add ( "row " ).number ( r + 1 ).add ( " of the face table for " ).add ( path ).add ( " cannot be read" ).take ( );

				return false;

			}

			made.rows.push ( stock::move ( row ) );

		}

		out.push ( stock::move ( made ) );

	}

	return true;

}

void animation::faces_write ( const stock::list < face_map >& from, stock::json_writer& to ) {

	auto control = [ & ] ( const char* member, const face_control& one ) {

		stock::json_key ( to, member );
		stock::json_write_text ( to, one.name.get ( ) );

		if ( one.channel == face_channel::WEIGHT )
			return;

		stock::json_key ( to, "channel" );
		stock::json_write_text ( to, faces_channel_name ( one.channel ) );

	};

	auto number = [ & ] ( const char* member, float value, float usual ) {

		if ( value == usual )
			return;

		stock::json_key ( to, member );
		stock::json_write_number ( to, static_cast < double > ( value ) );

	};

	stock::json_begin_list ( to );

	for ( const face_map& map : from ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "of" );
		stock::json_write_text ( to, map.path.get ( ) );
		stock::json_key ( to, "rows" );
		stock::json_begin_list ( to );

		for ( const face_row& row : map.rows ) {

			stock::json_begin_object ( to );
			control ( "to", row.to );
			stock::json_key ( to, "from" );
			stock::json_begin_list ( to );

			for ( const face_source& one : row.from ) {

				stock::json_begin_object ( to );
				control ( "of", one.of );
				number ( "low", one.low, 0.0f );
				number ( "high", one.high, 1.0f );
				number ( "least", one.least, 0.0f );
				number ( "most", one.most, 1.0f );
				stock::json_end ( to );

			}

			stock::json_end ( to );
			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );

}

stock::list < stock::text > animation::faces_words ( const stock::text& name ) {

	stock::list < stock::text > out;

	for ( int32_t at = name.find_last ( ':' ) + 1; at < name.size ( ); ) {

		int32_t end = anatomy_word_end ( name, at );
		char first = stock::lower ( name [ at ] );
		stock::writer word;

		for ( int32_t i = at; i < end; i++ )
			word.letter ( stock::lower ( name [ i ] ) );

		at = end;

		if ( ( first < 'a' || first > 'z' ) && ( first < '0' || first > '9' ) )
			continue;

		stock::text made = word.take ( );

		out.push ( made == "l" ? stock::text ( "left" ) : made == "r" ? stock::text ( "right" ) : made );

	}

	stock::sort_stable ( out, [ ] ( const stock::text& a, const stock::text& b ) { return a < b; } );

	return out;

}

bool animation::faces_alike ( const stock::text& a, const stock::text& b ) {

	stock::list < stock::text > left = faces_words ( a );
	stock::list < stock::text > right = faces_words ( b );
	bool same = !left.empty ( ) && left.count ( ) == right.count ( ) && left.find ( stock::text ( "target" ) ) < 0;

	for ( int32_t w = 0; same && w < left.count ( ); w++ )
		same = left [ w ] == right [ w ];

	return same;

}

bool animation::faces_opens_jaw ( const stock::text& name ) {

	stock::list < stock::text > words = faces_words ( name );

	return words.count ( ) == 2 && words.find ( stock::text ( "open" ) ) >= 0 && ( words.find ( stock::text ( "jaw" ) ) >= 0 || words.find ( stock::text ( "mouth" ) ) >= 0 );

}

bool animation::faces_is_jaw ( const stock::text& name ) {

	stock::list < stock::text > words = faces_words ( name );

	return words.count ( ) == 1 && ( words [ 0 ] == "jaw" || words [ 0 ] == "chin" );

}

bool animation::faces_bind_control ( face_control& of, const skeleton& bones, const char* whose, stock::text& why ) {

	bool weight = of.channel == face_channel::WEIGHT;

	of.at = weight ? skeletons_morph_find ( bones, machines_key ( of.name.get ( ) ) ) : skeletons_find ( bones, of.name.get ( ) );

	if ( of.at < 0 )
		why = stock::writer ( ).add ( "the face table names " ).add ( of.name ).add ( weight ? ", a morph target " : ", a joint " ).add ( whose ).add ( " does not have" ).take ( );

	return of.at >= 0;

}

bool animation::faces_plan ( const face_map& map, const skeleton& from, const skeleton& to, face_plan& out, stock::text& why ) {

	pose rest;

	out = face_plan ( );
	out.from = &from;
	out.to = &to;
	out.map = map;
	skeletons_rest ( from, rest );
	skeletons_places ( from, rest, out.from_rest );
	skeletons_rest ( to, rest );
	skeletons_places ( to, rest, out.to_rest );

	for ( face_row& row : out.map.rows ) {

		if ( !faces_bind_control ( row.to, to, "this model", why ) )
			return false;

		for ( face_source& one : row.from )
			if ( !faces_bind_control ( one.of, from, "the model it reads", why ) )
				return false;

		if ( row.to.channel != face_channel::WEIGHT && !out.joints.has ( row.to.at ) )
			out.joints.push ( row.to.at );

	}

	return true;

}

stock::transform animation::faces_above ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint ) {

	int32_t parent = bones.joints [ joint ].parent;

	return parent >= 0 ? places [ parent ] : stock::transform ( );

}

stock::vector3 animation::faces_turned ( const skeleton& bones, const stock::transform& above, int32_t joint, stock::quaternion local ) {

	stock::quaternion turn = stock::normalize ( above.rotation * local * stock::conjugate ( bones.joints [ joint ].rest.rotation ) * stock::conjugate ( above.rotation ) );
	stock::vector3 axis;
	float angle = 0.0f;

	if ( turn.w < 0.0f )
		turn = { -turn.x, -turn.y, -turn.z, -turn.w };

	stock::to_axis_angle ( turn, axis, angle );

	return axis * ( angle * 180.0f / stock::pi_float );

}

stock::vector3 animation::faces_moved ( const skeleton& bones, const stock::transform& above, int32_t joint, stock::vector3 local ) {

	return stock::rotate ( above.rotation, ( local - bones.joints [ joint ].rest.position ) * above.scale );

}

float animation::faces_part ( const stock::vector3& of, int32_t axis ) {

	return axis == 0 ? of.x : axis == 1 ? of.y : of.z;

}

float animation::faces_value ( const face_plan& plan, const pose& from, const face_control& of ) {

	if ( of.channel == face_channel::WEIGHT )
		return from.weights [ of.at ];

	stock::transform above = faces_above ( *plan.from, plan.from_rest, of.at );
	const stock::transform& local = from.locals [ of.at ];

	return faces_part ( faces_turns ( of.channel ) ? faces_turned ( *plan.from, above, of.at, local.rotation ) : faces_moved ( *plan.from, above, of.at, local.position ), faces_axis ( of.channel ) );

}

float animation::faces_mapped ( const face_source& by, float value ) {

	return stock::lerp ( by.least, by.most, stock::clamp ( stock::inverse_lerp ( by.low, by.high, value ), 0.0f, 1.0f ) );

}

void animation::faces_lay ( const face_plan& plan, const pose& from, pose& into ) {

	const skeleton& bones = *plan.to;
	stock::list < face_joint > joints;

	for ( int32_t joint : plan.joints )
		joints.push ( { .at = joint } );

	for ( const face_row& row : plan.map.rows ) {

		float value = 0.0f;

		for ( const face_source& one : row.from )
			value += faces_mapped ( one, faces_value ( plan, from, one.of ) );

		if ( row.to.channel == face_channel::WEIGHT ) {

			for ( int32_t m = 0; m < bones.morphs.count ( ); m++ )
				if ( bones.morphs [ m ].key == bones.morphs [ row.to.at ].key )
					into.weights [ m ] = value;

			continue;

		}

		face_joint& one = joints [ plan.joints.find ( row.to.at ) ];
		stock::vector3& part = faces_turns ( row.to.channel ) ? one.turn : one.move;
		int32_t axis = faces_axis ( row.to.channel );

		( axis == 0 ? part.x : axis == 1 ? part.y : part.z ) = value;

	}

	for ( const face_joint& one : joints ) {

		const stock::transform& rest = bones.joints [ one.at ].rest;
		stock::transform above = faces_above ( bones, plan.to_rest, one.at );
		stock::vector3 moved = stock::rotate ( stock::conjugate ( above.rotation ), one.move );
		float angle = stock::length ( one.turn );
		stock::quaternion turn = angle > 0.0f ? stock::axis_angle ( one.turn / angle, angle * stock::pi_float / 180.0f ) : stock::quaternion ( );

		moved.x = above.scale.x != 0.0f ? moved.x / above.scale.x : 0.0f;
		moved.y = above.scale.y != 0.0f ? moved.y / above.scale.y : 0.0f;
		moved.z = above.scale.z != 0.0f ? moved.z / above.scale.z : 0.0f;
		into.locals [ one.at ].position = rest.position + moved;
		into.locals [ one.at ].rotation = stock::normalize ( stock::conjugate ( above.rotation ) * turn * above.rotation * rest.rotation );

	}

}

stock::list < int32_t > animation::faces_joints ( const skeleton& bones, int32_t head ) {

	stock::list < int32_t > out;

	for ( int32_t j = 0; j < bones.joints.count ( ); j++ )
		if ( head < 0 ? bones.joints [ j ].parent >= 0 : j != head && skeletons_above ( bones, head, j ) )
			out.push ( j );

	return out;

}

void animation::faces_reach_add ( face_reach& into, float value ) {

	into.low = stock::min ( into.low, value );
	into.high = stock::max ( into.high, value );

}

void animation::faces_reach_weights ( const skeleton& bones, const models::model_channel& channel, stock::list < face_reach >& weights ) {

	int32_t parts = models::model_channel_parts ( channel );
	int32_t stride = channel.blend == MODEL_CUBIC ? parts * 3 : parts;
	int32_t middle = channel.blend == MODEL_CUBIC ? parts : 0;
	int32_t first = bones.joints [ channel.node ].weight_first;

	if ( first < 0 )
		return;

	for ( int32_t k = 0; ( k + 1 ) * stride <= channel.values.count ( ); k++ )
		for ( int32_t p = 0; p < parts && first + p < weights.count ( ); p++ )
			faces_reach_add ( weights [ first + p ], channel.values [ k * stride + middle + p ] );

}

void animation::faces_reach_joint ( const skeleton& bones, const stock::transform& above, const models::model_channel& channel, face_reach* joint ) {

	int32_t parts = models::model_channel_parts ( channel );
	int32_t stride = channel.blend == MODEL_CUBIC ? parts * 3 : parts;
	int32_t middle = channel.blend == MODEL_CUBIC ? parts : 0;
	bool turns = channel.path == MODEL_TURN;
	int32_t base = turns ? 0 : 3;

	for ( int32_t k = 0; ( k + 1 ) * stride <= channel.values.count ( ); k++ ) {

		const float* at = channel.values.data ( ) + k * stride + middle;
		stock::vector3 value = turns ? faces_turned ( bones, above, channel.node, stock::normalize ( stock::quaternion { at [ 0 ], at [ 1 ], at [ 2 ], at [ 3 ] } ) ) : faces_moved ( bones, above, channel.node, { at [ 0 ], at [ 1 ], at [ 2 ] } );

		for ( int32_t axis = 0; axis < 3; axis++ )
			faces_reach_add ( joint [ base + axis ], faces_part ( value, axis ) );

	}

}

void animation::faces_reaches ( const skeleton& bones, int32_t head, const stock::list < models::model_clip >& clips, stock::list < face_reach >& out ) {

	const int32_t channels = static_cast < int32_t > ( face_channel::COUNT ) - 1;
	stock::list < int32_t > joints = faces_joints ( bones, head );
	stock::list < stock::transform > places;
	stock::list < face_reach > weights;
	stock::list < face_reach > parts;
	pose rest;

	out.clear ( );
	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, places );

	for ( int32_t m = 0; m < bones.morphs.count ( ); m++ ) {

		const skeleton_morph& morph = bones.morphs [ m ];

		weights.push ( { .of = { .name = morph.name, .channel = face_channel::WEIGHT, .at = m }, .low = morph.rest, .high = morph.rest } );

	}

	for ( int32_t joint : joints )
		for ( int32_t c = 0; c < channels; c++ )
			parts.push ( { .of = { .name = bones.joints [ joint ].name, .channel = static_cast < face_channel > ( c + 1 ), .at = joint } } );

	for ( const models::model_clip& clip : clips ) {

		for ( const models::model_channel& channel : clip.channels ) {

			if ( channel.node < 0 || channel.node >= bones.joints.count ( ) )
				continue;

			if ( channel.path == MODEL_WEIGHTS ) {

				faces_reach_weights ( bones, channel, weights );

				continue;

			}

			int32_t held = joints.find ( channel.node );

			if ( held >= 0 && ( channel.path == MODEL_TURN || channel.path == MODEL_MOVE ) )
				faces_reach_joint ( bones, faces_above ( bones, places, channel.node ), channel, parts.data ( ) + held * channels );

		}

	}

	for ( const face_reach& one : weights )
		if ( one.high - one.low > FACES_WEIGHT_MOVES && skeletons_morph_find ( bones, bones.morphs [ one.of.at ].key ) == one.of.at )
			out.push ( one );

	for ( const face_reach& one : parts )
		if ( one.high - one.low > ( faces_turns ( one.of.channel ) ? FACES_TURN_MOVES : FACES_MOVE_MOVES ) )
			out.push ( one );

}

void animation::faces_fill_row ( const face_control& to, const face_reach& from, float low, float high, float least, float most, face_map& out ) {

	if ( out.rows.count ( ) >= FACES_ROWS_MOST || faces_row_find ( out, to ) >= 0 )
		return;

	face_row row;

	row.to = to;
	row.from.push ( { .of = from.of, .low = low, .high = high, .least = least, .most = most } );
	out.rows.push ( stock::move ( row ) );

}

void animation::faces_fill ( const stock::list < face_reach >& from, const skeleton& to, int32_t head, face_map& out ) {

	out.rows.clear ( );

	for ( const skeleton_morph& morph : to.morphs ) {

		face_control control = { .name = morph.name };

		for ( const face_reach& one : from )
			if ( one.of.channel == face_channel::WEIGHT && faces_alike ( one.of.name, morph.name ) )
				faces_fill_row ( control, one, 0.0f, 1.0f, 0.0f, 1.0f, out );

		for ( const face_reach& one : from )
			if ( one.of.channel == face_channel::TURN_X && faces_opens_jaw ( morph.name ) && faces_is_jaw ( one.of.name ) )
				faces_fill_row ( control, one, 0.0f, stock::abs ( one.high ) >= stock::abs ( one.low ) ? one.high : one.low, 0.0f, 1.0f, out );

	}

	for ( int32_t joint : faces_joints ( to, head ) ) {

		const stock::text& name = to.joints [ joint ].name;

		for ( const face_reach& one : from ) {

			float reach = faces_turns ( one.of.channel ) ? FACES_TURN_REACH : FACES_MOVE_REACH;

			if ( one.of.channel != face_channel::WEIGHT && faces_alike ( one.of.name, name ) )
				faces_fill_row ( { .name = name, .channel = one.of.channel }, one, -reach, reach, -reach, reach, out );

		}

		for ( const face_reach& one : from )
			if ( one.of.channel == face_channel::WEIGHT && faces_is_jaw ( name ) && faces_opens_jaw ( one.of.name ) )
				faces_fill_row ( { .name = name, .channel = face_channel::TURN_X }, one, 0.0f, 1.0f, 0.0f, FACES_JAW_OPEN, out );

	}

}