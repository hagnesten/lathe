#include "models/usd/scene/scene.h"
#include "models/fixtures/fixtures.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

stock::matrix4 models::scene_to_lathe ( const usd_scene& in, const stock::matrix4& local ) {

	return in.turn * local * in.turn_back;

}

stock::matrix4 models::scene_matrix ( const double* numbers ) {

	stock::matrix4 made;

	for ( int32_t i = 0; i < 4; i++ )
		made.columns [ i ] = { fixture_real ( numbers [ i * 4 ], 0.0f ), fixture_real ( numbers [ i * 4 + 1 ], 0.0f ), fixture_real ( numbers [ i * 4 + 2 ], 0.0f ), fixture_real ( numbers [ i * 4 + 3 ], 0.0f ) };

	return made;

}

stock::text models::scene_name ( const usd_scene& in, const stage_prim& prim ) {

	stock::text shown = stage_meta_word ( in.from, prim, stock::text ( ), "displayName" );

	return shown.empty ( ) ? prim.name : shown;

}

bool models::scene_built ( const stock::text& type ) {

	const char* const kinds [ ] = { "Xform", "Mesh", "Cube", "Sphere", "Cylinder", "Cone", "Capsule", "Plane", "BasisCurves", "NurbsCurves", "NurbsPatch", "Points", "SkelRoot", "Skeleton", "Camera", "SphereLight", "DistantLight", "RectLight", "DiskLight", "CylinderLight", "PointInstancer" };

	for ( const char* one : kinds )
		if ( type == one )
			return true;

	return false;

}

void models::scene_settle ( usd_scene& in ) {

	const stage& from = in.from;
	const stage_prim& top = from.prims [ 0 ];
	usd_value value;
	float unit = 0.0f;

	if ( stage_meta ( from, top, stock::text ( ), "metersPerUnit", value ) && value.numbers.count ( ) == 1 && value.numbers [ 0 ] > 0.0 )
		in.unit = value.numbers [ 0 ];

	unit = stock::clamp ( fixture_real ( in.unit, 1.0f ), 0.000001f, 1000000.0f );
	in.unit = static_cast < double > ( unit );
	in.rate = stage_rate ( from, 0 );
	in.sun = stage_meta_word ( from, top, stock::text ( ), "documentation" ).starts ( "Blender " ) || stage_meta_word ( from, top, stock::text ( ), "doc" ).starts ( "Blender " ) ? SCENE_BLENDER_SUN : 1.0;
	in.turn = stock::scaling ( { unit, unit, unit } );
	in.turn_back = stock::scaling ( { 1.0f / unit, 1.0f / unit, 1.0f / unit } );

	if ( stage_meta_word ( from, top, stock::text ( ), "upAxis" ) == "Z" ) {

		in.turn = stock::matrix4 { { { unit, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -unit, 0.0f }, { 0.0f, unit, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };
		in.turn_back = stock::matrix4 { { { 1.0f / unit, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f / unit, 0.0f }, { 0.0f, -1.0f / unit, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };

	}

	in.shown.fill ( from.prims.count ( ), 0 );

	for ( int32_t i = from.prims.count ( ) - 1; i > 0; i-- ) {

		const stage_prim& one = from.prims [ i ];

		if ( one.defined && !one.pattern && ( scene_built ( one.type ) || in.shown [ i ] ) )
			in.shown [ i ] = in.shown [ one.parent ] = 1;
		else
			in.shown [ i ] = 0;

	}

}

void models::scene_steps ( const usd_scene& in, const stage_prim& prim, stock::list < scene_step >& out, bool& alone ) {

	usd_value order;

	out.clear ( );
	alone = false;

	if ( !stage_rest ( in.from, prim, stock::text ( "xformOpOrder" ), order ) )
		return;

	for ( const stock::text& word : order.words ) {

		scene_step one;

		if ( word == "!resetXformStack!" ) {

			out.clear ( );
			alone = true;

			continue;

		}

		one.back = word.starts ( "!invert!" );
		one.name = one.back ? word.part ( 8, word.size ( ) - 8 ) : word;

		if ( !one.name.starts ( "xformOp:" ) )
			continue;

		int32_t end = one.name.find ( ":", 8 );

		one.kind = one.name.part ( 8, ( end < 0 ? one.name.size ( ) : end ) - 8 );
		out.push ( stock::move ( one ) );

	}

}

stock::matrix4 models::scene_step_matrix ( const stock::text& kind, const usd_value& value ) {

	const stock::list < double >& n = value.numbers;
	stock::matrix4 made;

	if ( kind == "transform" && n.count ( ) == 16 )
		return scene_matrix ( n.data ( ) );

	if ( kind == "orient" && n.count ( ) == 4 )
		return stock::rotation ( stock::normalize ( stock::quaternion { fixture_real ( n [ 0 ], 0.0f ), fixture_real ( n [ 1 ], 0.0f ), fixture_real ( n [ 2 ], 0.0f ), fixture_real ( n [ 3 ], 1.0f ) } ) );

	if ( ( kind == "translate" || kind == "scale" ) && n.count ( ) == 3 ) {

		stock::vector3 parts = { fixture_real ( n [ 0 ], 0.0f ), fixture_real ( n [ 1 ], 0.0f ), fixture_real ( n [ 2 ], 0.0f ) };

		return kind == "scale" ? stock::scaling ( parts ) : stock::translation ( parts );

	}

	if ( ( kind.starts ( "translate" ) || kind.starts ( "scale" ) ) && n.count ( ) == 1 ) {

		bool sized = kind.starts ( "scale" );
		int32_t axis = kind [ kind.size ( ) - 1 ] - 'X';
		float parts [ 3 ] = { sized ? 1.0f : 0.0f, sized ? 1.0f : 0.0f, sized ? 1.0f : 0.0f };

		if ( axis >= 0 && axis < 3 )
			parts [ axis ] = fixture_real ( n [ 0 ], parts [ axis ] );

		return sized ? stock::scaling ( { parts [ 0 ], parts [ 1 ], parts [ 2 ] } ) : stock::translation ( { parts [ 0 ], parts [ 1 ], parts [ 2 ] } );

	}

	if ( !kind.starts ( "rotate" ) || kind.size ( ) - 6 > 3 || ( n.count ( ) != 1 && n.count ( ) != 3 ) )
		return made;

	for ( int32_t i = 6; i < kind.size ( ); i++ ) {

		int32_t axis = kind [ i ] - 'X';

		if ( axis < 0 || axis >= 3 )
			return stock::matrix4 ( );

		float angle = fixture_real ( stock::radians ( stock::fmod ( n [ n.count ( ) == 1 ? 0 : axis ], 360.0 ) ), 0.0f );

		made = ( axis == 0 ? stock::rotation_x ( angle ) : axis == 1 ? stock::rotation_y ( angle ) : stock::rotation_z ( angle ) ) * made;

	}

	return made;

}

stock::matrix4 models::scene_local ( const usd_scene& in, const stage_prim& prim, const double* time ) {

	stock::list < scene_step > steps;
	stock::matrix4 made;
	bool alone = false;

	scene_steps ( in, prim, steps, alone );

	for ( const scene_step& one : steps ) {

		usd_value value;

		if ( !( time ? stage_value ( in.from, prim, one.name, *time, value ) : stage_rest ( in.from, prim, one.name, value ) ) )
			continue;

		stock::matrix4 step = scene_step_matrix ( one.kind, value );

		if ( one.back && !stock::invert ( stock::matrix4 ( step ), step ) )
			continue;

		made = made * step;

	}

	for ( const stock::vector4& column : made.columns )
		if ( !stock::is_finite ( column.x + column.y + column.z ) )
			return stock::matrix4 ( );

	return scene_to_lathe ( in, made );

}

bool models::scene_node_add ( const stock::text& name, int32_t parent, const stock::matrix4& local, model& out, stock::text& why ) {

	model_node made;

	if ( out.nodes.count ( ) >= SCENE_NODES_MOST ) {

		why = stock::text ( "the file has more nodes than Lathe takes" );

		return false;

	}

	made.name = name;
	made.parent = parent;
	made.matrix = local;
	made.rest = model_split ( local );
	made.rest_world = parent >= 0 ? out.nodes [ parent ].rest_world * stock::transform_matrix ( made.rest ) : stock::transform_matrix ( made.rest );

	if ( !stock::invert ( made.rest_world, made.rest_inverse ) )
		made.rest_inverse = stock::matrix4 ( );

	out.nodes.push ( stock::move ( made ) );

	return true;

}

bool models::scene_nodes ( usd_scene& in, int32_t prim, int32_t parent, int32_t depth, model& out, stock::text& why ) {

	const stage_prim& from = in.from.prims [ prim ];
	stock::text purpose = stage_word ( in.from, from, stock::text ( "purpose" ) );
	stock::list < scene_step > steps;
	scene_placed placed;
	bool alone = false;
	stock::matrix4 local;
	stock::matrix4 above;

	if ( !in.shown [ prim ] || purpose == "proxy" || purpose == "guide" || stage_word ( in.from, from, stock::text ( "visibility" ) ) == "invisible" )
		return true;

	if ( depth >= MODEL_DEPTH_MOST ) {

		why = stock::text ( "the prims nest too deep or loop" );

		return false;

	}

	local = scene_local ( in, from, nullptr );
	scene_steps ( in, from, steps, alone );

	if ( alone && parent >= 0 && stock::invert ( out.nodes [ parent ].rest_world, above ) )
		local = above * local;

	placed.prim = prim;
	placed.node = out.nodes.count ( );

	if ( !stage_work ( in.from, 64, why ) || !scene_node_add ( scene_name ( in, from ), parent, local, out, why ) )
		return false;

	if ( from.type == "Skeleton" && !scene_joints ( in, placed, out, why ) )
		return false;

	in.placed.push ( placed );

	if ( from.type == "Camera" )
		scene_camera ( in, from, placed.node, out );
	else if ( from.type.ends ( "Light" ) )
		scene_lamp ( in, from, placed.node, out );
	else if ( from.type == "PointInstancer" )
		return scene_copies ( in, prim, placed.node, depth, out, why );

	for ( int32_t child : from.children )
		if ( !scene_nodes ( in, child, placed.node, depth + 1, out, why ) )
			return false;

	return true;

}

bool models::scene_joints ( usd_scene& in, scene_placed& placed, model& out, stock::text& why ) {

	const stage_prim& from = in.from.prims [ placed.prim ];
	usd_value names;
	usd_value rests;
	usd_value binds;
	stock::table < stock::text, int32_t > known;

	placed.first_joint = out.nodes.count ( );

	if ( !stage_rest ( in.from, from, stock::text ( "joints" ), names ) )
		return true;

	if ( names.words.count ( ) >= MODEL_JOINTS_MOST ) {

		why = stock::writer ( ).add ( from.path ).add ( " has more joints than Lathe takes" ).take ( );

		return false;

	}

	stage_rest ( in.from, from, stock::text ( "restTransforms" ), rests );
	stage_rest ( in.from, from, stock::text ( "bindTransforms" ), binds );

	bool rested = rests.numbers.count ( ) == names.words.count ( ) * 16;
	bool bound = binds.numbers.count ( ) == names.words.count ( ) * 16;

	for ( int32_t i = 0; i < names.words.count ( ); i++ ) {

		stock::text above = names.words [ i ];
		stock::matrix4 local;
		int32_t parent = -1;

		while ( parent < 0 && above.find_last ( '/' ) > 0 ) {

			above = above.part ( 0, above.find_last ( '/' ) );

			const int32_t* found = known.find ( above );

			parent = found ? *found : -1;

		}

		if ( rested ) {

			local = scene_matrix ( rests.numbers.data ( ) + i * 16 );

		} else if ( bound ) {

			stock::matrix4 back;

			local = scene_matrix ( binds.numbers.data ( ) + i * 16 );

			if ( parent >= 0 && stock::invert ( scene_matrix ( binds.numbers.data ( ) + parent * 16 ), back ) )
				local = back * local;

		}

		known.set ( names.words [ i ], i );

		if ( !scene_node_add ( names.words [ i ].part ( names.words [ i ].find_last ( '/' ) + 1, names.words [ i ].size ( ) ), parent < 0 ? placed.node : placed.first_joint + parent, scene_to_lathe ( in, local ), out, why ) )
			return false;

	}

	return true;

}

bool models::scene_copies ( usd_scene& in, int32_t prim, int32_t node, int32_t depth, model& out, stock::text& why ) {

	const stage_prim& from = in.from.prims [ prim ];
	stock::list < stock::text > kinds;
	stock::group < int32_t > hidden;
	usd_value which;
	usd_value places;
	usd_value turns;
	usd_value sizes;
	usd_value names;
	usd_value left_out;

	stage_targets ( in.from, from, stock::text ( "prototypes" ), false, kinds );

	if ( !stage_rest ( in.from, from, stock::text ( "protoIndices" ), which ) || !stage_rest ( in.from, from, stock::text ( "positions" ), places ) )
		return true;

	stage_rest ( in.from, from, stock::text ( "orientations" ), turns );
	stage_rest ( in.from, from, stock::text ( "scales" ), sizes );
	stage_rest ( in.from, from, stock::text ( "ids" ), names );
	stage_rest ( in.from, from, stock::text ( "invisibleIds" ), left_out );

	for ( double one : left_out.numbers )
		hidden.add ( stock::to_int32 ( one ) );

	for ( int32_t i = 0; i < which.numbers.count ( ) && i * 3 + 2 < places.numbers.count ( ); i++ ) {

		int32_t kind = stock::to_int32 ( which.numbers [ i ] );
		int32_t source = kind >= 0 && kind < kinds.count ( ) ? stage_prim_at ( in.from, kinds [ kind ] ) : -1;
		usd_value part;
		stock::matrix4 local;
		int32_t made = out.nodes.count ( );

		if ( source < 0 || hidden.has ( names.numbers.count ( ) == which.numbers.count ( ) ? stock::to_int32 ( names.numbers [ i ] ) : i ) )
			continue;

		part.numbers.add ( places.numbers.data ( ) + i * 3, 3 );
		local = scene_step_matrix ( stock::text ( "translate" ), part );

		if ( i * 4 + 3 < turns.numbers.count ( ) ) {

			part.numbers.clear ( );
			part.numbers.add ( turns.numbers.data ( ) + i * 4, 4 );
			local = local * scene_step_matrix ( stock::text ( "orient" ), part );

		}

		if ( i * 3 + 2 < sizes.numbers.count ( ) ) {

			part.numbers.clear ( );
			part.numbers.add ( sizes.numbers.data ( ) + i * 3, 3 );
			local = local * scene_step_matrix ( stock::text ( "scale" ), part );

		}

		if ( !scene_node_add ( stock::writer ( ).add ( scene_name ( in, in.from.prims [ source ] ) ).add ( " " ).number ( i + 1 ).take ( ), node, scene_to_lathe ( in, local ), out, why ) || !scene_nodes ( in, source, made, depth + 2, out, why ) )
			return false;

	}

	return true;

}

void models::scene_lamp ( const usd_scene& in, const stage_prim& prim, int32_t node, model& out ) {

	bool sun = prim.type == "DistantLight";
	bool panel = prim.type == "RectLight";
	bool disk = prim.type == "DiskLight";
	bool tube = prim.type == "CylinderLight";
	double radius = stage_number ( in.from, prim, stock::text ( "inputs:radius" ), 0.5 );
	double angle = stage_number ( in.from, prim, stock::text ( "inputs:angle" ), SCENE_SUN_ANGLE );
	double cone = stage_number ( in.from, prim, stock::text ( "inputs:shaping:cone:angle" ), 90.0 );
	double soft = stage_number ( in.from, prim, stock::text ( "inputs:shaping:cone:softness" ), 0.0 );
	double amount = stage_number ( in.from, prim, stock::text ( "inputs:intensity" ), sun ? SCENE_SUN_STRENGTH : 1.0 ) * stock::exp2 ( stock::clamp ( stage_number ( in.from, prim, stock::text ( "inputs:exposure" ), 0.0 ), -64.0, 64.0 ) );
	double pi = static_cast < double > ( stock::pi_float );
	usd_value color;
	model_lamp made;

	if ( out.lamps.count ( ) >= MODEL_FIXTURES_MOST || prim.type == "DomeLight" )
		return;

	made.node = node;
	made.kind = sun ? lamp_kind::SUN : cone < 90.0 || panel || disk ? lamp_kind::SPOT : lamp_kind::POINT;
	made.ahead = stock::normalize ( stock::transform_vector ( in.turn, { 0.0f, 0.0f, -1.0f } ) );
	made.up = stock::normalize ( stock::transform_vector ( in.turn, { 0.0f, 1.0f, 0.0f } ) );
	made.cone = cone < 90.0 ? fixture_real ( cone * 2.0, made.cone ) : SCENE_PANEL_CONE;
	made.inner = made.cone * ( cone < 90.0 ? 1.0f - stock::clamp ( fixture_real ( soft, 0.0f ), 0.0f, 1.0f ) : 0.0f );

	if ( stage_rest ( in.from, prim, stock::text ( "inputs:color" ), color ) && color.numbers.count ( ) == 3 )
		for ( int32_t k = 0; k < 3; k++ )
			made.color [ k ] = stock::max ( fixture_real ( color.numbers [ k ], 1.0f ), 0.0f );

	if ( stage_number ( in.from, prim, stock::text ( "inputs:normalize" ), 0.0 ) == 0.0 ) {

		double half = stock::sin ( stock::radians ( angle ) * 0.5 );
		double wide = stage_number ( in.from, prim, stock::text ( "inputs:width" ), 1.0 );
		double high = stage_number ( in.from, prim, stock::text ( "inputs:height" ), 1.0 );
		double length = stage_number ( in.from, prim, stock::text ( "inputs:length" ), 1.0 );

		amount *= sun ? pi * half * half : panel ? wide * high : disk ? pi * radius * radius : tube ? 2.0 * pi * radius * length : 4.0 * pi * radius * radius;

	}

	made.strength = fixture_real ( amount * ( sun ? in.sun : 1.0 ) / pi, 1.0f );

	if ( !sun )
		fixture_lamp_reach ( made, fixture_real ( amount * in.unit * in.unit / ( panel || disk ? pi : 4.0 * pi ), 1.0f ), 0.0f );

	fixture_lamp_settle ( made );
	out.lamps.push ( made );

}

void models::scene_camera ( const usd_scene& in, const stage_prim& prim, int32_t node, model& out ) {

	double far = stage_number ( in.from, prim, stock::text ( "focalLength" ), 50.0 );
	double high = stage_number ( in.from, prim, stock::text ( "verticalAperture" ), 15.2908 );
	usd_value range;
	model_camera made;

	if ( out.cameras.count ( ) >= MODEL_FIXTURES_MOST || stage_word ( in.from, prim, stock::text ( "projection" ) ) == "orthographic" )
		return;

	made.node = node;
	made.field = far > 0.0 && high > 0.0 ? fixture_real ( stock::degrees ( 2.0 * stock::atan2 ( high * 0.5, far ) ), made.field ) : made.field;
	made.ahead = stock::normalize ( stock::transform_vector ( in.turn, { 0.0f, 0.0f, -1.0f } ) );
	made.up = stock::normalize ( stock::transform_vector ( in.turn, { 0.0f, 1.0f, 0.0f } ) );

	if ( stage_rest ( in.from, prim, stock::text ( "clippingRange" ), range ) && range.numbers.count ( ) == 2 ) {

		made.near = fixture_real ( range.numbers [ 0 ] * in.unit, made.near );
		made.far = fixture_real ( range.numbers [ 1 ] * in.unit, made.far );

	}

	fixture_camera_settle ( made );
	out.cameras.push ( made );

}

stock::text models::scene_inherited ( const usd_scene& in, int32_t prim, const char* name ) {

	stock::list < stock::text > targets;

	for ( int32_t at = prim; at >= 0; at = in.from.prims [ at ].parent ) {

		stage_targets ( in.from, in.from.prims [ at ], stock::text ( name ), false, targets );

		if ( !targets.empty ( ) )
			return targets [ 0 ];

	}

	return stock::text ( );

}