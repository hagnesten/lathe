#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/machines/machines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool animation::skeletons_make ( const models::model& from, skeleton& out, stock::text& why ) {

	out = skeleton ( );

	if ( from.nodes.count ( ) > SKELETONS_JOINTS_MOST ) {

		why = stock::text ( "the model has more nodes than a skeleton takes" );

		return false;

	}

	for ( const models::model_node& node : from.nodes ) {

		skeleton_joint made;

		made.name = node.name;
		made.parent = node.parent >= 0 && node.parent < from.nodes.count ( ) ? node.parent : -1;
		made.rest = node.rest;
		made.weights = node.weights.count ( );
		made.weight_first = made.weights > 0 ? out.weight_count : -1;
		out.weight_count += made.weights;
		out.joints.push ( stock::move ( made ) );
		skeletons_morphs ( node, out.morphs );

	}

	if ( !skeletons_order ( out, why ) )
		return false;

	stock::list < uint8_t > marked;

	marked.fill ( out.joints.count ( ), 0 );

	for ( const models::model_skin& skin : from.skins )
		for ( int32_t joint : skin.joints )
			if ( joint >= 0 && joint < marked.count ( ) )
				marked [ joint ] = 1;

	for ( int32_t i = 0; i < marked.count ( ); i++ )
		if ( marked [ i ] )
			out.skinned.push ( i );

	for ( int32_t i = 0; out.root < 0 && i < out.skinned.count ( ); i++ ) {

		int32_t parent = out.joints [ out.skinned [ i ] ].parent;

		if ( parent < 0 || !marked [ parent ] )
			out.root = out.skinned [ i ];

	}

	for ( int32_t i = 0; out.root < 0 && i < out.order.count ( ); i++ )
		if ( out.joints [ out.order [ i ] ].parent < 0 )
			out.root = out.order [ i ];

	return true;

}

bool animation::skeletons_order ( skeleton& of, stock::text& why ) {

	stock::list < uint8_t > placed;
	int32_t count = of.joints.count ( );

	of.order.clear ( );
	placed.fill ( count, 0 );

	for ( int32_t round = 0; of.order.count ( ) < count && round <= SKELETONS_DEPTH_MOST; round++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t parent = of.joints [ i ].parent;

			if ( placed [ i ] || ( parent >= 0 && !placed [ parent ] ) )
				continue;

			placed [ i ] = 1;
			of.order.push ( i );

		}

	}

	if ( of.order.count ( ) == count )
		return true;

	why = stock::text ( "the skeleton's joints nest more than 64 deep or loop" );

	return false;

}

void animation::skeletons_morphs ( const models::model_node& node, stock::list < skeleton_morph >& out ) {

	for ( int32_t w = 0; w < node.weights.count ( ); w++ ) {

		skeleton_morph made;
		bool named = w < node.morph_names.count ( ) && !node.morph_names [ w ].empty ( );

		made.name = named ? node.morph_names [ w ] : stock::writer ( ).add ( "Target " ).number ( w + 1 ).take ( );
		made.key = machines_key ( made.name.get ( ) );
		made.rest = node.weights [ w ];
		out.push ( stock::move ( made ) );

	}

}

int32_t animation::skeletons_morph_find ( const skeleton& of, uint32_t key ) {

	for ( int32_t i = 0; i < of.morphs.count ( ); i++ )
		if ( of.morphs [ i ].key == key )
			return i;

	return -1;

}

int32_t animation::skeletons_find ( const skeleton& of, const char* name ) {

	for ( int32_t i = 0; name && i < of.joints.count ( ); i++ )
		if ( of.joints [ i ].name == name )
			return i;

	return -1;

}

void animation::skeletons_rest ( const skeleton& of, pose& out ) {

	out.locals.clear ( );
	out.weights.clear ( );

	for ( const skeleton_joint& joint : of.joints )
		out.locals.push ( joint.rest );

	out.weights.fill ( of.weight_count, 0.0f );

	for ( int32_t i = 0; i < of.morphs.count ( ); i++ )
		out.weights [ i ] = of.morphs [ i ].rest;

}

bool animation::skeletons_fits ( const skeleton& of, const pose& at ) {

	return at.locals.count ( ) == of.joints.count ( ) && at.weights.count ( ) == of.weight_count;

}

void animation::skeletons_worlds ( const skeleton& of, const pose& at, stock::list < stock::matrix4 >& out ) {

	out.clear ( );

	if ( at.locals.count ( ) != of.joints.count ( ) )
		return;

	out.resize ( of.joints.count ( ) );

	for ( int32_t joint : of.order ) {

		stock::matrix4 local = stock::transform_matrix ( at.locals [ joint ] );
		int32_t parent = of.joints [ joint ].parent;

		out [ joint ] = parent >= 0 ? out [ parent ] * local : local;

	}

}

void animation::skeletons_places ( const skeleton& of, const pose& at, stock::list < stock::transform >& out ) {

	out.clear ( );

	if ( at.locals.count ( ) != of.joints.count ( ) )
		return;

	out.resize ( of.joints.count ( ) );

	for ( int32_t joint : of.order ) {

		int32_t parent = of.joints [ joint ].parent;

		out [ joint ] = parent >= 0 ? stock::transform_combine ( out [ parent ], at.locals [ joint ] ) : at.locals [ joint ];

	}

}

int32_t animation::skeletons_depth ( const skeleton& of, int32_t joint ) {

	int32_t depth = 0;

	while ( joint >= 0 && joint < of.joints.count ( ) && depth <= SKELETONS_DEPTH_MOST ) {

		joint = of.joints [ joint ].parent;
		depth++;

	}

	return depth;

}

bool animation::skeletons_above ( const skeleton& of, int32_t upper, int32_t lower ) {

	for ( int32_t step = 0; lower >= 0 && lower < of.joints.count ( ) && step <= SKELETONS_DEPTH_MOST; step++ ) {

		if ( lower == upper )
			return true;

		lower = of.joints [ lower ].parent;

	}

	return false;

}

void animation::skeletons_pose_write ( const pose& from, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.resize ( from.locals.count ( ) * SKELETONS_TRANSFORM_BYTES + from.weights.count ( ) * 4 );
	skeletons_pose_write ( from, out.data ( ) );

}

void animation::skeletons_pose_write ( const pose& from, uint8_t* out ) {

	int64_t locals = static_cast < int64_t > ( from.locals.count ( ) ) * SKELETONS_TRANSFORM_BYTES;

	stock::bytes_copy ( out, from.locals.data ( ), locals );
	stock::bytes_copy ( out + locals, from.weights.data ( ), static_cast < int64_t > ( from.weights.count ( ) ) * 4 );

}

bool animation::skeletons_pose_read ( const uint8_t* bytes, int32_t size, int32_t joints, int32_t weights, pose& out ) {

	if ( joints < 0 || weights < 0 || size != joints * SKELETONS_TRANSFORM_BYTES + weights * 4 || ( size > 0 && !bytes ) )
		return false;

	out.locals.resize ( joints );
	out.weights.resize ( weights );
	stock::bytes_copy ( out.locals.data ( ), bytes, static_cast < int64_t > ( joints ) * SKELETONS_TRANSFORM_BYTES );
	stock::bytes_copy ( out.weights.data ( ), bytes + joints * SKELETONS_TRANSFORM_BYTES, static_cast < int64_t > ( weights ) * 4 );

	return true;

}

uint64_t animation::skeletons_pose_hash ( const pose& of ) {

	stock::list < uint8_t > bytes;
	uint64_t hash = 14695981039346656037ull;

	skeletons_pose_write ( of, bytes );

	for ( uint8_t one : bytes ) {

		hash ^= one;
		hash *= 1099511628211ull;

	}

	return hash;

}