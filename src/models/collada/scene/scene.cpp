#include "models/collada/scene/scene.h"
#include "models/collada/looks/looks.h"
#include "models/fixtures/fixtures.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

int32_t models::collada_step_of ( const collada_file& file, int32_t node, collada_step& out ) {

	const char* names [ 6 ] = { "matrix", "translate", "rotate", "scale", "skew", "lookat" };
	const int32_t needed [ 6 ] = { 16, 3, 4, 3, 7, 9 };
	stock::list < float > numbers;

	for ( int32_t kind = 0; kind < 6; kind++ ) {

		if ( !collada_is ( file, node, names [ kind ] ) )
			continue;

		collada_reals ( file, node, numbers );

		if ( numbers.count ( ) < needed [ kind ] )
			return 0;

		out.kind = static_cast < collada_step_kind > ( kind );
		out.sid = collada_word ( file, node, "sid" );

		for ( int32_t k = 0; k < needed [ kind ]; k++ )
			out.numbers [ k ] = numbers [ k ];

		return needed [ kind ];

	}

	return 0;

}

stock::matrix4 models::collada_step_matrix ( const collada_step& step ) {

	const float* n = step.numbers;
	stock::matrix4 made;

	if ( step.kind == collada_step_kind::MATRIX )
		return collada_matrix ( n );

	if ( step.kind == collada_step_kind::MOVE )
		return stock::translation ( { n [ 0 ], n [ 1 ], n [ 2 ] } );

	if ( step.kind == collada_step_kind::SIZE )
		return stock::scaling ( { n [ 0 ], n [ 1 ], n [ 2 ] } );

	if ( step.kind == collada_step_kind::TURN )
		return stock::length ( stock::vector3 { n [ 0 ], n [ 1 ], n [ 2 ] } ) > 0.0f ? stock::rotation ( stock::axis_angle ( stock::normalize ( stock::vector3 { n [ 0 ], n [ 1 ], n [ 2 ] } ), n [ 3 ] * stock::pi_float / 180.0f ) ) : made;

	if ( step.kind == collada_step_kind::LOOK ) {

		stock::matrix4 seen = stock::look_at ( { n [ 0 ], n [ 1 ], n [ 2 ] }, { n [ 3 ], n [ 4 ], n [ 5 ] }, { n [ 6 ], n [ 7 ], n [ 8 ] } );

		return stock::invert ( seen, made ) ? made : stock::matrix4 ( );

	}

	stock::vector3 around = { n [ 1 ], n [ 2 ], n [ 3 ] };
	stock::vector3 along = { n [ 4 ], n [ 5 ], n [ 6 ] };

	if ( !( stock::length ( around ) > 0.0f ) || !( stock::length ( along ) > 0.0f ) || stock::abs ( n [ 0 ] ) >= 90.0f )
		return made;

	float slope = stock::tan ( n [ 0 ] * stock::pi_float / 180.0f );

	along = stock::normalize ( along );
	around = around - along * stock::dot ( around, along );

	if ( !( stock::length ( around ) > 0.0f ) )
		return made;

	around = stock::normalize ( around );

	stock::matrix3 bent = stock::outer ( along, around ) * slope;
	stock::matrix3 whole;

	return stock::widen ( whole + bent );

}

stock::matrix4 models::collada_local ( const collada_file& file, const stock::list < collada_step >& steps ) {

	stock::matrix4 made;

	for ( const collada_step& one : steps )
		made = made * collada_step_matrix ( one );

	for ( const stock::vector4& column : made.columns )
		if ( !stock::is_finite ( column.x + column.y + column.z ) )
			return stock::matrix4 ( );

	return collada_to_lathe ( file, made );

}

bool models::collada_nodes ( collada_scene& in, model& out, stock::text& why ) {

	const collada_file& file = in.file;
	int32_t scene = collada_named ( file, collada_child ( file, collada_child ( file, 0, "scene" ), "instance_visual_scene" ), "url" );

	if ( !collada_is ( file, scene, "visual_scene" ) )
		scene = collada_child ( file, collada_library ( file, "library_visual_scenes" ), "visual_scene" );

	for ( int32_t at = collada_child ( file, scene, "node" ); at >= 0; at = collada_next ( file, at ) )
		if ( !collada_node ( in, at, -1, 0, out, why ) )
			return false;

	for ( int32_t held = scene < 0 ? collada_library ( file, "library_geometries" ) : XML_NO_NODE; held >= 0; held = collada_next ( file, held ) ) {

		for ( int32_t at = collada_child ( file, held, "geometry" ); at >= 0; at = collada_next ( file, at ) ) {

			collada_instance one;

			one.instance = at;
			in.instances.push ( one );

		}

	}

	return true;

}

bool models::collada_node ( collada_scene& in, int32_t node, int32_t parent, int32_t depth, model& out, stock::text& why ) {

	const collada_file& file = in.file;
	collada_placing placing;
	collada_step step;
	model_node made;
	int32_t place = out.nodes.count ( );

	if ( place >= COLLADA_NODES_MOST || depth >= MODEL_DEPTH_MOST ) {

		why = stock::text ( depth >= MODEL_DEPTH_MOST ? "the nodes nest too deep or loop" : "the file has more nodes than Lathe takes" );

		return false;

	}

	placing.node = node;

	for ( int32_t at = file.document.nodes [ node ].first; at >= 0; at = file.document.nodes [ at ].next )
		if ( collada_step_of ( file, at, step ) > 0 )
			placing.steps.push ( step );

	made.name = collada_word ( file, node, "name" );

	if ( made.name.empty ( ) )
		made.name = collada_word ( file, node, "id" );

	made.parent = parent;
	made.matrix = collada_local ( file, placing.steps );
	made.rest = model_split ( made.matrix );
	made.rest_world = parent >= 0 ? out.nodes [ parent ].rest_world * stock::transform_matrix ( made.rest ) : stock::transform_matrix ( made.rest );

	if ( !stock::invert ( made.rest_world, made.rest_inverse ) )
		made.rest_inverse = stock::matrix4 ( );

	out.nodes.push ( stock::move ( made ) );
	in.placings.push ( stock::move ( placing ) );

	for ( int32_t at = file.document.nodes [ node ].first; at >= 0; at = file.document.nodes [ at ].next )
		if ( !collada_node_child ( in, at, place, depth, out, why ) )
			return false;

	return true;

}

bool models::collada_node_child ( collada_scene& in, int32_t child, int32_t made, int32_t depth, model& out, stock::text& why ) {

	const collada_file& file = in.file;
	bool bound = collada_is ( file, child, "instance_controller" );

	if ( collada_is ( file, child, "node" ) )
		return collada_node ( in, child, made, depth + 1, out, why );

	if ( collada_is ( file, child, "instance_node" ) ) {

		int32_t named = collada_named ( file, child, "url" );

		return !collada_is ( file, named, "node" ) || collada_node ( in, named, made, depth + 1, out, why );

	}

	if ( bound || collada_is ( file, child, "instance_geometry" ) ) {

		collada_instance one;

		one.node = made;
		one.instance = child;
		one.bound = bound;
		in.instances.push ( one );

	} else if ( collada_is ( file, child, "instance_light" ) ) {

		collada_lamp ( file, child, made, out );

	} else if ( collada_is ( file, child, "instance_camera" ) ) {

		collada_camera ( file, child, made, out );

	}

	return true;

}

void models::collada_lamp ( const collada_file& file, int32_t instance, int32_t node, model& out ) {

	int32_t common = collada_child ( file, collada_named ( file, instance, "url" ), "technique_common" );
	const char* names [ 3 ] = { "directional", "point", "spot" };
	int32_t maker = collada_child ( file, collada_child ( file, collada_child ( file, 0, "asset" ), "contributor" ), "authoring_tool" );
	bool watts = collada_words ( file, maker ).starts ( "Blender" );

	for ( int32_t kind = 0; kind < 3; kind++ ) {

		int32_t held = collada_child ( file, common, names [ kind ] );
		stock::list < float > color;
		model_lamp made;

		if ( held < 0 || out.lamps.count ( ) >= MODEL_FIXTURES_MOST )
			continue;

		collada_reals ( file, collada_child ( file, held, "color" ), color );
		made.node = node;
		made.kind = static_cast < lamp_kind > ( kind );
		made.ahead = stock::normalize ( stock::transform_vector ( file.turn, { 0.0f, 0.0f, -1.0f } ) );
		made.up = stock::normalize ( stock::transform_vector ( file.turn, { 0.0f, 1.0f, 0.0f } ) );
		made.cone = collada_real ( file, collada_child ( file, held, "falloff_angle" ), 45.0f );
		made.inner = made.cone * 0.8f;

		for ( int32_t k = 0; k < 3 && color.count ( ) >= 3; k++ )
			made.color [ k ] = stock::max ( color [ k ], 0.0f );

		float most = stock::max ( stock::max ( made.color [ 0 ], made.color [ 1 ] ), made.color [ 2 ] );
		float square = collada_real ( file, collada_child ( file, held, "quadratic_attenuation" ), 0.0f );

		if ( most > 0.0f )
			for ( float& part : made.color )
				part /= most;

		made.strength = watts ? most / stock::pi_float : most;

		if ( kind > 0 && watts )
			fixture_lamp_reach ( made, made.strength / ( 4.0f * stock::pi_float ), 0.0f );
		else if ( kind > 0 && square > 0.0f )
			fixture_lamp_reach ( made, fixture_real ( static_cast < double > ( most ) / static_cast < double > ( square ) * static_cast < double > ( file.unit ) * static_cast < double > ( file.unit ), 1.0f ), 0.0f );

		fixture_lamp_settle ( made );
		out.lamps.push ( made );

	}

}

void models::collada_camera ( const collada_file& file, int32_t instance, int32_t node, model& out ) {

	int32_t common = collada_child ( file, collada_child ( file, collada_named ( file, instance, "url" ), "optics" ), "technique_common" );
	int32_t held = collada_child ( file, common, "perspective" );
	float wide = collada_real ( file, collada_child ( file, held, "xfov" ), 0.0f );
	float high = collada_real ( file, collada_child ( file, held, "yfov" ), 0.0f );
	float shape = collada_real ( file, collada_child ( file, held, "aspect_ratio" ), 0.0f );
	model_camera made;

	if ( held < 0 || out.cameras.count ( ) >= MODEL_FIXTURES_MOST )
		return;

	if ( high <= 0.0f && wide > 0.0f )
		high = 2.0f * stock::atan2 ( stock::tan ( stock::min ( wide, 170.0f ) * 0.5f * stock::pi_float / 180.0f ) / ( shape > 0.0f ? shape : 16.0f / 9.0f ), 1.0f ) * 180.0f / stock::pi_float;

	made.node = node;
	made.field = high > 0.0f ? high : made.field;
	made.ahead = stock::normalize ( stock::transform_vector ( file.turn, { 0.0f, 0.0f, -1.0f } ) );
	made.up = stock::normalize ( stock::transform_vector ( file.turn, { 0.0f, 1.0f, 0.0f } ) );
	made.near = collada_real ( file, collada_child ( file, held, "znear" ), made.near / file.unit ) * file.unit;
	made.far = collada_real ( file, collada_child ( file, held, "zfar" ), made.far / file.unit ) * file.unit;
	fixture_camera_settle ( made );
	out.cameras.push ( made );

}

int32_t models::collada_shape_of ( collada_scene& in, int32_t geometry, stock::text& why ) {

	for ( int32_t i = 0; i < in.shapes.count ( ); i++ )
		if ( in.shapes [ i ].node == geometry )
			return i;

	collada_shape made;

	if ( !collada_shape_read ( in.file, geometry, made, why ) )
		return -1;

	in.shapes.push ( stock::move ( made ) );

	return in.shapes.count ( ) - 1;

}

int32_t models::collada_look_of ( collada_scene& in, int32_t instance, const stock::text& symbol ) {

	const collada_file& file = in.file;
	int32_t common = collada_child ( file, collada_child ( file, instance, "bind_material" ), "technique_common" );
	int32_t material = XML_NO_NODE;

	for ( int32_t at = collada_child ( file, common, "instance_material" ); at >= 0 && material < 0; at = collada_next ( file, at ) )
		if ( collada_word ( file, at, "symbol" ) == symbol )
			material = collada_named ( file, at, "target" );

	if ( material < 0 && !symbol.empty ( ) )
		material = collada_find ( file, symbol );

	if ( !collada_is ( file, material, "material" ) )
		return 0;

	for ( int32_t i = 0; i < in.materials.count ( ); i++ )
		if ( in.materials [ i ] == material )
			return i;

	if ( in.materials.count ( ) >= GATHER_LOOKS_MOST )
		return 0;

	gathered_look made;

	made.name = collada_word ( file, material, "name" );

	if ( made.name.empty ( ) )
		made.name = collada_word ( file, material, "id" );

	collada_look ( file, material, made );
	in.materials.push ( material );
	in.shape.looks.push ( stock::move ( made ) );
	in.shape.groups.push ( stock::list < gathered_corner > ( ) );

	return in.materials.count ( ) - 1;

}

bool models::collada_work ( collada_scene& in, int64_t amount, stock::text& why ) {

	in.work += amount;

	if ( in.work <= COLLADA_WORK_MOST )
		return true;

	why = stock::text ( "the file places its meshes more times than Lathe takes" );

	return false;

}

bool models::collada_instance_build ( collada_scene& in, const collada_instance& one, model& out, stock::text& why ) {

	const collada_file& file = in.file;
	gathering& shape = in.shape;
	int32_t named = one.node < 0 ? one.instance : collada_named ( file, one.instance, "url" );
	int32_t skin = one.bound ? collada_child ( file, named, "skin" ) : XML_NO_NODE;
	int32_t inner = skin >= 0 ? collada_named ( file, skin, "source" ) : named;
	int32_t morph = collada_child ( file, inner, "morph" );
	int32_t geometry = morph >= 0 ? collada_named ( file, morph, "source" ) : inner;
	binding held;

	if ( !collada_is ( file, geometry, "geometry" ) )
		return true;

	int32_t found = collada_shape_of ( in, geometry, why );

	if ( found < 0 || !collada_work ( in, in.shapes [ found ].positions.count ( ) + in.shapes [ found ].uvs.count ( ) + in.shapes [ found ].normals.count ( ) + in.shapes [ found ].tints.count ( ) * 4, why ) )
		return false;

	shape.positions = in.shapes [ found ].positions;
	shape.uvs = in.shapes [ found ].uvs;
	shape.normals = in.shapes [ found ].normals;
	shape.tints = in.shapes [ found ].tints;
	shape.flats.clear ( );

	for ( stock::list < gathered_corner >& group : shape.groups )
		group.clear ( );

	for ( int32_t i = 0; i < in.shapes [ found ].faces.count ( ); i++ ) {

		const collada_faces& faces = in.shapes [ found ].faces [ i ];
		int32_t first = 0;

		shape.look = collada_look_of ( in, one.instance, faces.symbol );

		if ( !collada_work ( in, faces.corners.count ( ), why ) )
			return false;

		for ( int32_t count : faces.counts ) {

			shape.face.clear ( );
			shape.face.add ( faces.corners.data ( ) + first, count );
			gather_face ( shape );
			first += count;

		}

	}

	if ( skin >= 0 && !collada_skin ( in, one.instance, skin, one.node, shape.positions.count ( ) / 3, out, held, why ) )
		return false;

	int32_t base = out.vertices.count ( );
	int32_t first_index = out.indices.count ( );
	bool bound = held.skin >= 0;
	stock::matrix4 rest = one.node >= 0 ? out.nodes [ one.node ].rest_world : stock::matrix4 ( );
	stock::matrix4 placed = bound ? file.turn * held.bind : rest * file.turn * held.bind;

	if ( !gather_build ( shape, file.folder, one.node, held.skin, out, why ) )
		return false;

	if ( stock::determinant ( placed ) < 0.0f )
		gather_turn_over ( out, first_index );

	model_place ( out, base, placed );

	if ( bound )
		binding_apply ( out, base, shape.point_of, held );

	return morph < 0 || one.node < 0 || collada_morph ( in, morph, one.node, base, found, placed, bound, out, why );

}

bool models::collada_under ( const collada_file& file, int32_t node, int32_t above ) {

	while ( node >= 0 && node != above )
		node = file.document.nodes [ node ].parent;

	return node >= 0;

}

int32_t models::collada_joint ( const collada_scene& in, int32_t instance, const stock::text& name, int32_t holder ) {

	const collada_file& file = in.file;
	int32_t loose = -1;
	int32_t named = collada_find ( file, name );

	for ( int32_t i = 0; i < in.placings.count ( ); i++ ) {

		int32_t node = in.placings [ i ].node;
		bool same = collada_word ( file, node, "sid" ) == name;

		if ( !same && node != named )
			continue;

		for ( int32_t at = collada_child ( file, instance, "skeleton" ); at >= 0 && same; at = collada_next ( file, at ) )
			if ( collada_under ( file, node, collada_find ( file, collada_words ( file, at ) ) ) )
				return i;

		loose = loose < 0 ? i : loose;

	}

	return loose >= 0 ? loose : holder;

}

bool models::collada_skin ( collada_scene& in, int32_t instance, int32_t skin, int32_t node, int32_t points, model& out, binding& made, stock::text& why ) {

	const collada_file& file = in.file;
	int32_t joints = collada_child ( file, skin, "joints" );
	int32_t weights = collada_child ( file, skin, "vertex_weights" );
	stock::list < float > shape;
	stock::list < stock::text > names;
	stock::list < int32_t > counts;
	stock::list < int32_t > indices;
	collada_source inverses;
	collada_source amounts;
	model_skin bones;
	int32_t stride = 1;
	int32_t joint_at = 0;
	int32_t amount_at = 1;
	bool loose = false;

	collada_reals ( file, collada_child ( file, skin, "bind_shape_matrix" ), shape );

	if ( shape.count ( ) >= 16 )
		made.bind = collada_matrix ( shape.data ( ) );

	if ( !collada_source_names ( file, collada_input ( file, joints, "JOINT" ), names ) || !collada_numbers ( file, collada_input ( file, joints, "INV_BIND_MATRIX" ), inverses ) || inverses.width < 16 || inverses.numbers.count ( ) / inverses.width < names.count ( ) || !collada_numbers ( file, collada_input ( file, weights, "WEIGHT" ), amounts ) )
		return true;

	if ( names.count ( ) >= MODEL_JOINTS_MOST ) {

		why = stock::text ( "a skin has more joints than Lathe takes" );

		return false;

	}

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		bones.joints.push ( collada_joint ( in, instance, names [ i ], node ) );
		bones.inverse_binds.push ( collada_to_lathe ( file, collada_matrix ( inverses.numbers.data ( ) + i * inverses.width ) ) );

	}

	for ( int32_t at = collada_child ( file, weights, "input" ); at >= 0; at = collada_next ( file, at ) ) {

		int32_t offset = stock::clamp ( collada_whole ( file, at, "offset", 0 ), 0, 255 );

		stride = stock::max ( stride, offset + 1 );
		joint_at = collada_word ( file, at, "semantic" ) == "JOINT" ? offset : joint_at;
		amount_at = collada_word ( file, at, "semantic" ) == "WEIGHT" ? offset : amount_at;

	}

	collada_wholes ( file, collada_child ( file, weights, "vcount" ), counts );
	collada_wholes ( file, collada_child ( file, weights, "v" ), indices );
	made.points.fill ( points, bound_weights ( ) );
	stride = stock::max ( stride, stock::max ( joint_at, amount_at ) + 1 );

	int32_t pairs = indices.count ( ) / stride;
	int32_t first = 0;

	for ( int32_t p = 0; p < counts.count ( ) && p < points; p++ ) {

		if ( counts [ p ] < 0 || counts [ p ] > pairs - first ) {

			why = stock::text ( "a skin names more weights than it has" );

			return false;

		}

		for ( int32_t i = first; i < first + counts [ p ]; i++ ) {

			int32_t joint = indices [ i * stride + joint_at ];
			int32_t amount = indices [ i * stride + amount_at ];
			float weight = amount >= 0 && amount < amounts.numbers.count ( ) / amounts.width ? amounts.numbers [ amount * amounts.width ] : 0.0f;

			if ( joint >= 0 && joint < names.count ( ) && weight > 0.0f )
				binding_add ( made.points [ p ], joint, weight );

		}

		first += counts [ p ];

	}

	for ( const bound_weights& one : made.points )
		loose = loose || one.count == 0;

	if ( loose ) {

		for ( bound_weights& one : made.points )
			if ( one.count == 0 )
				binding_add ( one, bones.joints.count ( ), 1.0f );

		bones.joints.push ( node );
		bones.inverse_binds.push ( stock::matrix4 ( ) );

	}

	made.skin = out.skins.count ( );
	out.skins.push ( stock::move ( bones ) );

	return true;

}

bool models::collada_morph ( collada_scene& in, int32_t controller, int32_t node, int32_t base, int32_t shape, const stock::matrix4& placed, bool bound, model& out, stock::text& why ) {

	const collada_file& file = in.file;
	int32_t targets = collada_child ( file, controller, "targets" );
	bool relative = collada_word ( file, controller, "method" ) == "RELATIVE";
	stock::list < int32_t > point_of = in.shape.point_of;
	stock::list < stock::text > names;
	collada_source weights;
	collada_morph_target kept;

	collada_source_names ( file, collada_input ( file, targets, "MORPH_TARGET" ), names );
	collada_numbers ( file, collada_input ( file, targets, "MORPH_WEIGHT" ), weights );

	int32_t first = out.nodes [ node ].weights.count ( );

	if ( names.empty ( ) || first > 0 )
		return true;

	if ( names.count ( ) > MODEL_MORPHS_MOST ) {

		why = stock::writer ( ).add ( "the mesh " ).add ( out.nodes [ node ].name ).add ( " has more than " ).number ( MODEL_MORPHS_MOST ).add ( " blend shapes" ).take ( );

		return false;

	}

	kept.controller = controller;
	kept.weights = weights.node;
	kept.node = node;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		int32_t geometry = collada_find ( file, names [ i ] );
		int32_t target = collada_is ( file, geometry, "geometry" ) ? collada_shape_of ( in, geometry, why ) : shape;
		model_morph made;

		if ( target < 0 )
			return false;

		const collada_shape& moved = in.shapes [ target ];
		const collada_shape& still = in.shapes [ shape ];

		made.node = node;
		made.target = i;
		made.first_vertex = base;
		made.count = point_of.count ( );
		made.bound = bound;
		made.positions.reserve ( made.count * 3 );

		if ( !collada_work ( in, made.count * 3ll, why ) )
			return false;

		for ( int32_t point : point_of ) {

			stock::vector3 offset;

			if ( point * 3 + 2 < moved.positions.count ( ) && target != shape )
				offset = { moved.positions [ point * 3 ], moved.positions [ point * 3 + 1 ], moved.positions [ point * 3 + 2 ] };

			if ( point * 3 + 2 < moved.positions.count ( ) && target != shape && !relative )
				offset = offset - stock::vector3 { still.positions [ point * 3 ], still.positions [ point * 3 + 1 ], still.positions [ point * 3 + 2 ] };

			offset = stock::transform_vector ( placed, offset );
			made.positions.push ( offset.x );
			made.positions.push ( offset.y );
			made.positions.push ( offset.z );

		}

		out.nodes [ node ].morph_names.push ( target == shape ? names [ i ] : moved.name );
		out.nodes [ node ].weights.push ( i < weights.numbers.count ( ) ? stock::clamp ( weights.numbers [ i ], -10.0f, 10.0f ) : 0.0f );

		if ( made.count > 0 )
			out.morphs.push ( stock::move ( made ) );

	}

	in.morphs.push ( kept );

	return true;

}