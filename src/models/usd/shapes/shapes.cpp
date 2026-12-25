#include "models/usd/shapes/shapes.h"
#include "models/fixtures/fixtures.h"
#include "models/usd/curves/curves.h"
#include "models/usd/looks/looks.h"
#include "models/usd/patches/patches.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

int32_t models::shape_values::at ( int32_t point, int32_t corner, int32_t face ) const {

	int32_t place = over == spread::WHOLE ? 0 : over == spread::FACE ? face : over == spread::POINT ? point : over == spread::CORNER ? corner : -1;

	if ( !indices.empty ( ) )
		place = place >= 0 && place < indices.count ( ) ? indices [ place ] : -1;

	return place >= 0 && place < values.numbers.count ( ) / values.width ? place : -1;

}

bool models::shapes_values ( const usd_scene& in, const stage_prim& prim, const char* name, int32_t width, shape_values& out ) {

	usd_value indices;
	stock::text named = stock::text ( name );
	stock::text over = stage_meta_word ( in.from, prim, named, "interpolation" );

	out = shape_values ( );

	if ( !stage_rest ( in.from, prim, named, out.values ) || out.values.width != width || out.values.numbers.empty ( ) )
		return false;

	if ( stage_rest ( in.from, prim, stock::writer ( ).add ( name ).add ( ":indices" ).take ( ), indices ) )
		for ( double one : indices.numbers )
			out.indices.push ( stock::to_int32 ( one ) );

	out.over = over == "faceVarying" ? spread::CORNER : over == "uniform" ? spread::FACE : over == "vertex" || over == "varying" || ( over.empty ( ) && !named.starts ( "primvars:" ) ) ? spread::POINT : spread::WHOLE;

	return true;

}

stock::text models::shapes_uv_name ( const usd_scene& in, const stage_prim& prim, const stock::text& wanted ) {

	const char* const usual [ SHAPES_UV_NAMES ] = { "st", "UVMap", "map1", "st0" };
	stock::list < stock::text > names;
	stock::list < stock::text > found;

	stage_properties ( in.from, prim, names );

	for ( const stock::text& name : names ) {

		stock::text type = name.starts ( "primvars:" ) ? stage_meta_word ( in.from, prim, name, "typeName" ) : stock::text ( );

		if ( type == "texCoord2f[]" || type == "texCoord2h[]" || type == "texCoord2d[]" || type == "float2[]" )
			found.push ( name.part ( 9, name.size ( ) - 9 ) );

	}

	if ( found.find ( wanted ) >= 0 )
		return stock::writer ( ).add ( "primvars:" ).add ( wanted ).take ( );

	for ( const char* one : usual )
		if ( found.find ( stock::text ( one ) ) >= 0 )
			return stock::writer ( ).add ( "primvars:" ).add ( one ).take ( );

	return found.empty ( ) ? stock::text ( ) : stock::writer ( ).add ( "primvars:" ).add ( found [ 0 ] ).take ( );

}

void models::shapes_clear ( usd_scene& in ) {

	in.shape.positions.clear ( );
	in.shape.uvs.clear ( );
	in.shape.normals.clear ( );
	in.shape.flats.clear ( );
	in.shape.tints.clear ( );
	in.shape.smooth = false;
	in.shape.smoothed = false;

	for ( stock::list < gathered_corner >& group : in.shape.groups )
		group.clear ( );

}

void models::shapes_parts ( usd_scene& in, int32_t prim, int32_t faces, stock::list < int32_t >& looks, model& out ) {

	stock::list < int32_t > children = in.from.prims [ prim ].children;

	looks.fill ( faces, looks_of ( in, prim, prim, out ) );

	for ( int32_t child : children ) {

		const stage_prim& part = in.from.prims [ child ];
		stock::text family = stage_word ( in.from, part, stock::text ( "familyName" ) );
		stock::text over = stage_word ( in.from, part, stock::text ( "elementType" ) );
		usd_value indices;

		if ( part.type != "GeomSubset" || ( !family.empty ( ) && family != "materialBind" ) || ( !over.empty ( ) && over != "face" ) || !stage_rest ( in.from, part, stock::text ( "indices" ), indices ) )
			continue;

		int32_t look = looks_of ( in, child, prim, out );

		for ( double one : indices.numbers )
			if ( one >= 0.0 && one < static_cast < double > ( faces ) )
				looks [ stock::to_int32 ( one ) ] = look;

	}

}

int32_t models::shapes_tint ( gathering& shape, const shape_values& colors, int32_t color, const shape_values& opacity, int32_t open ) {

	stock::vector4 made = { 1.0f, 1.0f, 1.0f, 1.0f };

	if ( color >= 0 )
		made = { fixture_real ( colors.values.numbers [ color * 3 ], 1.0f ), fixture_real ( colors.values.numbers [ color * 3 + 1 ], 1.0f ), fixture_real ( colors.values.numbers [ color * 3 + 2 ], 1.0f ), 1.0f };

	if ( open >= 0 )
		made.w = fixture_real ( opacity.values.numbers [ open ], 1.0f );

	shape.tints.push ( made );

	return shape.tints.count ( ) - 1;

}

bool models::shapes_faces ( usd_scene& in, int32_t prim, model& out, stock::text& why ) {

	gathering& shape = in.shape;
	usd_value points;
	usd_value counts;
	usd_value corners;
	shape_values normals;
	shape_values uvs;
	shape_values colors;
	shape_values opacity;
	stock::list < int32_t > looks;
	stock::group < int32_t > holes;
	usd_value left_out;
	int32_t first = 0;

	{

		const stage_prim& from = in.from.prims [ prim ];

		if ( !stage_rest ( in.from, from, stock::text ( "points" ), points ) || !stage_rest ( in.from, from, stock::text ( "faceVertexCounts" ), counts ) || !stage_rest ( in.from, from, stock::text ( "faceVertexIndices" ), corners ) )
			return true;

		if ( !shapes_values ( in, from, "primvars:normals", 3, normals ) )
			shapes_values ( in, from, "normals", 3, normals );

		if ( stage_rest ( in.from, from, stock::text ( "holeIndices" ), left_out ) )
			for ( double one : left_out.numbers )
				holes.add ( stock::to_int32 ( one ) );

		shape.smooth = stage_word ( in.from, from, stock::text ( "subdivisionScheme" ) ) != "none";

	}

	int32_t held = points.numbers.count ( ) / 3;

	if ( !stage_work ( in.from, points.numbers.count ( ) + corners.numbers.count ( ) + counts.numbers.count ( ) + normals.values.numbers.count ( ), why ) )
		return false;

	shapes_parts ( in, prim, counts.numbers.count ( ), looks, out );

	stock::text uv;

	for ( int32_t i = 0; i < looks.count ( ) && uv.empty ( ); i++ )
		uv = in.looks [ looks [ i ] ].uv;

	uv = shapes_uv_name ( in, in.from.prims [ prim ], uv );

	if ( !uv.empty ( ) )
		shapes_values ( in, in.from.prims [ prim ], uv.get ( ), 2, uvs );

	bool colored = shapes_values ( in, in.from.prims [ prim ], "primvars:displayColor", 3, colors ) && colors.over != spread::WHOLE;
	bool clear = colored && shapes_values ( in, in.from.prims [ prim ], "primvars:displayOpacity", 1, opacity );

	if ( colored && !stage_work ( in.from, colors.values.numbers.count ( ) + ( clear ? static_cast < int64_t > ( corners.numbers.count ( ) ) : 0 ), why ) )
		return false;

	for ( int32_t i = 0; colored && !clear && i + 2 < colors.values.numbers.count ( ); i += 3 )
		shape.tints.push ( { fixture_real ( colors.values.numbers [ i ], 1.0f ), fixture_real ( colors.values.numbers [ i + 1 ], 1.0f ), fixture_real ( colors.values.numbers [ i + 2 ], 1.0f ), 1.0f } );

	for ( double one : points.numbers )
		shape.positions.push ( fixture_real ( one, 0.0f ) );

	for ( double one : normals.values.numbers )
		shape.normals.push ( fixture_real ( one, 0.0f ) );

	for ( double one : uvs.values.numbers )
		shape.uvs.push ( fixture_real ( one, 0.0f ) );

	for ( int32_t face = 0; face < counts.numbers.count ( ); face++ ) {

		int32_t count = stock::to_int32 ( counts.numbers [ face ] );

		if ( count < 0 || count > corners.numbers.count ( ) - first ) {

			why = stock::writer ( ).add ( in.from.prims [ prim ].path ).add ( " has faces with more corners than it lists" ).take ( );

			return false;

		}

		shape.face.clear ( );
		shape.look = looks [ face ];

		for ( int32_t i = first; i < first + count; i++ ) {

			gathered_corner one;

			one.position = stock::to_int32 ( corners.numbers [ i ] );

			if ( one.position < 0 || one.position >= held ) {

				why = stock::writer ( ).add ( in.from.prims [ prim ].path ).add ( " names a point it does not have" ).take ( );

				return false;

			}

			one.normal = normals.at ( one.position, i, face );
			one.uv = uvs.at ( one.position, i, face );

			if ( colored && in.looks [ looks [ face ] ].material < 0 ) {

				one.tint = colors.at ( one.position, i, face );

				if ( clear )
					one.tint = shapes_tint ( shape, colors, one.tint, opacity, opacity.at ( one.position, i, face ) );

			}

			shape.face.push ( one );

		}

		first += count;

		if ( count >= 3 && !holes.has ( face ) )
			gather_face ( shape );

	}

	return true;

}

int32_t models::shapes_axis ( const usd_scene& in, const stage_prim& prim ) {

	stock::text word = stage_word ( in.from, prim, stock::text ( "axis" ) );

	return word == "X" ? 0 : word == "Y" ? 1 : 2;

}

void models::shapes_ring_point ( gathering& shape, const shape_ring& ring, int32_t step, int32_t axis ) {

	float turn = static_cast < float > ( step ) / static_cast < float > ( SHAPES_AROUND );
	float sine = 0.0f;
	float cosine = 1.0f;
	float place [ 3 ] = { };
	float facing [ 3 ] = { };

	stock::sin_cos ( turn * 2.0f * stock::pi_float, sine, cosine );

	const float at [ 3 ] = { ring.around * cosine, ring.around * sine, ring.along };
	const float way [ 3 ] = { ring.out * cosine, ring.out * sine, ring.up };

	for ( int32_t k = 0; k < 3; k++ ) {

		place [ ( axis + 1 + k ) % 3 ] = at [ k ];
		facing [ ( axis + 1 + k ) % 3 ] = way [ k ];

	}

	shape.positions.add ( place, 3 );
	shape.normals.add ( facing, 3 );
	shape.uvs.push ( turn );

}

void models::shapes_turned ( gathering& shape, const stock::list < shape_ring >& rings, int32_t axis ) {

	for ( int32_t r = 0; r < rings.count ( ); r++ ) {

		for ( int32_t step = 0; step <= SHAPES_AROUND; step++ ) {

			shapes_ring_point ( shape, rings [ r ], step, axis );
			shape.uvs.push ( static_cast < float > ( r ) / static_cast < float > ( rings.count ( ) - 1 ) );

		}

	}

	for ( int32_t r = 0; r + 1 < rings.count ( ); r++ ) {

		if ( rings [ r ].along == rings [ r + 1 ].along && rings [ r ].around == rings [ r + 1 ].around )
			continue;

		for ( int32_t step = 0; step < SHAPES_AROUND; step++ ) {

			int32_t low = r * ( SHAPES_AROUND + 1 ) + step;
			int32_t high = low + SHAPES_AROUND + 1;
			const int32_t corners [ 4 ] = { low, low + 1, high + 1, high };

			shape.face.clear ( );

			for ( int32_t k = 0; k < 4; k++ )
				if ( !( k < 2 ? rings [ r ].around == 0.0f && k == 1 : rings [ r + 1 ].around == 0.0f && k == 3 ) )
					shape.face.push ( { corners [ k ], corners [ k ], corners [ k ], -1 } );

			gather_face ( shape );

		}

	}

}

void models::shapes_solid ( usd_scene& in, int32_t prim, model& out ) {

	const int32_t sides [ 6 ] [ 4 ] = { { 0, 4, 6, 2 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 4, 5, 7, 6 } };
	const float square [ 8 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
	gathering& shape = in.shape;
	int32_t look = looks_of ( in, prim, prim, out );
	const stage_prim& from = in.from.prims [ prim ];
	float radius = fixture_real ( stage_number ( in.from, from, stock::text ( "radius" ), from.type == "Capsule" ? 0.5 : 1.0 ), 1.0f );
	float half = fixture_real ( stage_number ( in.from, from, stock::text ( "height" ), from.type == "Capsule" ? 1.0 : 2.0 ), 1.0f ) * 0.5f;
	int32_t axis = shapes_axis ( in, from );
	stock::list < shape_ring > rings;

	shape.look = look;

	if ( from.type == "Cube" || from.type == "Plane" ) {

		bool flat = from.type == "Plane";
		float size = fixture_real ( stage_number ( in.from, from, stock::text ( "size" ), 2.0 ), 2.0f ) * 0.5f;
		float wide = fixture_real ( stage_number ( in.from, from, stock::text ( "width" ), 2.0 ), 2.0f ) * 0.5f;
		float long_one = fixture_real ( stage_number ( in.from, from, stock::text ( "length" ), 2.0 ), 2.0f ) * 0.5f;

		shape.uvs.add ( square, 8 );

		for ( int32_t i = 0; i < ( flat ? 4 : 8 ); i++ ) {

			float place [ 3 ] = { i & 1 ? size : -size, i & 2 ? size : -size, i & 4 ? size : -size };

			if ( flat ) {

				float across = square [ i * 2 ] * 2.0f - 1.0f;
				float along = square [ i * 2 + 1 ] * 2.0f - 1.0f;

				place [ 0 ] = axis == 0 ? 0.0f : across * wide;
				place [ 1 ] = axis == 0 ? along * long_one : axis == 1 ? 0.0f : along * long_one;
				place [ 2 ] = axis == 0 ? -across * wide : axis == 1 ? -along * long_one : 0.0f;

			}

			shape.positions.add ( place, 3 );

		}

		for ( int32_t side = 0; side < ( flat ? 1 : 6 ); side++ ) {

			shape.face.clear ( );

			for ( int32_t k = 0; k < 4; k++ )
				shape.face.push ( { flat ? k : sides [ side ] [ k ], k, -1, -1 } );

			gather_face ( shape );

		}

		return;

	}

	if ( from.type == "Sphere" || from.type == "Capsule" ) {

		float lift = from.type == "Capsule" ? half : 0.0f;

		for ( int32_t i = 0; i <= SHAPES_UP; i++ ) {

			float sine = 0.0f;
			float cosine = 1.0f;

			stock::sin_cos ( static_cast < float > ( i ) / static_cast < float > ( SHAPES_UP ) * stock::pi_float, sine, cosine );

			if ( i == 0 || i == SHAPES_UP )
				sine = 0.0f;

			if ( i == SHAPES_UP / 2 && lift > 0.0f )
				rings.push ( { radius, -lift, 1.0f, 0.0f } );

			rings.push ( { radius * sine, -radius * cosine + ( i < SHAPES_UP / 2 ? -lift : lift ), sine, -cosine } );

		}

		shapes_turned ( shape, rings, axis );

		return;

	}

	bool cone = from.type == "Cone";
	float slope = stock::sqrt ( radius * radius + half * half * 4.0f );
	float out_way = cone && slope > 0.0f ? half * 2.0f / slope : 1.0f;
	float up_way = cone && slope > 0.0f ? radius / slope : 0.0f;

	rings.push ( { 0.0f, -half, 0.0f, -1.0f } );
	rings.push ( { radius, -half, 0.0f, -1.0f } );
	rings.push ( { radius, -half, out_way, up_way } );
	rings.push ( { cone ? 0.0f : radius, half, out_way, up_way } );

	if ( !cone ) {

		rings.push ( { radius, half, 0.0f, 1.0f } );
		rings.push ( { 0.0f, half, 0.0f, 1.0f } );

	}

	shapes_turned ( shape, rings, axis );

}

const models::scene_placed* models::shapes_skeleton ( const usd_scene& in, int32_t prim ) {

	stock::text named = scene_inherited ( in, prim, "skel:skeleton" );
	int32_t wanted = named.empty ( ) ? -1 : stage_prim_at ( in.from, named );

	for ( const scene_placed& one : in.placed )
		if ( wanted >= 0 && one.prim == wanted && one.first_joint >= 0 )
			return &one;

	return nullptr;

}

bool models::shapes_skin ( usd_scene& in, const scene_placed& placed, int32_t points, model& out, binding& made, stock::text& why ) {

	const stage_prim& from = in.from.prims [ placed.prim ];
	const scene_placed* skeleton = shapes_skeleton ( in, placed.prim );
	shape_values joints;
	shape_values weights;
	usd_value names;
	usd_value listed;
	usd_value binds;
	usd_value bind;
	usd_value wide;
	stock::list < int32_t > joint_of;
	model_skin bones;
	bool loose = false;

	if ( !skeleton || !stage_rest ( in.from, from, stock::text ( "primvars:skel:jointIndices" ), joints.values ) || !stage_rest ( in.from, from, stock::text ( "primvars:skel:jointWeights" ), weights.values ) )
		return true;

	const stage_prim& held = in.from.prims [ skeleton->prim ];

	if ( !stage_rest ( in.from, held, stock::text ( "joints" ), names ) || !stage_rest ( in.from, held, stock::text ( "bindTransforms" ), binds ) || names.words.empty ( ) || binds.numbers.count ( ) != names.words.count ( ) * 16 )
		return true;

	int32_t each = stage_meta ( in.from, from, stock::text ( "primvars:skel:jointIndices" ), "elementSize", wide ) && wide.numbers.count ( ) == 1 ? stock::clamp ( stock::to_int32 ( wide.numbers [ 0 ] ), 1, 65536 ) : 1;
	bool whole = stage_meta_word ( in.from, from, stock::text ( "primvars:skel:jointIndices" ), "interpolation" ) == "constant";
	int64_t needed = static_cast < int64_t > ( whole ? 1 : points ) * each;

	if ( joints.values.numbers.count ( ) < needed || weights.values.numbers.count ( ) < needed ) {

		why = stock::writer ( ).add ( from.path ).add ( " has fewer joint weights than its points need" ).take ( );

		return false;

	}

	if ( !stage_work ( in.from, points * static_cast < int64_t > ( each ), why ) )
		return false;

	if ( stage_rest ( in.from, from, stock::text ( "primvars:skel:geomBindTransform" ), bind ) && bind.numbers.count ( ) == 16 )
		made.bind = scene_matrix ( bind.numbers.data ( ) );

	stage_rest ( in.from, from, stock::text ( "skel:joints" ), listed );

	for ( int32_t i = 0; i < names.words.count ( ); i++ ) {

		stock::matrix4 back;

		if ( !stock::invert ( scene_matrix ( binds.numbers.data ( ) + i * 16 ), back ) )
			back = stock::matrix4 ( );

		bones.joints.push ( skeleton->first_joint + i );
		bones.inverse_binds.push ( scene_to_lathe ( in, back ) );

	}

	for ( const stock::text& one : listed.words )
		joint_of.push ( names.words.find ( one ) );

	made.points.fill ( points, bound_weights ( ) );

	for ( int32_t p = 0; p < points; p++ ) {

		for ( int32_t k = 0; k < each; k++ ) {

			int32_t at = ( whole ? 0 : p * each ) + k;
			int32_t joint = stock::to_int32 ( joints.values.numbers [ at ] );
			float weight = fixture_real ( weights.values.numbers [ at ], 0.0f );

			if ( !joint_of.empty ( ) )
				joint = joint >= 0 && joint < joint_of.count ( ) ? joint_of [ joint ] : -1;

			if ( joint >= 0 && joint < names.words.count ( ) && weight > 0.0f )
				binding_add ( made.points [ p ], joint, weight );

		}

		loose = loose || made.points [ p ].count == 0;

	}

	if ( loose ) {

		for ( bound_weights& one : made.points )
			if ( one.count == 0 )
				binding_add ( one, bones.joints.count ( ), 1.0f );

		bones.joints.push ( skeleton->node );
		bones.inverse_binds.push ( stock::matrix4 ( ) );

	}

	made.skin = out.skins.count ( );
	out.skins.push ( stock::move ( bones ) );

	return true;

}

bool models::shapes_morphs ( usd_scene& in, scene_placed& placed, int32_t base, const stock::matrix4& at, bool bound, model& out, stock::text& why ) {

	const stage_prim& from = in.from.prims [ placed.prim ];
	stock::list < int32_t > point_of = in.shape.point_of;
	stock::list < stock::text > targets;
	stock::matrix3 straight = stock::transpose ( stock::upper ( at ) );
	stock::matrix3 turning;
	usd_value names;

	stage_targets ( in.from, from, stock::text ( "skel:blendShapeTargets" ), false, targets );

	if ( !stage_rest ( in.from, from, stock::text ( "skel:blendShapes" ), names ) || names.words.count ( ) != targets.count ( ) )
		return true;

	if ( targets.count ( ) > MODEL_MORPHS_MOST ) {

		why = stock::writer ( ).add ( from.path ).add ( " has more than " ).number ( MODEL_MORPHS_MOST ).add ( " blend shapes" ).take ( );

		return false;

	}

	if ( !stock::normal_matrix ( at, turning ) )
		turning = stock::upper ( at );

	for ( int32_t i = 0; i < targets.count ( ); i++ ) {

		int32_t prim = stage_prim_at ( in.from, targets [ i ] );
		usd_value offsets;
		usd_value bends;
		usd_value which;
		stock::list < stock::vector3 > moved;
		stock::list < stock::vector3 > bent;
		model_morph made;

		moved.fill ( in.shape.positions.count ( ) / 3, stock::vector3 { 0.0f, 0.0f, 0.0f } );

		if ( !stage_work ( in.from, moved.count ( ) + point_of.count ( ) * 3ll, why ) )
			return false;

		if ( prim >= 0 && stage_rest ( in.from, in.from.prims [ prim ], stock::text ( "offsets" ), offsets ) ) {

			bool some = stage_rest ( in.from, in.from.prims [ prim ], stock::text ( "pointIndices" ), which ) && !which.numbers.empty ( );

			if ( stage_rest ( in.from, in.from.prims [ prim ], stock::text ( "normalOffsets" ), bends ) && bends.numbers.count ( ) == offsets.numbers.count ( ) )
				bent.fill ( moved.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );

			for ( int32_t k = 0; k * 3 + 2 < offsets.numbers.count ( ) && ( !some || k < which.numbers.count ( ) ); k++ ) {

				int32_t point = some ? stock::to_int32 ( which.numbers [ k ] ) : k;

				if ( point < 0 || point >= moved.count ( ) )
					continue;

				moved [ point ] = { fixture_real ( offsets.numbers [ k * 3 ], 0.0f ), fixture_real ( offsets.numbers [ k * 3 + 1 ], 0.0f ), fixture_real ( offsets.numbers [ k * 3 + 2 ], 0.0f ) };

				if ( !bent.empty ( ) )
					bent [ point ] = { fixture_real ( bends.numbers [ k * 3 ], 0.0f ), fixture_real ( bends.numbers [ k * 3 + 1 ], 0.0f ), fixture_real ( bends.numbers [ k * 3 + 2 ], 0.0f ) };

			}

		}

		made.node = placed.node;
		made.target = i;
		made.first_vertex = base;
		made.count = point_of.count ( );
		made.bound = bound;
		made.positions.reserve ( made.count * 3 );

		for ( int32_t point : point_of ) {

			stock::vector3 offset = stock::transform_vector ( at, moved [ point ] );
			const float parts [ 3 ] = { offset.x, offset.y, offset.z };

			made.positions.add ( parts, 3 );

		}

		for ( int32_t v = 0; !bent.empty ( ) && v < made.count; v++ ) {

			const float* normal = out.vertices [ base + v ].normal;
			stock::vector3 bend = model_bend ( turning, stock::normalize ( straight * stock::vector3 { normal [ 0 ], normal [ 1 ], normal [ 2 ] } ), bent [ point_of [ v ] ] );
			const float parts [ 3 ] = { bend.x, bend.y, bend.z };

			made.normals.add ( parts, 3 );

		}

		out.nodes [ placed.node ].morph_names.push ( names.words [ i ] );
		out.nodes [ placed.node ].weights.push ( 0.0f );

		if ( made.count > 0 )
			out.morphs.push ( stock::move ( made ) );

	}

	placed.shapes = targets.count ( );

	return true;

}

bool models::shapes_build ( usd_scene& in, const scene_placed& placed, model& out, stock::text& why ) {

	stock::text type = in.from.prims [ placed.prim ].type;
	bool mesh = type == "Mesh";
	binding held;

	bool strands = curves_are ( type );
	bool patch = type == "NurbsPatch";

	if ( !mesh && !strands && !patch && type != "Cube" && type != "Sphere" && type != "Cylinder" && type != "Cone" && type != "Capsule" && type != "Plane" )
		return true;

	shapes_clear ( in );

	if ( strands && !curves_build ( in, placed.prim, out, why ) )
		return false;

	if ( patch && !patches_build ( in, placed.prim, out, why ) )
		return false;

	if ( mesh && ( !shapes_faces ( in, placed.prim, out, why ) || !shapes_skin ( in, placed, in.shape.positions.count ( ) / 3, out, held, why ) ) )
		return false;

	if ( !mesh && !strands && !patch )
		shapes_solid ( in, placed.prim, out );

	int32_t base = out.vertices.count ( );
	int32_t first_index = out.indices.count ( );
	bool bound = held.skin >= 0;
	stock::matrix4 at = bound ? in.turn * held.bind : out.nodes [ placed.node ].rest_world * in.turn;
	bool over = stage_word ( in.from, in.from.prims [ placed.prim ], stock::text ( "orientation" ) ) == "leftHanded";

	if ( !gather_build ( in.shape, in.from.folder, placed.node, held.skin, out, why ) )
		return false;

	if ( ( stock::determinant ( at ) < 0.0f ) != over )
		gather_turn_over ( out, first_index );

	model_place ( out, base, at );

	if ( bound )
		binding_apply ( out, base, in.shape.point_of, held );

	for ( scene_placed& one : in.placed )
		if ( mesh && one.node == placed.node )
			return shapes_morphs ( in, one, base, at, bound, out, why );

	return true;

}