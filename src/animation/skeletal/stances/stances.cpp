#include "animation/skeletal/stances/stances.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/poses/poses.h"
#include "content/packs/mounting/mounting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* animation::stances_way_name ( stance_way way ) {

	return way == stance_way::HOLD ? "hold" : "add";

}

bool animation::stances_way_find ( const char* name, stance_way& out ) {

	if ( !stock::equal ( name, "add" ) && !stock::equal ( name, "hold" ) )
		return false;

	out = stock::equal ( name, "hold" ) ? stance_way::HOLD : stance_way::ADD;

	return true;

}

bool animation::stances_read ( const char* letters, int32_t size, stance_set& out, stock::text& why ) {

	stock::json_document json;

	out = stance_set ( );

	if ( size > STANCES_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > STANCES_FILE_MOST ? "a stances file is at most 4 MB" : "the stances file is not JSON" );

		return false;

	}

	int32_t all = stock::json_member ( json, 0, "stances" );

	for ( int32_t s = 0; stock::json_item ( json, all, s ) >= 0; s++ )
		if ( !stances_read_one ( json, stock::json_item ( json, all, s ), out, why ) )
			return false;

	return true;

}

bool animation::stances_read_one ( const stock::json_document& json, int32_t node, stance_set& into, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* way = stock::json_text_of ( json, stock::json_member ( json, node, "way" ) );
	int32_t joints = stock::json_member ( json, node, "joints" );
	int32_t morphs = stock::json_member ( json, node, "morphs" );
	stance made;

	if ( !stances_name_fine ( into, name, why ) )
		return false;

	made.name = stock::text ( name );
	made.key = machines_key ( name );

	if ( way && !stances_way_find ( way, made.way ) ) {

		why = stock::writer ( ).add ( "stance " ).add ( made.name ).add ( " goes neither the way add nor hold" ).take ( );

		return false;

	}

	for ( int32_t j = 0; stock::json_item ( json, joints, j ) >= 0; j++ ) {

		if ( stances_read_joint ( json, stock::json_item ( json, joints, j ), made ) )
			continue;

		why = stock::writer ( ).add ( "joint " ).natural ( j + 1 ).add ( " of stance " ).add ( made.name ).add ( " needs a name of its own and finite numbers" ).take ( );

		return false;

	}

	for ( int32_t m = 0; stock::json_item ( json, morphs, m ) >= 0; m++ ) {

		if ( stances_read_morph ( json, stock::json_item ( json, morphs, m ), made ) )
			continue;

		why = stock::writer ( ).add ( "morph target " ).natural ( m + 1 ).add ( " of stance " ).add ( made.name ).add ( " needs a name of its own and a finite weight" ).take ( );

		return false;

	}

	into.stances.push ( stock::move ( made ) );

	return true;

}

bool animation::stances_read_joint ( const stock::json_document& json, int32_t node, stance& into ) {

	const char* joint = stock::json_text_of ( json, stock::json_member ( json, node, "joint" ) );
	float move [ 3 ] = { 0.0f, 0.0f, 0.0f };
	float turn [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
	stance_joint made;

	if ( !joint || !joint [ 0 ] || stances_joint_find ( into, joint ) >= 0 || into.joints.count ( ) >= SKELETONS_JOINTS_MOST )
		return false;

	if ( !stances_numbers ( json, stock::json_member ( json, node, "move" ), 3, move ) || !stances_numbers ( json, stock::json_member ( json, node, "turn" ), 4, turn ) || !stances_numbers ( json, stock::json_member ( json, node, "scale" ), 3, scale ) )
		return false;

	made.joint = stock::text ( joint );
	made.by.position = { move [ 0 ], move [ 1 ], move [ 2 ] };
	made.by.rotation = { turn [ 0 ], turn [ 1 ], turn [ 2 ], turn [ 3 ] };

	if ( stock::abs ( stock::length ( made.by.rotation ) - 1.0f ) > STANCES_UNIT )
		made.by.rotation = stock::normalize ( made.by.rotation );

	made.by.scale = { scale [ 0 ], scale [ 1 ], scale [ 2 ] };
	into.joints.push ( stock::move ( made ) );

	return true;

}

bool animation::stances_read_morph ( const stock::json_document& json, int32_t node, stance& into ) {

	const char* morph = stock::json_text_of ( json, stock::json_member ( json, node, "morph" ) );
	stance_morph made;

	made.weight = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "weight" ), 0.0 ) );

	if ( !morph || !morph [ 0 ] || stances_morph_find ( into, morph ) >= 0 || !stock::is_finite ( made.weight ) )
		return false;

	made.morph = stock::text ( morph );
	into.morphs.push ( stock::move ( made ) );

	return true;

}

bool animation::stances_numbers ( const stock::json_document& json, int32_t node, int32_t count, float* out ) {

	if ( node < 0 )
		return true;

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t item = stock::json_item ( json, node, v );

		if ( stock::json_kind_of ( json, item ) != stock::json_kind::NUMBER )
			return false;

		out [ v ] = static_cast < float > ( stock::json_number_of ( json, item, 0.0 ) );

		if ( !stock::is_finite ( out [ v ] ) )
			return false;

	}

	return stock::json_item ( json, node, count ) < 0;

}

bool animation::stances_name_fine ( const stance_set& in, const char* name, stock::text& why ) {

	const char* fields [ ] = { "stances", "weight", "spare", "keys", "values" };
	stock::text wanted = stock::text ( name ? name : "" );

	for ( const char* field : fields ) {

		if ( wanted == field ) {

			why = stock::writer ( ).add ( "a stance cannot be named " ).add ( wanted ).add ( ", which stances_3d has a field for" ).take ( );

			return false;

		}

	}

	if ( wanted.empty ( ) )
		why = stock::text ( "a stance needs a name" );
	else if ( wanted.find ( "." ) >= 0 )
		why = stock::writer ( ).add ( wanted ).add ( " has a dot, which picks a part of a value" ).take ( );
	else if ( stances_find ( in, name ) >= 0 )
		why = stock::writer ( ).add ( "there is already a stance named " ).add ( wanted ).take ( );
	else if ( in.stances.count ( ) >= STANCES_MOST )
		why = stock::text ( "a stances file holds at most 256 stances" );
	else
		return true;

	return false;

}

void animation::stances_write ( const stance_set& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "stances" );
	stock::json_begin_list ( to );

	for ( const stance& one : from.stances ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "way" );
		stock::json_write_text ( to, stances_way_name ( one.way ) );
		stock::json_key ( to, "joints" );
		stock::json_begin_list ( to );

		for ( const stance_joint& joint : one.joints ) {

			const stock::transform& by = joint.by;
			float move [ 3 ] = { by.position.x, by.position.y, by.position.z };
			float turn [ 4 ] = { by.rotation.x, by.rotation.y, by.rotation.z, by.rotation.w };
			float scale [ 3 ] = { by.scale.x, by.scale.y, by.scale.z };

			stock::json_begin_object ( to );
			stock::json_key ( to, "joint" );
			stock::json_write_text ( to, joint.joint.get ( ) );

			if ( move [ 0 ] != 0.0f || move [ 1 ] != 0.0f || move [ 2 ] != 0.0f )
				stances_write_numbers ( to, "move", move, 3 );

			if ( turn [ 0 ] != 0.0f || turn [ 1 ] != 0.0f || turn [ 2 ] != 0.0f )
				stances_write_numbers ( to, "turn", turn, 4 );

			if ( scale [ 0 ] != 1.0f || scale [ 1 ] != 1.0f || scale [ 2 ] != 1.0f )
				stances_write_numbers ( to, "scale", scale, 3 );

			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_key ( to, "morphs" );
		stock::json_begin_list ( to );

		for ( const stance_morph& morph : one.morphs ) {

			stock::json_begin_object ( to );
			stock::json_key ( to, "morph" );
			stock::json_write_text ( to, morph.morph.get ( ) );
			stock::json_key ( to, "weight" );
			stock::json_write_number ( to, morph.weight );
			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void animation::stances_write_numbers ( stock::json_writer& to, const char* name, const float* values, int32_t count ) {

	stock::json_key ( to, name );
	stock::json_begin_list ( to );

	for ( int32_t v = 0; v < count; v++ )
		stock::json_write_number ( to, values [ v ] );

	stock::json_end ( to );

}

int32_t animation::stances_find ( const stance_set& in, const char* name ) {

	for ( int32_t s = 0; name && s < in.stances.count ( ); s++ )
		if ( in.stances [ s ].name == name )
			return s;

	return -1;

}

int32_t animation::stances_joint_find ( const stance& in, const char* joint ) {

	for ( int32_t j = 0; joint && j < in.joints.count ( ); j++ )
		if ( in.joints [ j ].joint == joint )
			return j;

	return -1;

}

int32_t animation::stances_morph_find ( const stance& in, const char* morph ) {

	for ( int32_t m = 0; morph && m < in.morphs.count ( ); m++ )
		if ( in.morphs [ m ].morph == morph )
			return m;

	return -1;

}

bool animation::stances_still ( const stock::transform& by ) {

	stock::vector3 turned = { by.rotation.x, by.rotation.y, by.rotation.z };
	stock::vector3 grown = by.scale - stock::vector3 { 1.0f, 1.0f, 1.0f };

	return stock::length ( by.position ) < STANCES_SAME && stock::length ( turned ) < STANCES_SAME && stock::length ( grown ) < STANCES_SAME;

}

bool animation::stances_bind ( stance_set& in, const skeleton& bones, stock::text& why ) {

	bool whole = true;

	for ( stance& one : in.stances ) {

		for ( stance_joint& joint : one.joints ) {

			joint.at = skeletons_find ( bones, joint.joint.get ( ) );

			if ( joint.at >= 0 || !whole )
				continue;

			why = stock::writer ( ).add ( "stance " ).add ( one.name ).add ( " names a joint the model does not have: " ).add ( joint.joint ).take ( );
			whole = false;

		}

		for ( stance_morph& morph : one.morphs ) {

			morph.at = skeletons_morph_find ( bones, machines_key ( morph.morph.get ( ) ) );

			if ( morph.at >= 0 || !whole )
				continue;

			why = stock::writer ( ).add ( "stance " ).add ( one.name ).add ( " names a morph target the model does not have: " ).add ( morph.morph ).take ( );
			whole = false;

		}

	}

	return whole;

}

stock::transform animation::stances_added ( const stock::transform& to, const stock::transform& by, float amount ) {

	const stock::vector3 whole = { 1.0f, 1.0f, 1.0f };
	stock::transform made;

	made.position = to.position + by.position * amount;
	made.rotation = stock::normalize ( poses_turn ( stock::quaternion ( ), by.rotation, amount ) * to.rotation );
	made.scale = to.scale * ( whole + ( by.scale - whole ) * amount );

	return made;

}

void animation::stances_lay ( const stance& one, const skeleton& bones, float amount, pose& posed ) {

	bool hold = one.way == stance_way::HOLD;

	if ( !( amount > 0.0f ) )
		return;

	for ( const stance_joint& joint : one.joints ) {

		if ( joint.at < 0 || joint.at >= posed.locals.count ( ) )
			continue;

		stock::transform& local = posed.locals [ joint.at ];

		if ( !hold ) {

			local = stances_added ( local, joint.by, amount );

			continue;

		}

		stock::transform wanted = stances_added ( bones.joints [ joint.at ].rest, joint.by, 1.0f );

		local.position = local.position + ( wanted.position - local.position ) * amount;
		local.rotation = poses_turn ( local.rotation, wanted.rotation, amount );
		local.scale = local.scale + ( wanted.scale - local.scale ) * amount;

	}

	for ( const stance_morph& morph : one.morphs ) {

		if ( morph.at < 0 || morph.at >= posed.weights.count ( ) )
			continue;

		float& weight = posed.weights [ morph.at ];

		weight += ( hold ? bones.morphs [ morph.at ].rest + morph.weight - weight : morph.weight ) * amount;

	}

}

void animation::stances_take ( const skeleton& bones, const pose& from, const pose& rest, const stock::list < stock::text >& joints, stance& out ) {

	stock::list < float > mask;
	pose changed;

	out.joints.clear ( );
	out.morphs.clear ( );
	poses_difference ( from, rest, changed );
	poses_mask ( bones, joints, mask );

	for ( int32_t j = 0; j < changed.locals.count ( ); j++ ) {

		stance_joint made;

		if ( mask [ j ] <= 0.0f || ( out.way == stance_way::ADD && stances_still ( changed.locals [ j ] ) ) )
			continue;

		made.joint = bones.joints [ j ].name;
		made.by = changed.locals [ j ];
		made.at = j;
		out.joints.push ( stock::move ( made ) );

	}

	for ( int32_t m = 0; joints.empty ( ) && m < changed.weights.count ( ); m++ ) {

		stance_morph made;

		if ( out.way == stance_way::ADD && stock::abs ( changed.weights [ m ] ) < STANCES_SAME )
			continue;

		made.morph = bones.morphs [ m ].name;
		made.weight = changed.weights [ m ];
		made.at = m;
		out.morphs.push ( stock::move ( made ) );

	}

}

const animation::shelf_stances* animation::shelf_stances_find ( const shelf_model* model, const char* path ) {

	stock::spin_hold held ( shelf_now.guard );
	shelf& kept = shelf_get ( );

	for ( const shelf_stances* one : kept.stances )
		if ( one->model == model && one->path == path )
			return one;

	if ( kept.stances.count ( ) >= SHELF_STANCES_MOST )
		return nullptr;

	shelf_stances* made = stock::construct < shelf_stances > ( stock::allocate ( sizeof ( shelf_stances ), stock::memory_tag::ASSETS ) );
	stock::list < uint8_t > bytes;

	made->path = stock::text ( path );
	made->full = shelf_full ( path );
	made->model = model;

	if ( content::mounting_load ( made->full, bytes ) != os::file_error::NONE ) {

		made->failed = true;
		made->problem = stock::writer ( ).add ( "cannot read " ).add ( made->full ).take ( );

	} else {

		const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

		made->stamp = machines_stamp ( letters, bytes.count ( ) );
		made->failed = !stances_read ( letters, bytes.count ( ), made->made, made->problem );

		if ( !made->failed && model )
			stances_bind ( made->made, model->bones, made->problem );

	}

	kept.stances.push ( made );

	return made;

}