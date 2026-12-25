#include "models/usd/writing/writing.h"
#include "models/embedding/embedding.h"
#include "models/fixtures/fixtures.h"
#include "models/usd/crating/crating.h"
#include "models/usd/lettering/lettering.h"
#include "models/usd/package/package.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

models::usd_file models::usd_file_of ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "usda" ) ? usd_file::LETTERS : stock::equal_folded ( ending.get ( ), "usdc" ) || stock::equal_folded ( ending.get ( ), "usd" ) ? usd_file::CRATE : stock::equal_folded ( ending.get ( ), "usdz" ) ? usd_file::PACKAGE : usd_file::NONE;

}

bool models::usd_save ( const model& from, const stock::text& path, const stock::text& motion, stock::text& why ) {

	stock::text above = stock::path_parent ( path );
	stock::text folder = stock::writer ( ).add ( stock::path_stem ( path ) ).add ( "_textures" ).take ( );
	stock::list < uint8_t > made;
	stock::list < stock::text > names;
	stock::list < stock::list < uint8_t > > files;
	usd_file kind = usd_file_of ( path );

	if ( kind == usd_file::NONE ) {

		why = stock::text ( "a USD model is written to a .usda, .usdc, .usd or .usdz file" );

		return false;

	}

	for ( int32_t i = 2; kind != usd_file::PACKAGE && i < USD_WRITE_FOLDERS_MOST && !os::file_exists ( path ) && os::file_is_folder ( stock::path_join ( above, folder ) ); i++ )
		folder = stock::writer ( ).add ( stock::path_stem ( path ) ).add ( "_textures_" ).number ( i ).take ( );

	if ( !usd_write ( from, kind, folder, motion, made, names, files, why ) )
		return false;

	if ( !names.empty ( ) && !os::file_is_folder ( stock::path_join ( above, folder ) ) && os::folder_create ( stock::path_join ( above, folder ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot make the folder " ).add ( stock::path_join ( above, folder ) ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		stock::text place = stock::path_join ( above, names [ i ] );

		if ( os::file_replace ( place, files [ i ] ) == os::file_error::NONE )
			continue;

		why = stock::writer ( ).add ( "cannot write " ).add ( place ).take ( );

		return false;

	}

	if ( os::file_replace ( path, made ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool models::usd_write ( const model& from, usd_file kind, const stock::text& folder, const stock::text& motion, stock::list < uint8_t >& out, stock::list < stock::text >& names, stock::list < stock::list < uint8_t > >& files, stock::text& why ) {

	usd_writing to;

	out.clear ( );
	names.clear ( );
	files.clear ( );

	if ( !shell_check ( from, why ) )
		return false;

	int32_t clip = motion.empty ( ) ? ( from.clips.empty ( ) ? -1 : 0 ) : model_clip_find ( from, motion );

	if ( clip < 0 && !motion.empty ( ) ) {

		why = stock::writer ( ).add ( "the model has no motion named " ).add ( motion ).take ( );

		return false;

	}

	to.clip = clip < 0 ? nullptr : &from.clips [ clip ];
	to.folder = kind == usd_file::PACKAGE ? stock::text ( "textures" ) : folder;
	shell_plan_make ( from, to.plan );
	usd_write_plan ( to );
	usd_write_head ( to );
	usd_write_nodes ( to );
	usd_write_fixtures ( to );
	usd_write_materials ( to );
	usd_write_rigs ( to );
	usd_write_groups ( to );

	for ( usd_rig& rig : to.rigs )
		usd_write_motion ( to, rig, false );

	for ( int32_t i = 0; motion.empty ( ) && i < from.clips.count ( ); i++ ) {

		if ( i == clip )
			continue;

		to.clip = &from.clips [ i ];

		for ( usd_rig& rig : to.rigs )
			usd_write_motion ( to, rig, true );

	}

	if ( kind == usd_file::LETTERS ) {

		stock::writer page;

		letters_write ( to.layer, page );
		out.add ( reinterpret_cast < const uint8_t* > ( page.get ( ) ), page.size ( ) );

	} else {

		crate_write ( to.layer, out );

	}

	names = stock::move ( to.names );
	files = stock::move ( to.files );

	if ( kind != usd_file::PACKAGE )
		return true;

	names.insert ( 0, stock::text ( "scene.usdc" ) );
	files.insert ( 0, out );
	package_write ( names, files, out );
	names.clear ( );
	files.clear ( );

	return true;

}

stock::text models::usd_named ( const stock::text& name, const char* fallback ) {

	stock::writer out;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char one = name [ i ];
		bool letter = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || one == '_';
		bool digit = one >= '0' && one <= '9';

		if ( i == 0 && digit )
			out.letter ( '_' );

		out.letter ( letter || digit ? one : '_' );

	}

	return out.empty ( ) ? stock::text ( fallback ) : out.take ( );

}

stock::text models::usd_prim ( usd_writing& to, const stock::text& above, const stock::text& name, const char* fallback, const char* type ) {

	stock::text start = usd_named ( name, fallback );
	stock::text made = start;
	usd_value kind;

	for ( int32_t i = 2; usd_spec_at ( to.layer, usd_child ( above, made ) ); i++ )
		made = stock::writer ( ).add ( start ).letter ( '_' ).number ( i ).take ( );

	stock::text path = usd_child ( above, made );

	usd_spec_make ( to.layer, path, usd_form::PRIM );
	to.layer.specs [ *to.layer.places.find ( above ) ].children.push ( made );
	kind.type = usd_type::SPECIFIER;
	kind.numbers.push ( 0.0 );
	usd_put ( to, path, "specifier", kind );

	if ( type [ 0 ] )
		usd_put_word ( to, path, "typeName", stock::text ( type ) );

	if ( !name.empty ( ) && !( name == made ) ) {

		usd_value shown;

		shown.type = usd_type::STRING;
		shown.words.push ( name );
		usd_put ( to, path, "displayName", shown );

	}

	return path;

}

void models::usd_put ( usd_writing& to, const stock::text& path, const char* name, const usd_value& value ) {

	usd_field field;
	usd_held held;

	held.value = value;
	field.name = usd_token ( to.layer, stock::text ( name ) );
	field.held = to.layer.held.count ( );
	to.layer.held.push ( stock::move ( held ) );
	to.layer.specs [ *to.layer.places.find ( path ) ].fields.push ( field );

}

void models::usd_put_number ( usd_writing& to, const stock::text& path, const char* name, double number ) {

	usd_value value;

	value.type = usd_type::DOUBLE;
	value.numbers.push ( number );
	usd_put ( to, path, name, value );

}

void models::usd_put_word ( usd_writing& to, const stock::text& path, const char* name, const stock::text& word ) {

	usd_value value;

	value.type = usd_type::TOKEN;
	value.words.push ( word );
	usd_put ( to, path, name, value );

}

void models::usd_put_items ( usd_writing& to, const stock::text& path, const char* name, const char* const* words, int32_t count ) {

	usd_listing listing;
	usd_field field;
	usd_held held;

	for ( int32_t i = 0; i < count; i++ ) {

		usd_item one;

		one.path = stock::text ( words [ i ] );
		listing.items [ static_cast < int32_t > ( usd_items::FRONT ) ].push ( one );

	}

	held.listing = to.layer.listings.count ( );
	to.layer.listings.push ( stock::move ( listing ) );
	field.name = usd_token ( to.layer, stock::text ( name ) );
	field.held = to.layer.held.count ( );
	to.layer.held.push ( stock::move ( held ) );
	to.layer.specs [ *to.layer.places.find ( path ) ].fields.push ( field );

}

stock::text models::usd_property ( usd_writing& to, const stock::text& prim, const char* type, const char* name, usd_form form ) {

	stock::text path = stock::writer ( ).add ( prim ).letter ( '.' ).add ( name ).take ( );

	if ( usd_spec_at ( to.layer, path ) )
		return path;

	usd_spec_make ( to.layer, path, form );
	to.layer.specs [ *to.layer.places.find ( prim ) ].properties.push ( stock::text ( name ) );

	if ( form == usd_form::ATTRIBUTE )
		usd_put_word ( to, path, "typeName", stock::text ( type ) );

	return path;

}

stock::text models::usd_attribute ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const usd_value& value ) {

	stock::text path = usd_property ( to, prim, type, name, usd_form::ATTRIBUTE );
	usd_value typed = value;

	usd_type_named ( stock::text ( type ), typed.type, typed.array );
	typed.width = usd_shape_of ( typed.type ).width;
	usd_put ( to, path, "default", typed );

	return path;

}

void models::usd_fixed ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const usd_value& value ) {

	usd_value fixed;

	fixed.type = usd_type::VARIABILITY;
	fixed.numbers.push ( 1.0 );
	usd_put ( to, usd_attribute ( to, prim, type, name, value ), "variability", fixed );

}

void models::usd_link ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::list < stock::text >& targets ) {

	bool relation = stock::equal ( type, "rel" );
	stock::text path = usd_property ( to, prim, type, name, relation ? usd_form::RELATION : usd_form::ATTRIBUTE );
	usd_listing listing;
	usd_field field;
	usd_held held;

	listing.whole = true;

	for ( const stock::text& target : targets ) {

		usd_item one;

		one.path = target;
		listing.items [ static_cast < int32_t > ( usd_items::WHOLE ) ].push ( one );

	}

	held.listing = to.layer.listings.count ( );
	to.layer.listings.push ( stock::move ( listing ) );
	field.name = usd_token ( to.layer, stock::text ( relation ? "targetPaths" : "connectionPaths" ) );
	field.held = to.layer.held.count ( );
	to.layer.held.push ( stock::move ( held ) );
	to.layer.specs [ *to.layer.places.find ( path ) ].fields.push ( field );

}

void models::usd_link_one ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::text& target ) {

	stock::list < stock::text > targets;

	targets.push ( target );
	usd_link ( to, prim, type, name, targets );

}

void models::usd_moving ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::list < float >& times, const stock::list < double >& values, int32_t each ) {

	stock::text path = usd_property ( to, prim, type, name, usd_form::ATTRIBUTE );
	usd_held held;
	usd_field field;
	usd_type kind = usd_type::NONE;
	bool array = false;

	usd_type_named ( stock::text ( type ), kind, array );

	int32_t count = usd_still ( values.data ( ), values, each ) ? stock::min ( times.count ( ), 1 ) : times.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		usd_held one;

		one.value.type = kind;
		one.value.array = array;
		one.value.width = usd_shape_of ( kind ).width;
		one.value.numbers.add ( values.data ( ) + i * each, each );
		held.times.push ( usd_time ( times [ i ] ) );
		held.samples.push ( to.layer.held.count ( ) );
		to.layer.held.push ( stock::move ( one ) );

	}

	field.name = usd_token ( to.layer, stock::text ( "timeSamples" ) );
	field.held = to.layer.held.count ( );
	to.layer.held.push ( stock::move ( held ) );
	to.layer.specs [ *to.layer.places.find ( path ) ].fields.push ( field );

}

models::usd_value models::usd_numbers ( const double* numbers, int32_t count ) {

	usd_value made;

	made.numbers.add ( numbers, count );

	return made;

}

models::usd_value models::usd_words ( const char* const* words, int32_t count ) {

	usd_value made;

	for ( int32_t i = 0; i < count; i++ )
		made.words.push ( stock::text ( words [ i ] ) );

	return made;

}

bool models::usd_still ( const double* first, const stock::list < double >& values, int32_t each ) {

	for ( int32_t i = 0; i < values.count ( ); i++ )
		if ( values [ i ] != first [ i % each ] )
			return false;

	return true;

}

double models::usd_time ( float seconds ) {

	return stock::round ( static_cast < double > ( seconds ) * USD_WRITE_RATE * USD_WRITE_PARTS ) / USD_WRITE_PARTS;

}

bool models::usd_rigged ( const usd_writing& to, const shell_group& group ) {

	return group.skin >= 0 || ( group.node >= 0 && !to.plan.from->nodes [ group.node ].weights.empty ( ) );

}

void models::usd_push_matrix ( const stock::matrix4& matrix, stock::list < double >& out ) {

	for ( const stock::vector4& column : matrix.columns ) {

		const double row [ 4 ] = { column.x, column.y, column.z, column.w };

		out.add ( row, 4 );

	}

}

void models::usd_write_plan ( usd_writing& to ) {

	const model& from = *to.plan.from;
	stock::list < uint8_t > hidden;
	stock::list < uint8_t > parents;

	hidden.fill ( from.nodes.count ( ), 0 );
	parents.fill ( from.nodes.count ( ), 0 );
	to.drawn.fill ( from.nodes.count ( ), 0 );
	to.picture_of.fill ( from.images.count ( ), -1 );

	for ( const model_node& node : from.nodes )
		if ( node.parent >= 0 && node.parent < from.nodes.count ( ) )
			parents [ node.parent ] = 1;

	for ( const shell_group& group : to.plan.groups ) {

		int32_t found = -1;

		if ( !usd_rigged ( to, group ) )
			continue;

		for ( int32_t i = 0; i < to.rigs.count ( ); i++ )
			if ( to.rigs [ i ].skin == group.skin )
				found = i;

		if ( found < 0 ) {

			usd_rig made;

			made.skin = group.skin;
			found = to.rigs.count ( );
			to.rigs.push ( stock::move ( made ) );

			if ( group.skin >= 0 )
				to.rigs [ found ].joints = from.skins [ group.skin ].joints;

		}

		if ( group.skin < 0 )
			to.rigs [ found ].joints.push ( group.node );

		if ( group.node >= 0 && !parents [ group.node ] )
			hidden [ group.node ] = 1;

	}

	for ( usd_rig& rig : to.rigs ) {

		usd_rig_joints ( to, rig );
		usd_rig_sizes ( from, rig );

		for ( int32_t node : rig.nodes )
			hidden [ node ] = 1;

	}

	for ( const shell_group& group : to.plan.groups )
		if ( group.node >= 0 && !usd_rigged ( to, group ) )
			to.drawn [ group.node ] = 1;

	for ( const model_camera& camera : from.cameras )
		if ( camera.node >= 0 && camera.node < from.nodes.count ( ) )
			to.drawn [ camera.node ] = 1;

	for ( const model_lamp& lamp : from.lamps )
		if ( lamp.node >= 0 && lamp.node < from.nodes.count ( ) )
			to.drawn [ lamp.node ] = 1;

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		bool wanted = to.drawn [ n ] == 1 || !hidden [ n ];

		for ( int32_t at = n, depth = 0; wanted && at >= 0 && at < from.nodes.count ( ) && depth < MODEL_DEPTH_MOST; at = from.nodes [ at ].parent, depth++ )
			to.drawn [ at ] = 1;

	}

}

void models::usd_write_head ( usd_writing& to ) {

	stock::text top ( "/" );

	usd_spec_make ( to.layer, top, usd_form::LAYER );
	usd_put_word ( to, top, "defaultPrim", stock::text ( "Model" ) );
	usd_put_number ( to, top, "metersPerUnit", 1.0 );
	usd_put_word ( to, top, "upAxis", stock::text ( "Y" ) );

	if ( to.clip ) {

		usd_put_number ( to, top, "startTimeCode", 0.0 );
		usd_put_number ( to, top, "endTimeCode", usd_time ( to.clip->length ) );
		usd_put_number ( to, top, "timeCodesPerSecond", USD_WRITE_RATE );

	}

	to.root = usd_prim ( to, top, stock::text ( "Model" ), "Model", to.rigs.empty ( ) ? "Xform" : "SkelRoot" );

}

void models::usd_times_settle ( stock::list < float >& times ) {

	stock::list < float > kept;

	stock::sort_stable ( times, [ ] ( float a, float b ) { return a < b; } );

	for ( float one : times )
		if ( kept.empty ( ) || one > kept.back ( ) )
			kept.push ( one );

	times = stock::move ( kept );

}

void models::usd_joint_times ( const usd_writing& to, int32_t node, stock::list < float >& out ) {

	for ( int32_t i = 0; to.clip && i < to.clip->channels.count ( ); i++ ) {

		const model_channel& channel = to.clip->channels [ i ];

		if ( channel.node != node || channel.path == MODEL_WEIGHTS )
			continue;

		shell_times ( channel, false, out );

		for ( int32_t k = 1; channel.blend == MODEL_STEP && k < channel.times.count ( ); k++ )
			out.push ( channel.times [ k ] - stock::min ( USD_WRITE_HOLD, ( channel.times [ k ] - channel.times [ k - 1 ] ) * 0.5f ) );

	}

}

void models::usd_node_at ( const usd_writing& to, int32_t node, const float* time, stock::transform& out ) {

	out = to.plan.from->nodes [ node ].rest;

	for ( int32_t i = 0; time && i < to.clip->channels.count ( ); i++ ) {

		const model_channel& channel = to.clip->channels [ i ];
		float row [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		if ( channel.node != node || channel.path == MODEL_WEIGHTS || channel.times.empty ( ) )
			continue;

		model_sample ( channel, *time, row );

		if ( channel.path == MODEL_MOVE )
			out.position = { row [ 0 ], row [ 1 ], row [ 2 ] };
		else if ( channel.path == MODEL_TURN )
			out.rotation = stock::normalize ( stock::quaternion { row [ 0 ], row [ 1 ], row [ 2 ], row [ 3 ] } );
		else
			out.scale = { row [ 0 ], row [ 1 ], row [ 2 ] };

	}

}

void models::usd_write_steps ( usd_writing& to, const stock::text& prim, int32_t node, const stock::transform& rest ) {

	const char* const order [ 3 ] = { "xformOp:translate", "xformOp:orient", "xformOp:scale" };
	const char* const types [ 3 ] = { "double3", "quatf", "float3" };
	const int32_t widths [ 3 ] = { 3, 4, 3 };
	const double still [ 3 ] [ 4 ] = { { rest.position.x, rest.position.y, rest.position.z, 0.0 }, { rest.rotation.x, rest.rotation.y, rest.rotation.z, rest.rotation.w }, { rest.scale.x, rest.scale.y, rest.scale.z, 0.0 } };
	stock::list < float > times;
	stock::list < double > values [ 3 ];

	if ( node >= 0 )
		usd_joint_times ( to, node, times );

	usd_times_settle ( times );

	for ( float time : times ) {

		stock::transform at;

		usd_node_at ( to, node, &time, at );

		const double row [ 3 ] [ 4 ] = { { at.position.x, at.position.y, at.position.z, 0.0 }, { at.rotation.x, at.rotation.y, at.rotation.z, at.rotation.w }, { at.scale.x, at.scale.y, at.scale.z, 0.0 } };

		for ( int32_t k = 0; k < 3; k++ )
			values [ k ].add ( row [ k ], widths [ k ] );

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		usd_attribute ( to, prim, types [ k ], order [ k ], usd_numbers ( still [ k ], widths [ k ] ) );

		if ( !usd_still ( still [ k ], values [ k ], widths [ k ] ) )
			usd_moving ( to, prim, types [ k ], order [ k ], times, values [ k ], widths [ k ] );

	}

	usd_fixed ( to, prim, "token[]", "xformOpOrder", usd_words ( order, 3 ) );

}

void models::usd_write_nodes ( usd_writing& to ) {

	const model& from = *to.plan.from;
	stock::list < int32_t > chain;
	stock::list < int32_t > holds;

	to.places.resize ( from.nodes.count ( ) );
	holds.fill ( from.nodes.count ( ), 0 );

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		int32_t parent = from.nodes [ n ].parent;

		if ( to.drawn [ n ] && parent >= 0 && parent < from.nodes.count ( ) )
			holds [ parent ] = 2;

	}

	for ( const shell_group& group : to.plan.groups )
		if ( group.node >= 0 && !usd_rigged ( to, group ) )
			holds [ group.node ]++;

	for ( const model_camera& camera : from.cameras )
		if ( camera.node >= 0 && camera.node < from.nodes.count ( ) )
			holds [ camera.node ] = 2;

	for ( const model_lamp& lamp : from.lamps )
		if ( lamp.node >= 0 && lamp.node < from.nodes.count ( ) )
			holds [ lamp.node ] = 2;

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		chain.clear ( );

		for ( int32_t at = n; to.drawn [ n ] && at >= 0 && at < from.nodes.count ( ) && to.places [ at ].empty ( ) && chain.count ( ) < MODEL_DEPTH_MOST; at = from.nodes [ at ].parent )
			chain.push ( at );

		for ( int32_t i = chain.count ( ) - 1; i >= 0; i-- ) {

			const model_node& node = from.nodes [ chain [ i ] ];
			bool mesh = false;

			for ( const shell_group& group : to.plan.groups )
				mesh = mesh || ( group.node == chain [ i ] && !usd_rigged ( to, group ) && holds [ chain [ i ] ] == 1 );

			to.places [ chain [ i ] ] = usd_prim ( to, node.parent >= 0 && node.parent < from.nodes.count ( ) && !to.places [ node.parent ].empty ( ) ? to.places [ node.parent ] : to.root, node.name, "Node", mesh ? "Mesh" : "Xform" );
			usd_write_steps ( to, to.places [ chain [ i ] ], chain [ i ], node.rest );

		}

	}

}

void models::usd_write_fixtures ( usd_writing& to ) {

	const model& from = *to.plan.from;
	const char* const lights [ 3 ] = { "DistantLight", "SphereLight", "SphereLight" };

	for ( int32_t i = 0; i < from.lamps.count ( ) + from.cameras.count ( ); i++ ) {

		int32_t c = i - from.lamps.count ( );
		int32_t node = c < 0 ? from.lamps [ i ].node : from.cameras [ c ].node;
		bool held = node >= 0 && node < from.nodes.count ( );
		stock::transform place;
		stock::writer name;

		if ( held && !from.nodes [ node ].name.empty ( ) )
			name.add ( from.nodes [ node ].name ).letter ( ' ' );

		name.add ( c < 0 ? "light" : "camera" );
		place.rotation = stock::normalize ( c < 0 ? stock::look_rotation ( from.lamps [ i ].ahead, from.lamps [ i ].up ) : stock::look_rotation ( from.cameras [ c ].ahead, from.cameras [ c ].up ) );

		stock::text made = usd_prim ( to, held ? to.places [ node ] : to.root, name.take ( ), "Fixture", c < 0 ? lights [ static_cast < int32_t > ( from.lamps [ i ].kind ) ] : "Camera" );

		usd_write_steps ( to, made, -1, place );

		if ( c < 0 ) {

			usd_write_lamp ( to, from.lamps [ i ], made );

			continue;

		}

		const model_camera& camera = from.cameras [ c ];
		double slope = stock::tan ( stock::radians ( stock::clamp ( static_cast < double > ( camera.field ), 1.0, 170.0 ) * 0.5 ) );
		const double numbers [ 5 ] = { USD_WRITE_FILM * USD_WRITE_WIDE / USD_WRITE_HIGH, USD_WRITE_FILM, USD_WRITE_FILM * 0.5 / slope, camera.near, camera.far };

		usd_attribute ( to, made, "float", "horizontalAperture", usd_numbers ( numbers, 1 ) );
		usd_attribute ( to, made, "float", "verticalAperture", usd_numbers ( numbers + 1, 1 ) );
		usd_attribute ( to, made, "float", "focalLength", usd_numbers ( numbers + 2, 1 ) );
		usd_attribute ( to, made, "float2", "clippingRange", usd_numbers ( numbers + 3, 2 ) );

	}

}

void models::usd_write_lamp ( usd_writing& to, const model_lamp& lamp, const stock::text& place ) {

	const double pi = static_cast < double > ( stock::pi_float );
	const double color [ 3 ] = { lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ] };
	const double truth = 1.0;
	double amount = lamp.kind == lamp_kind::SUN ? lamp.strength * pi : fixture_lamp_power ( lamp ) * 4.0 * pi;
	double cone = lamp.cone * 0.5;
	double soft = lamp.cone > 0.0f ? 1.0 - stock::clamp ( static_cast < double > ( lamp.inner / lamp.cone ), 0.0, 1.0 ) : 0.0;
	const char* const shaping [ 1 ] = { "ShapingAPI" };

	usd_attribute ( to, place, "color3f", "inputs:color", usd_numbers ( color, 3 ) );
	usd_attribute ( to, place, "float", "inputs:intensity", usd_numbers ( &amount, 1 ) );
	usd_attribute ( to, place, "bool", "inputs:normalize", usd_numbers ( &truth, 1 ) );

	if ( lamp.kind != lamp_kind::SPOT )
		return;

	usd_put_items ( to, place, "apiSchemas", shaping, 1 );
	usd_attribute ( to, place, "float", "inputs:shaping:cone:angle", usd_numbers ( &cone, 1 ) );
	usd_attribute ( to, place, "float", "inputs:shaping:cone:softness", usd_numbers ( &soft, 1 ) );

}

int32_t models::usd_write_picture ( usd_writing& to, int32_t image ) {

	const model& from = *to.plan.from;
	stock::list < uint8_t > bytes;
	bool jpeg = false;

	if ( image < 0 || image >= from.images.count ( ) )
		return -1;

	if ( to.picture_of [ image ] != -1 )
		return stock::max ( to.picture_of [ image ], -1 );

	if ( !embedding_picture ( from.images [ image ], bytes, jpeg ) ) {

		to.picture_of [ image ] = -2;

		return -1;

	}

	stock::text stem = usd_named ( stock::path_stem ( from.images [ image ].name ), "picture" );
	stock::text name;

	for ( int32_t i = 1; name.empty ( ) || to.names.has ( name ); i++ ) {

		stock::writer file;

		file.add ( to.folder ).letter ( '/' ).add ( stem );

		if ( i > 1 )
			file.letter ( '_' ).number ( i );

		name = file.add ( jpeg ? ".jpg" : ".png" ).take ( );

	}

	to.picture_of [ image ] = to.names.count ( );
	to.names.push ( name );
	to.files.push ( stock::move ( bytes ) );

	return to.picture_of [ image ];

}

stock::text models::usd_write_reader ( usd_writing& to, const stock::text& material, int32_t image, const char* name, bool colored, const double* scale, const double* bias ) {

	const char* const spaces [ 2 ] = { "raw", "sRGB" };
	const char* const wraps [ 1 ] = { "repeat" };
	const char* const kinds [ 1 ] = { "UsdUVTexture" };
	const char* const outputs [ 5 ] = { "outputs:rgb", "outputs:r", "outputs:g", "outputs:b", "outputs:a" };
	int32_t picture = usd_write_picture ( to, image );
	usd_value file;

	if ( picture < 0 )
		return stock::text ( );

	stock::text made = usd_prim ( to, material, stock::text ( name ), name, "Shader" );

	file.words.push ( stock::writer ( ).add ( "./" ).add ( to.names [ picture ] ).take ( ) );
	usd_fixed ( to, made, "token", "info:id", usd_words ( kinds, 1 ) );
	usd_attribute ( to, made, "asset", "inputs:file", file );
	usd_attribute ( to, made, "token", "inputs:sourceColorSpace", usd_words ( spaces + ( colored ? 1 : 0 ), 1 ) );
	usd_attribute ( to, made, "token", "inputs:wrapS", usd_words ( wraps, 1 ) );
	usd_attribute ( to, made, "token", "inputs:wrapT", usd_words ( wraps, 1 ) );
	usd_link_one ( to, made, "float2", "inputs:st", usd_child ( material, stock::text ( "Places.outputs:result" ) ) );

	if ( scale )
		usd_attribute ( to, made, "float4", "inputs:scale", usd_numbers ( scale, 4 ) );

	if ( bias )
		usd_attribute ( to, made, "float4", "inputs:bias", usd_numbers ( bias, 4 ) );

	for ( int32_t i = 0; i < 5; i++ )
		usd_property ( to, made, i == 0 ? "float3" : "float", outputs [ i ], usd_form::ATTRIBUTE );

	return made;

}

void models::usd_write_materials ( usd_writing& to ) {

	const model& from = *to.plan.from;
	const char* const kinds [ 2 ] = { "UsdPreviewSurface", "UsdPrimvarReader_float2" };
	const char* const places [ 1 ] = { "st" };
	stock::text shelf;

	if ( to.plan.looks.empty ( ) )
		return;

	shelf = usd_prim ( to, to.root, stock::text ( "Looks" ), "Looks", "Scope" );

	for ( int32_t look : to.plan.looks ) {

		const model_part& part = from.parts [ look ];
		stock::text made = usd_prim ( to, shelf, part.material, "Material", "Material" );
		stock::text surface = usd_prim ( to, made, stock::text ( "Surface" ), "Surface", "Shader" );
		const double color [ 4 ] = { part.color [ 0 ], part.color [ 1 ], part.color [ 2 ], 1.0 };
		const double glow [ 4 ] = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ], 1.0 };
		const double bumps [ 4 ] = { 2.0 * part.bump_scale, 2.0 * part.bump_scale, 2.0, 1.0 };
		const double flat [ 4 ] = { -1.0 * part.bump_scale, -1.0 * part.bump_scale, -1.0, 0.0 };
		const double finish [ 4 ] = { 1.0, part.rough, part.metal, 1.0 };
		const double shade [ 4 ] = { part.shade_strength, 1.0, 1.0, 1.0 };
		const double lit [ 4 ] = { 1.0 - part.shade_strength, 0.0, 0.0, 0.0 };
		const double clear = part.color [ 3 ];
		const double cutout = part.cutout;
		const double rough = part.rough;
		const double metal = part.metal;
		stock::text reader;

		to.materials.push ( made );
		usd_link_one ( to, made, "token", "outputs:surface", stock::writer ( ).add ( surface ).add ( ".outputs:surface" ).take ( ) );
		usd_fixed ( to, surface, "token", "info:id", usd_words ( kinds, 1 ) );

		if ( part.image >= 0 || part.bumps >= 0 || part.finish >= 0 || part.glow_image >= 0 || part.shade_image >= 0 ) {

			stock::text place = usd_prim ( to, made, stock::text ( "Places" ), "Places", "Shader" );

			usd_fixed ( to, place, "token", "info:id", usd_words ( kinds + 1, 1 ) );
			usd_attribute ( to, place, "string", "inputs:varname", usd_words ( places, 1 ) );
			usd_property ( to, place, "float2", "outputs:result", usd_form::ATTRIBUTE );

		}

		reader = usd_write_reader ( to, made, part.image, "Color", true, color, nullptr );

		if ( reader.empty ( ) )
			usd_attribute ( to, surface, "color3f", "inputs:diffuseColor", usd_numbers ( color, 3 ) );
		else
			usd_link_one ( to, surface, "color3f", "inputs:diffuseColor", stock::writer ( ).add ( reader ).add ( ".outputs:rgb" ).take ( ) );

		if ( !reader.empty ( ) && part.cutout > 0.0f )
			usd_link_one ( to, surface, "float", "inputs:opacity", stock::writer ( ).add ( reader ).add ( ".outputs:a" ).take ( ) );
		else
			usd_attribute ( to, surface, "float", "inputs:opacity", usd_numbers ( &clear, 1 ) );

		if ( part.cutout > 0.0f )
			usd_attribute ( to, surface, "float", "inputs:opacityThreshold", usd_numbers ( &cutout, 1 ) );

		reader = usd_write_reader ( to, made, part.glow_image, "Glow", true, glow, nullptr );

		if ( reader.empty ( ) )
			usd_attribute ( to, surface, "color3f", "inputs:emissiveColor", usd_numbers ( glow, 3 ) );
		else
			usd_link_one ( to, surface, "color3f", "inputs:emissiveColor", stock::writer ( ).add ( reader ).add ( ".outputs:rgb" ).take ( ) );

		reader = usd_write_reader ( to, made, part.finish, "Finish", false, finish, nullptr );

		if ( reader.empty ( ) ) {

			usd_attribute ( to, surface, "float", "inputs:roughness", usd_numbers ( &rough, 1 ) );
			usd_attribute ( to, surface, "float", "inputs:metallic", usd_numbers ( &metal, 1 ) );

		} else {

			usd_link_one ( to, surface, "float", "inputs:roughness", stock::writer ( ).add ( reader ).add ( ".outputs:g" ).take ( ) );
			usd_link_one ( to, surface, "float", "inputs:metallic", stock::writer ( ).add ( reader ).add ( ".outputs:b" ).take ( ) );

		}

		reader = usd_write_reader ( to, made, part.bumps, "Bumps", false, bumps, flat );

		if ( !reader.empty ( ) )
			usd_link_one ( to, surface, "normal3f", "inputs:normal", stock::writer ( ).add ( reader ).add ( ".outputs:rgb" ).take ( ) );

		reader = usd_write_reader ( to, made, part.shade_image, "Shade", false, shade, lit );

		if ( !reader.empty ( ) )
			usd_link_one ( to, surface, "float", "inputs:occlusion", stock::writer ( ).add ( reader ).add ( ".outputs:r" ).take ( ) );

		usd_property ( to, surface, "token", "outputs:surface", usd_form::ATTRIBUTE );

	}

}

void models::usd_rig_joints ( usd_writing& to, usd_rig& rig ) {

	const model& from = *to.plan.from;
	stock::list < int32_t > chain;

	rig.slot_of.fill ( from.nodes.count ( ), -1 );

	for ( int32_t joint : rig.joints ) {

		chain.clear ( );

		for ( int32_t at = joint; at >= 0 && at < from.nodes.count ( ) && rig.slot_of [ at ] < 0 && chain.count ( ) < MODEL_DEPTH_MOST; at = from.nodes [ at ].parent )
			chain.push ( at );

		for ( int32_t i = chain.count ( ) - 1; i >= 0; i-- ) {

			int32_t parent = from.nodes [ chain [ i ] ].parent;
			stock::text start = usd_named ( from.nodes [ chain [ i ] ].name, "joint" );
			stock::text name;

			if ( rig.slot_of [ chain [ i ] ] >= 0 )
				continue;

			if ( parent >= 0 && parent < from.nodes.count ( ) && rig.slot_of [ parent ] >= 0 )
				start = stock::writer ( ).add ( rig.names [ rig.slot_of [ parent ] ] ).letter ( '/' ).add ( start ).take ( );

			name = start;

			for ( int32_t k = 2; rig.names.has ( name ); k++ )
				name = stock::writer ( ).add ( start ).letter ( '_' ).number ( k ).take ( );

			rig.slot_of [ chain [ i ] ] = rig.nodes.count ( );
			rig.nodes.push ( chain [ i ] );
			rig.names.push ( name );

		}

	}

}

void models::usd_rig_sizes ( const model& from, usd_rig& rig ) {

	stock::list < uint8_t > parents;

	parents.fill ( from.nodes.count ( ), 0 );

	for ( int32_t node : rig.nodes )
		if ( from.nodes [ node ].parent >= 0 && from.nodes [ node ].parent < parents.count ( ) )
			parents [ from.nodes [ node ].parent ] = 1;

	for ( int32_t node : rig.nodes ) {

		int32_t parent = from.nodes [ node ].parent;
		int32_t slot = parent >= 0 && parent < rig.slot_of.count ( ) ? rig.slot_of [ parent ] : -1;
		stock::vector3 size = from.nodes [ node ].rest.scale;
		float above = slot >= 0 ? rig.sizes [ slot ].x : 1.0f;
		bool even = stock::abs ( size.y - size.x ) <= size.x * USD_WRITE_EVEN && stock::abs ( size.z - size.x ) <= size.x * USD_WRITE_EVEN;

		if ( size.x > 0.0f && size.y > 0.0f && size.z > 0.0f && ( even || !parents [ node ] ) )
			rig.sizes.push ( ( even ? stock::vector3 { size.x, size.x, size.x } : size ) * above );
		else
			rig.sizes.push ( { above, above, above } );

	}

}

void models::usd_write_rigs ( usd_writing& to ) {

	const model& from = *to.plan.from;

	for ( usd_rig& rig : to.rigs ) {

		stock::list < stock::matrix4 > binds;
		usd_value names;
		usd_value held;
		usd_value rests;

		rig.place = usd_prim ( to, to.root, stock::text ( "Skeleton" ), "Skeleton", "Skeleton" );

		for ( int32_t node : rig.nodes )
			binds.push ( to.plan.worlds [ node ] );

		for ( int32_t j = 0; rig.skin >= 0 && j < from.skins [ rig.skin ].joints.count ( ); j++ ) {

			const model_skin& skin = from.skins [ rig.skin ];
			int32_t node = skin.joints [ j ];
			stock::matrix4 bind;

			if ( node >= 0 && node < from.nodes.count ( ) && rig.slot_of [ node ] >= 0 && j < skin.inverse_binds.count ( ) && stock::invert ( skin.inverse_binds [ j ], bind ) )
				binds [ rig.slot_of [ node ] ] = bind;

		}

		names.words = rig.names;

		for ( int32_t i = 0; i < rig.nodes.count ( ); i++ ) {

			stock::transform rest;

			for ( int32_t k = 0; k < 3; k++ )
				binds [ i ].columns [ k ] = binds [ i ].columns [ k ] * ( 1.0f / ( &rig.sizes [ i ].x ) [ k ] );

			usd_joint_at ( to, rig, i, nullptr, rest );
			usd_push_matrix ( binds [ i ], held.numbers );
			usd_push_matrix ( stock::transform_matrix ( rest ), rests.numbers );

		}

		usd_fixed ( to, rig.place, "token[]", "joints", names );
		usd_fixed ( to, rig.place, "matrix4d[]", "bindTransforms", held );
		usd_fixed ( to, rig.place, "matrix4d[]", "restTransforms", rests );

	}

}

void models::usd_joint_at ( const usd_writing& to, const usd_rig& rig, int32_t slot, const float* time, stock::transform& out ) {

	int32_t node = rig.nodes [ slot ];
	int32_t parent = to.plan.from->nodes [ node ].parent;
	int32_t above = parent >= 0 && parent < rig.slot_of.count ( ) ? rig.slot_of [ parent ] : -1;
	float size = above >= 0 ? rig.sizes [ above ].x : 1.0f;

	usd_node_at ( to, node, time, out );
	out.position = out.position * size;
	out.scale = { out.scale.x * size / rig.sizes [ slot ].x, out.scale.y * size / rig.sizes [ slot ].y, out.scale.z * size / rig.sizes [ slot ].z };

}

void models::usd_write_motion ( usd_writing& to, usd_rig& rig, bool spare ) {

	const char* const binding [ 1 ] = { "SkelBindingAPI" };
	const model& from = *to.plan.from;
	stock::list < int32_t > moved;
	stock::list < float > times;
	stock::list < float > weight_times;
	stock::list < double > values [ 3 ];
	stock::list < double > weights;
	stock::text place;
	usd_value names;
	usd_value shapes;
	usd_value rest;

	for ( int32_t i = 0; i < rig.nodes.count ( ); i++ ) {

		int32_t before = times.count ( );

		usd_joint_times ( to, rig.nodes [ i ], times );

		if ( times.count ( ) == before )
			continue;

		moved.push ( i );
		names.words.push ( rig.names [ i ] );

	}

	bool shaped = false;

	for ( int32_t i = 0; to.clip && i < to.clip->channels.count ( ); i++ )
		shaped = shaped || ( to.clip->channels [ i ].path == MODEL_WEIGHTS && rig.shape_nodes.find ( to.clip->channels [ i ].node ) >= 0 );

	if ( moved.empty ( ) && ( spare ? !shaped : rig.shape_names.empty ( ) ) )
		return;

	place = usd_prim ( to, to.root, to.clip && !to.clip->name.empty ( ) ? to.clip->name : stock::text ( "Motion" ), "Motion", "SkelAnimation" );

	if ( !spare ) {

		usd_put_items ( to, rig.place, "apiSchemas", binding, 1 );
		usd_link_one ( to, rig.place, "rel", "skel:animationSource", place );

	}

	usd_times_settle ( times );

	for ( float time : times )
		for ( int32_t slot : moved ) {

			stock::transform at;

			usd_joint_at ( to, rig, slot, &time, at );

			const double row [ 3 ] [ 4 ] = { { at.position.x, at.position.y, at.position.z, 0.0 }, { at.rotation.x, at.rotation.y, at.rotation.z, at.rotation.w }, { at.scale.x, at.scale.y, at.scale.z, 0.0 } };

			values [ 0 ].add ( row [ 0 ], 3 );
			values [ 1 ].add ( row [ 1 ], 4 );
			values [ 2 ].add ( row [ 2 ], 3 );

		}

	if ( !moved.empty ( ) ) {

		usd_fixed ( to, place, "token[]", "joints", names );
		usd_moving ( to, place, "float3[]", "translations", times, values [ 0 ], moved.count ( ) * 3 );
		usd_moving ( to, place, "quatf[]", "rotations", times, values [ 1 ], moved.count ( ) * 4 );
		usd_moving ( to, place, "half3[]", "scales", times, values [ 2 ], moved.count ( ) * 3 );

	}

	if ( rig.shape_names.empty ( ) || ( spare && !shaped ) )
		return;

	shapes.words = rig.shape_names;

	for ( int32_t i = 0; i < rig.shape_names.count ( ); i++ )
		rest.numbers.push ( from.nodes [ rig.shape_nodes [ i ] ].weights [ rig.shape_targets [ i ] ] );

	for ( int32_t i = 0; to.clip && i < to.clip->channels.count ( ); i++ ) {

		const model_channel& channel = to.clip->channels [ i ];

		if ( channel.path != MODEL_WEIGHTS || rig.shape_nodes.find ( channel.node ) < 0 )
			continue;

		shell_times ( channel, false, weight_times );

		for ( int32_t k = 1; channel.blend == MODEL_STEP && k < channel.times.count ( ); k++ )
			weight_times.push ( channel.times [ k ] - stock::min ( USD_WRITE_HOLD, ( channel.times [ k ] - channel.times [ k - 1 ] ) * 0.5f ) );

	}

	usd_times_settle ( weight_times );

	if ( weight_times.empty ( ) )
		weight_times.push ( 0.0f );

	for ( float time : weight_times ) {

		int32_t start = weights.count ( );

		weights.add ( rest.numbers.data ( ), rest.numbers.count ( ) );

		for ( int32_t c = 0; to.clip && c < to.clip->channels.count ( ); c++ ) {

			const model_channel& channel = to.clip->channels [ c ];

			stock::list < float > row;

			if ( channel.path != MODEL_WEIGHTS || channel.times.empty ( ) || rig.shape_nodes.find ( channel.node ) < 0 )
				continue;

			row.fill ( model_channel_parts ( channel ), 0.0f );
			model_sample ( channel, time, row.data ( ) );

			for ( int32_t i = 0; i < rig.shape_names.count ( ); i++ )
				if ( rig.shape_nodes [ i ] == channel.node && rig.shape_targets [ i ] < row.count ( ) )
					weights [ start + i ] = row [ rig.shape_targets [ i ] ];

		}

	}

	usd_fixed ( to, place, "token[]", "blendShapes", shapes );
	usd_attribute ( to, place, "float[]", "blendShapeWeights", rest );

	usd_moving ( to, place, "float[]", "blendShapeWeights", weight_times, weights, rig.shape_names.count ( ) );

}

void models::usd_write_groups ( usd_writing& to ) {

	for ( const shell_group& group : to.plan.groups )
		usd_write_mesh ( to, group );

}

void models::usd_write_mesh ( usd_writing& to, const shell_group& group ) {

	const model& from = *to.plan.from;
	const char* const none [ 1 ] = { "none" };
	const char* const whole [ 1 ] = { "nonOverlapping" };
	const char* const face [ 1 ] = { "face" };
	const char* const family [ 1 ] = { "materialBind" };
	const char* const parts [ 2 ] = { "MaterialBindingAPI", "SkelBindingAPI" };
	bool rigged = usd_rigged ( to, group );
	bool held = group.node >= 0 && !rigged;
	stock::text above = held ? to.places [ group.node ] : to.root;
	stock::text name = group.node >= 0 ? from.nodes [ group.node ].name : stock::text ( "Mesh" );
	stock::text place = above;
	shell_group local = group;
	shell made;

	if ( group.skin >= 0 )
		local.node = -1;

	if ( !held || !( usd_word ( to.layer, *usd_spec_at ( to.layer, above ), "typeName" ) == "Mesh" ) )
		place = usd_prim ( to, above, held ? stock::writer ( ).add ( name ).add ( " mesh" ).take ( ) : name, "Mesh", "Mesh" );

	shell_make ( to.plan, local, made );
	usd_put_items ( to, place, "apiSchemas", parts, rigged ? 2 : 1 );
	usd_fixed ( to, place, "token", "subdivisionScheme", usd_words ( none, 1 ) );
	usd_write_corners ( to, local, made, place );
	usd_link_one ( to, place, "rel", "material:binding", to.materials [ group.looks [ 0 ] ] );

	if ( group.looks.count ( ) > 1 )
		usd_fixed ( to, place, "token", "subsetFamily:materialBind:familyType", usd_words ( whole, 1 ) );

	for ( int32_t i = 0; group.looks.count ( ) > 1 && i < group.looks.count ( ); i++ ) {

		usd_value faces;

		for ( int32_t f = 0; f < made.slots.count ( ); f++ )
			if ( made.slots [ f ] == i )
				faces.numbers.push ( f );

		stock::text subset = usd_prim ( to, place, from.parts [ to.plan.looks [ group.looks [ i ] ] ].material, "Part", "GeomSubset" );

		usd_put_items ( to, subset, "apiSchemas", parts, 1 );
		usd_fixed ( to, subset, "token", "elementType", usd_words ( face, 1 ) );
		usd_fixed ( to, subset, "token", "familyName", usd_words ( family, 1 ) );
		usd_attribute ( to, subset, "int[]", "indices", faces );
		usd_link_one ( to, subset, "rel", "material:binding", to.materials [ group.looks [ i ] ] );

	}

	if ( rigged )
		usd_write_skin ( to, group, made, place );

	if ( rigged && group.node >= 0 && !from.nodes [ group.node ].weights.empty ( ) )
		usd_write_shapes ( to, group, made, place );

}

void models::usd_write_corners ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place ) {

	const model& from = *to.plan.from;
	stock::matrix3 turning = group.node < 0 ? stock::matrix3 ( ) : stock::transpose ( stock::upper ( to.plan.worlds [ group.node ] ) );
	stock::list < int32_t > slot_of;
	usd_value counts;
	usd_value corners;
	usd_value points;
	usd_value normals;
	usd_value places;
	usd_value indices;
	usd_value extent;

	slot_of.fill ( from.vertices.count ( ), -1 );

	for ( int32_t count : made.faces )
		counts.numbers.push ( count );

	extent.numbers.fill ( 6, 0.0 );

	for ( int32_t v : made.used ) {

		slot_of [ v ] = places.numbers.count ( ) / 2;
		places.numbers.push ( from.vertices [ v ].uv [ 0 ] );
		places.numbers.push ( 1.0 - static_cast < double > ( from.vertices [ v ].uv [ 1 ] ) );

	}

	for ( int32_t v : made.corners ) {

		const float* normal = group.skin >= 0 ? from.binds [ v ].normal : from.vertices [ v ].normal;
		stock::vector3 turned = stock::normalize ( turning * stock::vector3 { normal [ 0 ], normal [ 1 ], normal [ 2 ] } );
		const double row [ 3 ] = { turned.x, turned.y, turned.z };

		corners.numbers.push ( made.point_of [ v ] );
		indices.numbers.push ( slot_of [ v ] );
		normals.numbers.add ( row, 3 );

	}

	for ( int32_t p = 0; p < made.points.count ( ); p++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			double one = made.points [ p ].place [ k ];

			points.numbers.push ( one );
			extent.numbers [ k ] = p == 0 ? one : stock::min ( extent.numbers [ k ], one );
			extent.numbers [ 3 + k ] = p == 0 ? one : stock::max ( extent.numbers [ 3 + k ], one );

		}

	usd_attribute ( to, place, "float3[]", "extent", extent );
	usd_attribute ( to, place, "int[]", "faceVertexCounts", counts );
	usd_attribute ( to, place, "int[]", "faceVertexIndices", corners );
	usd_attribute ( to, place, "point3f[]", "points", points );
	usd_put_word ( to, usd_attribute ( to, place, "normal3f[]", "normals", normals ), "interpolation", stock::text ( "faceVarying" ) );
	usd_put_word ( to, usd_attribute ( to, place, "texCoord2f[]", "primvars:st", places ), "interpolation", stock::text ( "faceVarying" ) );
	usd_attribute ( to, place, "int[]", "primvars:st:indices", indices );

}

void models::usd_write_skin ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place ) {

	const char* const names [ 2 ] = { "primvars:skel:jointIndices", "primvars:skel:jointWeights" };
	const char* const types [ 2 ] = { "int[]", "float[]" };
	bool stiff = group.skin < 0;
	int32_t each = stiff ? 1 : MODEL_INFLUENCES;
	usd_value values [ 2 ];
	usd_value bind;
	usd_value wide;
	const usd_rig* rig = nullptr;

	for ( const usd_rig& one : to.rigs )
		if ( one.skin == group.skin )
			rig = &one;

	for ( const shell_point& point : made.points )
		for ( int32_t k = 0; k < each; k++ ) {

			int32_t joint = point.joints [ k ];
			int32_t node = stiff ? group.node : joint >= 0 && joint < rig->joints.count ( ) ? rig->joints [ joint ] : -1;
			int32_t slot = node >= 0 && node < rig->slot_of.count ( ) ? rig->slot_of [ node ] : -1;

			values [ 0 ].numbers.push ( stock::max ( slot, 0 ) );
			values [ 1 ].numbers.push ( stiff ? 1.0f : slot >= 0 && point.weights [ k ] > 0.0f ? point.weights [ k ] : 0.0f );

		}

	usd_push_matrix ( stiff ? to.plan.worlds [ group.node ] : stock::matrix4 ( ), bind.numbers );
	usd_attribute ( to, place, "matrix4d", "primvars:skel:geomBindTransform", bind );
	wide.type = usd_type::INT;
	wide.numbers.push ( each );

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::text path = usd_attribute ( to, place, types [ i ], names [ i ], values [ i ] );

		usd_put ( to, path, "elementSize", wide );
		usd_put_word ( to, path, "interpolation", stock::text ( "vertex" ) );

	}

	usd_link_one ( to, place, "rel", "skel:skeleton", rig->place );

}

void models::usd_write_shapes ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place ) {

	const model_node& node = to.plan.from->nodes [ group.node ];
	stock::list < stock::text > targets;
	usd_value names;
	usd_rig* rig = nullptr;

	for ( usd_rig& one : to.rigs )
		if ( one.skin == group.skin )
			rig = &one;

	for ( int32_t t = 0; t < node.weights.count ( ); t++ ) {

		stock::text wanted = t < node.morph_names.count ( ) ? node.morph_names [ t ] : stock::text ( );
		stock::text start = usd_named ( wanted, "shape" );
		stock::text name = start;
		shell_shape shape;
		usd_value moves;
		usd_value bends;
		usd_value points;

		for ( int32_t k = 2; rig->shape_names.has ( name ); k++ )
			name = stock::writer ( ).add ( start ).letter ( '_' ).number ( k ).take ( );

		shell_shape_make ( to.plan, made, group.skin >= 0 ? -1 : group.node, group.node, t, shape );
		moves.numbers = stock::move ( shape.moves );
		bends.numbers = stock::move ( shape.bends );

		for ( int32_t one : shape.points )
			points.numbers.push ( one );

		stock::text target = usd_prim ( to, place, wanted, "shape", "BlendShape" );

		usd_fixed ( to, target, "vector3f[]", "offsets", moves );
		usd_fixed ( to, target, "vector3f[]", "normalOffsets", bends );
		usd_fixed ( to, target, "int[]", "pointIndices", points );
		rig->shape_names.push ( name );
		rig->shape_nodes.push ( group.node );
		rig->shape_targets.push ( t );
		names.words.push ( name );
		targets.push ( target );

	}

	usd_fixed ( to, place, "token[]", "skel:blendShapes", names );
	usd_link ( to, place, "rel", "skel:blendShapeTargets", targets );

}