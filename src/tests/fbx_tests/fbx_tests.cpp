#include "tests/fbx_tests/fbx_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/fixtures_tests/fixtures_tests.h"
#include "content/kinds/kinds.h"
#include "models/fbx/layers/layers.h"
#include "models/fbx/nodes/nodes.h"
#include "models/fbx/reading/reading.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/listing/listing.h"

int32_t tests::fbx_mesh_add ( fbx_out& tree, int64_t id, const char* name, const double* points, int32_t point_count, const int64_t* corners, int32_t corner_count ) {

	int32_t made = fbx_out_object ( tree, "Geometry", id, name, "Geometry", "Mesh" );

	fbx_out_leaf_reals ( tree, made, "Vertices", points, point_count * 3 );
	fbx_out_leaf_wholes ( tree, made, "PolygonVertexIndex", corners, corner_count, 'i' );

	return made;

}

int32_t tests::fbx_layer_add ( fbx_out& tree, int32_t geometry, const char* layer, int64_t number, const char* mapping, const char* reference, const char* data, const double* values, int32_t count, const char* index, const int64_t* indexes, int32_t index_count ) {

	int32_t made = fbx_out_add ( tree, geometry, layer );

	fbx_out_whole ( tree, made, number, 'I' );
	fbx_out_leaf_whole ( tree, made, "Version", 101 );
	fbx_out_leaf_text ( tree, made, "MappingInformationType", mapping );
	fbx_out_leaf_text ( tree, made, "ReferenceInformationType", reference );
	fbx_out_leaf_reals ( tree, made, data, values, count );

	if ( index )
		fbx_out_leaf_wholes ( tree, made, index, indexes, index_count, 'i' );

	return made;

}

void tests::fbx_slots_add ( fbx_out& tree, int32_t geometry, const char* mapping, const int64_t* slots, int32_t count ) {

	int32_t made = fbx_out_add ( tree, geometry, "LayerElementMaterial" );

	fbx_out_whole ( tree, made, 0, 'I' );
	fbx_out_leaf_text ( tree, made, "MappingInformationType", mapping );
	fbx_out_leaf_text ( tree, made, "ReferenceInformationType", "IndexToDirect" );
	fbx_out_leaf_wholes ( tree, made, "Materials", slots, count, 'i' );

}

int32_t tests::fbx_model_add ( fbx_out& tree, int64_t id, const char* name, const char* kind, int64_t parent ) {

	int32_t made = fbx_out_object ( tree, "Model", id, name, "Model", kind );

	fbx_out_leaf_whole ( tree, made, "Version", 232 );
	fbx_out_link ( tree, id, parent, nullptr );

	return made;

}

int32_t tests::fbx_curve_add ( fbx_out& tree, int64_t id, int64_t holder, const char* part, const int64_t* times, const double* values, int32_t keys, int64_t flags ) {

	int32_t made = fbx_out_object ( tree, "AnimationCurve", id, "", "AnimCurve", "" );
	const int64_t flag_list [ 1 ] = { flags };
	const int64_t refs [ 1 ] = { keys };
	const double data [ 4 ] = { 0.0, 0.0, 0.0, 0.0 };

	fbx_out_real ( tree, fbx_out_add ( tree, made, "Default" ), values [ 0 ] );
	fbx_out_leaf_whole ( tree, made, "KeyVer", 4008 );
	fbx_out_leaf_wholes ( tree, made, "KeyTime", times, keys, 'l' );
	fbx_out_reals ( tree, fbx_out_add ( tree, made, "KeyValueFloat" ), values, keys, 'f' );
	fbx_out_leaf_wholes ( tree, made, "KeyAttrFlags", flag_list, 1, 'i' );
	fbx_out_reals ( tree, fbx_out_add ( tree, made, "KeyAttrDataFloat" ), data, 4, 'f' );
	fbx_out_leaf_wholes ( tree, made, "KeyAttrRefCount", refs, 1, 'i' );
	fbx_out_link ( tree, id, holder, part );

	return made;

}

bool tests::fbx_tree_read ( const fbx_out& tree, int32_t version, bool ascii, const stock::text& folder, models::model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( ascii )
		fbx_out_ascii ( tree, version, bytes );
	else
		fbx_out_binary ( tree, version, bytes );

	return models::fbx_read ( bytes.data ( ), bytes.count ( ), folder, out, why );

}

bool tests::fbx_near ( const float* got, float x, float y, float z ) {

	return stock::abs ( got [ 0 ] - x ) < 0.001f && stock::abs ( got [ 1 ] - y ) < 0.001f && stock::abs ( got [ 2 ] - z ) < 0.001f;

}

bool tests::fbx_same_models ( const models::model& a, const models::model& b ) {

	if ( a.vertices.count ( ) != b.vertices.count ( ) || a.indices.count ( ) != b.indices.count ( ) || a.parts.count ( ) != b.parts.count ( ) || a.nodes.count ( ) != b.nodes.count ( ) || a.clips.count ( ) != b.clips.count ( ) || a.skins.count ( ) != b.skins.count ( ) || a.images.count ( ) != b.images.count ( ) )
		return false;

	for ( int32_t v = 0; v < a.vertices.count ( ); v++ ) {

		const models::model_vertex& one = a.vertices [ v ];
		const models::model_vertex& two = b.vertices [ v ];

		if ( !fbx_near ( one.position, two.position [ 0 ], two.position [ 1 ], two.position [ 2 ] ) || !fbx_near ( one.normal, two.normal [ 0 ], two.normal [ 1 ], two.normal [ 2 ] ) || !fbx_near ( one.tangent, two.tangent [ 0 ], two.tangent [ 1 ], two.tangent [ 2 ] ) )
			return false;

		if ( stock::abs ( one.uv [ 0 ] - two.uv [ 0 ] ) > 0.00001f || stock::abs ( one.uv [ 1 ] - two.uv [ 1 ] ) > 0.00001f || one.tangent [ 3 ] != two.tangent [ 3 ] )
			return false;

	}

	for ( int32_t i = 0; i < a.indices.count ( ); i++ )
		if ( a.indices [ i ] != b.indices [ i ] )
			return false;

	for ( int32_t p = 0; p < a.parts.count ( ); p++ ) {

		const models::model_part& one = a.parts [ p ];
		const models::model_part& two = b.parts [ p ];

		if ( one.first_index != two.first_index || one.index_count != two.index_count || one.material != two.material || one.node != two.node || one.skin != two.skin || one.image != two.image || one.bumps != two.bumps )
			return false;

		if ( !fbx_near ( one.color, two.color [ 0 ], two.color [ 1 ], two.color [ 2 ] ) || stock::abs ( one.color [ 3 ] - two.color [ 3 ] ) > 0.0001f || stock::abs ( one.rough - two.rough ) > 0.0001f || stock::abs ( one.metal - two.metal ) > 0.0001f || !fbx_near ( one.glow, two.glow [ 0 ], two.glow [ 1 ], two.glow [ 2 ] ) )
			return false;

	}

	for ( int32_t n = 0; n < a.nodes.count ( ); n++ ) {

		const stock::vector4& one = a.nodes [ n ].rest_world.columns [ 3 ];
		const stock::vector4& two = b.nodes [ n ].rest_world.columns [ 3 ];
		float spot [ 3 ] = { one.x, one.y, one.z };

		if ( a.nodes [ n ].name != b.nodes [ n ].name || a.nodes [ n ].parent != b.nodes [ n ].parent || !fbx_near ( spot, two.x, two.y, two.z ) )
			return false;

	}

	for ( int32_t c = 0; c < a.clips.count ( ); c++ ) {

		if ( a.clips [ c ].name != b.clips [ c ].name || a.clips [ c ].channels.count ( ) != b.clips [ c ].channels.count ( ) || stock::abs ( a.clips [ c ].length - b.clips [ c ].length ) > 0.0001f )
			return false;

		for ( int32_t k = 0; k < a.clips [ c ].channels.count ( ); k++ )
			if ( a.clips [ c ].channels [ k ].times.count ( ) != b.clips [ c ].channels [ k ].times.count ( ) || a.clips [ c ].channels [ k ].node != b.clips [ c ].channels [ k ].node )
				return false;

	}

	for ( int32_t i = 0; i < a.images.count ( ); i++ )
		if ( a.images [ i ].name != b.images [ i ].name || a.images [ i ].bytes.count ( ) != b.images [ i ].bytes.count ( ) || !stock::bytes_equal ( a.images [ i ].bytes.data ( ), b.images [ i ].bytes.data ( ), a.images [ i ].bytes.count ( ) ) )
			return false;

	return true;

}

int32_t tests::fbx_vertex_at ( const models::model& made, float x, float y, float z, int32_t skip ) {

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		if ( !fbx_near ( made.vertices [ v ].position, x, y, z ) )
			continue;

		if ( skip == 0 )
			return v;

		skip--;

	}

	return -1;

}

bool tests::fbx_winding_agrees ( const models::model& made, int32_t first_index ) {

	for ( int32_t i = first_index; i + 2 < made.indices.count ( ); i += 3 ) {

		const float* a = made.vertices [ static_cast < int32_t > ( made.indices [ i ] ) ].position;
		const float* b = made.vertices [ static_cast < int32_t > ( made.indices [ i + 1 ] ) ].position;
		const float* c = made.vertices [ static_cast < int32_t > ( made.indices [ i + 2 ] ) ].position;
		const float* n = made.vertices [ static_cast < int32_t > ( made.indices [ i ] ) ].normal;
		stock::vector3 facing = stock::cross ( stock::vector3 { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] }, stock::vector3 { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] } );

		if ( facing.x * n [ 0 ] + facing.y * n [ 1 ] + facing.z * n [ 2 ] <= 0.0f )
			return false;

	}

	return true;

}

int32_t tests::fbx_part_of ( const models::model& made, const char* node ) {

	for ( int32_t p = 0; p < made.parts.count ( ); p++ )
		if ( made.parts [ p ].node >= 0 && made.parts [ p ].node < made.nodes.count ( ) && made.nodes [ made.parts [ p ].node ].name == node )
			return p;

	return -1;

}

void tests::fbx_cube_tree ( fbx_out& tree, int32_t version, bool broken ) {

	const double points [ 24 ] = { -1.0, -1.0, -1.0, 1.0, -1.0, -1.0, 1.0, 1.0, -1.0, -1.0, 1.0, -1.0, -1.0, -1.0, 1.0, 1.0, -1.0, 1.0, 1.0, 1.0, 1.0, -1.0, 1.0, 1.0 };
	const double faces [ 18 ] = { 0.0, 0.0, 1.0, 0.0, 0.0, -1.0, 1.0, 0.0, 0.0, -1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, -1.0, 0.0 };
	const double places [ 8 ] = { 0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0 };
	const int64_t slots [ 6 ] = { 0, 1, 0, 1, 0, 1 };
	int64_t corners [ 24 ] = { 4, 5, 6, -8, 1, 0, 3, -3, 5, 1, 2, -7, 0, 4, 7, -4, 7, 6, 2, -4, 0, 1, 5, -5 };
	int64_t place_index [ 24 ] = { };
	double normals [ 72 ] = { };
	double other [ 48 ] = { };

	for ( int32_t c = 0; c < 24; c++ ) {

		place_index [ c ] = c % 4;
		other [ c * 2 ] = 0.5;
		other [ c * 2 + 1 ] = 0.5;

		for ( int32_t a = 0; a < 3; a++ )
			normals [ c * 3 + a ] = faces [ ( c / 4 ) * 3 + a ];

	}

	if ( broken )
		corners [ 1 ] = 9;

	fbx_out_start ( tree, version );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 100.0 );

	int32_t look = fbx_out_template ( tree, "Material", "FbxSurfacePhong" );

	fbx_out_vector ( tree, look, "DiffuseColor", 0.8, 0.8, 0.8 );
	fbx_out_number ( tree, look, "ReflectionFactor", 0.75 );

	int32_t shape = fbx_mesh_add ( tree, 100, "BoxShape", points, 8, corners, 24 );

	fbx_layer_add ( tree, shape, "LayerElementUV", 1, "ByPolygonVertex", "Direct", "UV", other, 48, nullptr, nullptr, 0 );
	fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "ByPolygonVertex", "Direct", "Normals", normals, 72, nullptr, nullptr, 0 );
	fbx_layer_add ( tree, shape, "LayerElementUV", 0, "ByPolygonVertex", "IndexToDirect", "UV", places, 8, "UVIndex", place_index, 24 );
	fbx_slots_add ( tree, shape, "ByPolygon", slots, 6 );

	int32_t box = fbx_model_add ( tree, 101, "Box", "Mesh", 0 );

	fbx_out_vector ( tree, fbx_out_properties ( tree, box ), "Lcl Translation", 0.0, 1.0, 0.0 );
	fbx_out_link ( tree, 100, 101, nullptr );

	int32_t red = fbx_out_object ( tree, "Material", 102, "Red", "Material", "" );
	int32_t blue = fbx_out_object ( tree, "Material", 103, "Blue", "Material", "" );
	int32_t shine = fbx_out_properties ( tree, blue );

	fbx_out_leaf_text ( tree, red, "ShadingModel", "lambert" );
	fbx_out_vector ( tree, fbx_out_properties ( tree, red ), "DiffuseColor", 1.0, 0.0, 0.0 );
	fbx_out_leaf_text ( tree, blue, "ShadingModel", "phong" );
	fbx_out_vector ( tree, shine, "DiffuseColor", 0.0, 0.0, 1.0 );
	fbx_out_number ( tree, shine, "DiffuseFactor", 0.5 );
	fbx_out_number ( tree, shine, "ShininessExponent", 64.0 );
	fbx_out_number ( tree, shine, "Opacity", 0.25 );
	fbx_out_vector ( tree, shine, "EmissiveColor", 0.0, 1.0, 0.0 );
	fbx_out_number ( tree, shine, "EmissiveFactor", 2.0 );
	fbx_out_vector ( tree, shine, "ReflectionColor", 1.0, 1.0, 1.0 );
	fbx_out_link ( tree, 102, 101, nullptr );
	fbx_out_link ( tree, 103, 101, nullptr );

}

void tests::fbx_strip_tree ( fbx_out& tree, int32_t variant ) {

	const double points [ 18 ] = { 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 0.0, 2.0, 0.0, 0.0, 2.0, 1.0, 0.0 };
	const int64_t corners [ 8 ] = { 0, 1, 2, -4, 1, 4, 5, -3 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 100.0 );

	int32_t shape = fbx_mesh_add ( tree, 200, "StripShape", points, 6, corners, 8 );

	fbx_model_add ( tree, 201, "Strip", "Mesh", 0 );
	fbx_out_link ( tree, 200, 201, nullptr );

	if ( variant == 0 ) {

		double normals [ 18 ] = { };
		double places [ 16 ] = { };

		for ( int32_t p = 0; p < 6; p++ ) {

			normals [ p * 3 ] = p / 10.0;
			normals [ p * 3 + 2 ] = 1.0;

		}

		for ( int32_t c = 0; c < 8; c++ ) {

			places [ c * 2 ] = c / 8.0;
			places [ c * 2 + 1 ] = c / 16.0;

		}

		fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "ByVertice", "Direct", "Normals", normals, 18, nullptr, nullptr, 0 );
		fbx_layer_add ( tree, shape, "LayerElementUV", 0, "ByPolygonVertex", "Direct", "UV", places, 16, nullptr, nullptr, 0 );

	} else if ( variant == 1 ) {

		const double normals [ 3 ] = { 0.0, 0.0, 1.0 };
		const double places [ 4 ] = { 0.25, 0.75, 0.5, 0.5 };
		const int64_t place_index [ 6 ] = { 0, 1, 0, 1, 0, 1 };

		fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "AllSame", "Direct", "Normals", normals, 3, nullptr, nullptr, 0 );
		fbx_layer_add ( tree, shape, "LayerElementUV", 0, "ByVertex", "IndexToDirect", "UV", places, 4, "UVIndex", place_index, 6 );

	} else if ( variant == 2 ) {

		const double normals [ 6 ] = { 0.0, 0.0, 1.0, 0.0, 0.0, -1.0 };
		const double places [ 4 ] = { 0.1, 0.2, 0.3, 0.4 };
		const int64_t place_index [ 8 ] = { 0, 1, 0, 1, -1, 0, 1, 0 };

		fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "ByPolygon", "Direct", "Normals", normals, 6, nullptr, nullptr, 0 );
		fbx_layer_add ( tree, shape, "LayerElementUV", 0, "ByPolygonVertex", "IndexToDirect", "UV", places, 4, "UVIndex", place_index, 8 );

	} else {

		const double normals [ 3 ] = { 0.0, 0.0, 1.0 };
		const int64_t normal_index [ 8 ] = { 0, 0, 0, 0, 0, 0, 0, 0 };
		double places [ 16 ] = { };
		double along [ 24 ] = { };
		double across [ 24 ] = { };

		for ( int32_t c = 0; c < 8; c++ ) {

			int64_t point = corners [ c ] < 0 ? ~corners [ c ] : corners [ c ];

			places [ c * 2 ] = points [ point * 3 ] / 2.0;
			places [ c * 2 + 1 ] = points [ point * 3 + 1 ];
			along [ c * 3 ] = 1.0;
			across [ c * 3 + 1 ] = 1.0;

		}

		fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "ByPolygonVertex", "IndexToDirect", "Normals", normals, 3, "NormalsIndex", normal_index, 8 );
		fbx_layer_add ( tree, shape, "LayerElementUV", 0, "ByPolygonVertex", "Direct", "UV", places, 16, nullptr, nullptr, 0 );

		if ( variant == 3 ) {

			fbx_layer_add ( tree, shape, "LayerElementTangent", 0, "ByPolygonVertex", "Direct", "Tangents", along, 24, nullptr, nullptr, 0 );
			fbx_layer_add ( tree, shape, "LayerElementBinormal", 0, "ByPolygonVertex", "Direct", "Binormals", across, 24, nullptr, nullptr, 0 );

		}

	}

}

void tests::fbx_axes_tree ( fbx_out& tree, int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit ) {

	const double points [ 9 ] = { 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0, 0.0, 100.0 };
	const int64_t corners [ 3 ] = { 0, 1, -3 };
	const double normals [ 9 ] = { 0.0, -1.0, 0.0, 0.0, -1.0, 0.0, 0.0, -1.0, 0.0 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, up, up_sign, front, front_sign, coord, coord_sign, unit );

	int32_t shape = fbx_mesh_add ( tree, 300, "TriShape", points, 3, corners, 3 );

	fbx_layer_add ( tree, shape, "LayerElementNormal", 0, "ByPolygonVertex", "Direct", "Normals", normals, 9, nullptr, nullptr, 0 );
	fbx_model_add ( tree, 301, "Tri", "Mesh", 0 );
	fbx_out_link ( tree, 300, 301, nullptr );
	fbx_out_vector ( tree, fbx_out_properties ( tree, fbx_model_add ( tree, 302, "Marker", "Null", 0 ) ), "Lcl Translation", 0.0, 0.0, 200.0 );

}

void tests::fbx_nodes_tree ( fbx_out& tree ) {

	const double points [ 9 ] = { 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0 };
	const int64_t corners [ 3 ] = { 0, 1, -3 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 100.0 );
	fbx_mesh_add ( tree, 400, "Shared", points, 3, corners, 3 );

	int32_t root = fbx_out_properties ( tree, fbx_model_add ( tree, 401, "Root", "Null", 0 ) );
	int32_t child = fbx_out_properties ( tree, fbx_model_add ( tree, 402, "Child", "Null", 401 ) );
	int32_t pivot = fbx_out_properties ( tree, fbx_model_add ( tree, 403, "Pivot", "Mesh", 0 ) );
	int32_t ordered = fbx_out_properties ( tree, fbx_model_add ( tree, 404, "Ordered", "Mesh", 0 ) );
	int32_t pre = fbx_out_properties ( tree, fbx_model_add ( tree, 405, "Pre", "Mesh", 0 ) );
	int32_t inactive = fbx_out_properties ( tree, fbx_model_add ( tree, 406, "Inactive", "Mesh", 0 ) );
	int32_t shaped = fbx_out_properties ( tree, fbx_model_add ( tree, 407, "Shaped", "Mesh", 0 ) );
	int32_t below = fbx_out_properties ( tree, fbx_model_add ( tree, 408, "Below", "Null", 407 ) );

	fbx_out_vector ( tree, root, "Lcl Translation", 1.0, 0.0, 0.0 );
	fbx_out_vector ( tree, root, "Lcl Rotation", 0.0, 90.0, 0.0 );
	fbx_out_vector ( tree, child, "Lcl Translation", 0.0, 0.0, 1.0 );
	fbx_out_vector ( tree, pivot, "RotationPivot", 1.0, 0.0, 0.0 );
	fbx_out_vector ( tree, pivot, "Lcl Rotation", 0.0, 0.0, 90.0 );
	fbx_out_integer ( tree, ordered, "RotationActive", 1 );
	fbx_out_integer ( tree, ordered, "RotationOrder", 5 );
	fbx_out_vector ( tree, ordered, "Lcl Rotation", 90.0, 0.0, 90.0 );
	fbx_out_vector ( tree, ordered, "Lcl Translation", 0.0, 5.0, 0.0 );
	fbx_out_integer ( tree, pre, "RotationActive", 1 );
	fbx_out_vector ( tree, pre, "PreRotation", 0.0, 0.0, 90.0 );
	fbx_out_vector ( tree, pre, "Lcl Translation", 0.0, 0.0, 5.0 );
	fbx_out_integer ( tree, inactive, "RotationActive", 0 );
	fbx_out_vector ( tree, inactive, "PreRotation", 0.0, 0.0, 90.0 );
	fbx_out_vector ( tree, inactive, "Lcl Translation", 0.0, 0.0, 10.0 );
	fbx_out_vector ( tree, shaped, "GeometricTranslation", 0.0, 3.0, 0.0 );
	fbx_out_vector ( tree, shaped, "Lcl Translation", 0.0, 0.0, -5.0 );
	fbx_out_vector ( tree, below, "Lcl Translation", 1.0, 0.0, 0.0 );

	for ( int64_t model = 403; model <= 407; model++ )
		fbx_out_link ( tree, 400, model, nullptr );

}

void tests::fbx_bend_tree ( fbx_out& tree, int32_t damage ) {

	const double points [ 21 ] = { -0.25, 0.0, 0.0, 0.25, 0.0, 0.0, -0.25, 1.0, 0.0, 0.25, 1.0, 0.0, -0.25, 2.0, 0.0, 0.25, 2.0, 0.0, 0.0, -1.0, 0.0 };
	const int64_t corners [ 11 ] = { 0, 1, 3, -3, 2, 3, 5, -5, 0, 6, -2 };
	const double same [ 16 ] = { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 };
	const double down [ 16 ] = { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, -1.0, 0.0, 1.0 };
	const double up [ 16 ] = { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 1.0 };
	const int64_t lower_points [ 4 ] = { 0, 1, 2, 3 };
	const double lower_weights [ 4 ] = { 1.0, 1.0, 0.5, 0.5 };
	const int64_t upper_points [ 4 ] = { 2, 3, 4, damage == 1 ? 9 : 5 };
	const double upper_weights [ 4 ] = { 0.5, 0.5, 1.0, 1.0 };
	const int64_t two_times [ 2 ] = { damage == 2 ? FBX_TESTS_SECOND : 0, damage == 2 ? 0 : FBX_TESTS_SECOND };
	const int64_t three_times [ 3 ] = { 0, FBX_TESTS_SECOND / 2, FBX_TESTS_SECOND };
	const double turned [ 2 ] = { 0.0, 90.0 };
	const double lifted [ 3 ] = { 0.0, 1.0, 2.0 };
	const char* names [ 3 ] = { "Bend", "Wave", "Snap" };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 100.0 );
	fbx_mesh_add ( tree, 500, "StripShape", points, 7, corners, 11 );
	fbx_model_add ( tree, 501, "Strip", "Mesh", 0 );
	fbx_out_link ( tree, 500, 501, nullptr );
	fbx_model_add ( tree, 502, "Lower", "LimbNode", 0 );
	fbx_out_vector ( tree, fbx_out_properties ( tree, fbx_model_add ( tree, 503, "Upper", "LimbNode", 502 ) ), "Lcl Translation", 0.0, 1.0, 0.0 );
	fbx_out_object ( tree, "Deformer", 504, "Rig", "Deformer", "Skin" );
	fbx_out_link ( tree, 504, 500, nullptr );

	int32_t lower = fbx_out_object ( tree, "Deformer", 505, "Lower", "SubDeformer", "Cluster" );
	int32_t upper = fbx_out_object ( tree, "Deformer", 506, "Upper", "SubDeformer", "Cluster" );

	fbx_out_leaf_wholes ( tree, lower, "Indexes", lower_points, 4, 'i' );
	fbx_out_leaf_reals ( tree, lower, "Weights", lower_weights, 4 );
	fbx_out_leaf_reals ( tree, lower, "Transform", same, 16 );
	fbx_out_leaf_reals ( tree, lower, "TransformLink", same, 16 );
	fbx_out_leaf_wholes ( tree, upper, "Indexes", upper_points, 4, 'i' );
	fbx_out_leaf_reals ( tree, upper, "Weights", upper_weights, damage == 3 ? 3 : 4 );
	fbx_out_leaf_reals ( tree, upper, "Transform", down, 16 );
	fbx_out_leaf_reals ( tree, upper, "TransformLink", up, 16 );
	fbx_out_link ( tree, 505, 504, nullptr );
	fbx_out_link ( tree, 502, 505, nullptr );
	fbx_out_link ( tree, 506, 504, nullptr );
	fbx_out_link ( tree, 503, 506, nullptr );

	for ( int32_t s = 0; s < 3; s++ ) {

		int64_t stack = 510 + s * 10;
		int32_t properties = fbx_out_properties ( tree, fbx_out_object ( tree, "AnimationStack", stack, names [ s ], "AnimStack", "" ) );
		int32_t holder = fbx_out_properties ( tree, fbx_out_object ( tree, "AnimationCurveNode", stack + 2, s == 2 ? "T" : "R", "AnimCurveNode", "" ) );

		fbx_out_time ( tree, properties, "LocalStart", 0 );
		fbx_out_time ( tree, properties, "LocalStop", FBX_TESTS_SECOND );
		fbx_out_object ( tree, "AnimationLayer", stack + 1, "BaseLayer", "AnimLayer", "" );
		fbx_out_link ( tree, stack + 1, stack, nullptr );
		fbx_out_number ( tree, holder, "d|X", 0.0 );
		fbx_out_number ( tree, holder, "d|Y", 0.0 );
		fbx_out_number ( tree, holder, "d|Z", 0.0 );
		fbx_out_link ( tree, stack + 2, stack + 1, nullptr );
		fbx_out_link ( tree, stack + 2, s == 2 ? 502 : 503, s == 2 ? "Lcl Translation" : "Lcl Rotation" );

		if ( s == 2 )
			fbx_curve_add ( tree, stack + 3, stack + 2, "d|Y", three_times, lifted, 3, 2 );
		else
			fbx_curve_add ( tree, stack + 3, stack + 2, "d|X", two_times, turned, 2, s == 0 ? 4 : 8 );

	}

}

void tests::fbx_shapes_tree ( fbx_out& tree, bool broken ) {

	const double points [ 12 ] = { 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0, 100.0, 100.0, 0.0 };
	const int64_t corners [ 4 ] = { 0, 1, 3, -3 };
	const double facing [ 3 ] = { 0.0, 0.0, 1.0 };
	const int64_t moved [ 3 ] [ 2 ] = { { 1, broken ? 4 : 3 }, { 2, 2 }, { 2, 3 } };
	const double places [ 3 ] [ 6 ] = { { 0.0, 0.0, 10.0, 0.0, 0.0, 20.0 }, { 0.0, 50.0, 0.0, 0.0, 50.0, 0.0 }, { 0.0, 0.0, 80.0, 0.0, 0.0, 80.0 } };
	const double turned [ 6 ] = { 1.0, 0.0, 0.0, 1.0, 0.0, -1.0 };
	const double still [ 6 ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
	const double full_one [ 1 ] = { 100.0 };
	const double full_two [ 2 ] = { 40.0, 100.0 };
	const char* names [ 3 ] = { "Smile", "OpenHalf", "Open" };
	const int64_t times [ 2 ] = { 0, FBX_TESTS_SECOND };
	const double opened [ 2 ] = { 0.0, 100.0 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 2, 1, 1, -1, 0, 1, 1.0 );

	int32_t mesh = fbx_mesh_add ( tree, 700, "FaceShape", points, 4, corners, 4 );

	fbx_layer_add ( tree, mesh, "LayerElementNormal", 0, "AllSame", "Direct", "Normals", facing, 3, nullptr, nullptr, 0 );
	fbx_model_add ( tree, 701, "Face", "Mesh", 0 );
	fbx_out_link ( tree, 700, 701, nullptr );
	fbx_out_object ( tree, "Deformer", 702, "", "Deformer", "BlendShape" );
	fbx_out_link ( tree, 702, 700, nullptr );

	for ( int32_t c = 0; c < 2; c++ ) {

		int32_t channel = fbx_out_object ( tree, "Deformer", 710 + c, c == 0 ? "Smile" : "Open", "SubDeformer", "BlendShapeChannel" );

		fbx_out_number ( tree, fbx_out_properties ( tree, channel ), "DeformPercent", c == 0 ? 25.0 : 0.0 );
		fbx_out_leaf_reals ( tree, channel, "FullWeights", c == 0 ? full_one : full_two, c == 0 ? 1 : 2 );
		fbx_out_link ( tree, 710 + c, 702, nullptr );

	}

	for ( int32_t s = 0; s < 3; s++ ) {

		int32_t count = s == 1 ? 1 : 2;
		int32_t shape = fbx_out_object ( tree, "Geometry", 720 + s, names [ s ], "Geometry", "Shape" );

		fbx_out_leaf_wholes ( tree, shape, "Indexes", moved [ s ], count, 'i' );
		fbx_out_leaf_reals ( tree, shape, "Vertices", places [ s ], count * 3 );
		fbx_out_leaf_reals ( tree, shape, "Normals", s == 0 ? turned : still, count * 3 );
		fbx_out_link ( tree, 720 + s, s == 0 ? 710 : 711, nullptr );

	}

	fbx_out_object ( tree, "AnimationStack", 730, "Talk", "AnimStack", "" );
	fbx_out_object ( tree, "AnimationLayer", 731, "BaseLayer", "AnimLayer", "" );
	fbx_out_link ( tree, 731, 730, nullptr );
	fbx_out_number ( tree, fbx_out_properties ( tree, fbx_out_object ( tree, "AnimationCurveNode", 732, "DeformPercent", "AnimCurveNode", "" ) ), "d|DeformPercent", 0.0 );
	fbx_out_link ( tree, 732, 731, nullptr );
	fbx_out_link ( tree, 732, 711, "DeformPercent" );
	fbx_curve_add ( tree, 733, 732, "d|DeformPercent", times, opened, 2, 4 );

}

void tests::fbx_layers_tree ( fbx_out& tree, int32_t kind ) {

	const double points [ 9 ] = { 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0 };
	const int64_t corners [ 3 ] = { 0, 1, -3 };
	const int64_t times [ 2 ] = { 0, FBX_TESTS_SECOND };
	const double moved [ 2 ] = { 0.0, 100.0 };
	const double turned [ 2 ] = { 0.0, 90.0 };
	const double grown [ 2 ] = { 4.0, 4.0 };
	const double faded [ 2 ] = { 0.0, 100.0 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 1.0 );
	fbx_mesh_add ( tree, 700, "Flag", points, 3, corners, 3 );
	fbx_model_add ( tree, 701, "Flag", "Mesh", 0 );
	fbx_out_link ( tree, 700, 701, nullptr );
	fbx_out_object ( tree, "AnimationStack", 730, "Fly", "AnimStack", "" );

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t layer = fbx_out_object ( tree, "AnimationLayer", 731 + i, i == 0 ? "Base" : "Above", "AnimLayer", "" );
		int32_t properties = fbx_out_properties ( tree, layer );

		fbx_out_link ( tree, 731 + i, 730, nullptr );

		if ( i == 0 )
			continue;

		fbx_out_number ( tree, properties, "Weight", 50.0 );
		fbx_out_integer ( tree, properties, "BlendMode", kind == FBX_LAYERS_OVER ? 1 : 0 );
		fbx_out_integer ( tree, properties, "Mute", kind == FBX_LAYERS_MUTED ? 1 : 0 );
		fbx_out_integer ( tree, properties, "Solo", kind == FBX_LAYERS_ALONE ? 1 : 0 );
		fbx_out_integer ( tree, properties, "RotationAccumulationMode", kind == FBX_LAYERS_SUMS ? 1 : 0 );
		fbx_out_integer ( tree, properties, "ScaleAccumulationMode", kind == FBX_LAYERS_SUMS ? 1 : 0 );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		int64_t id = 740 + i * 20;

		fbx_out_object ( tree, "AnimationCurveNode", id, "T", "AnimCurveNode", "" );
		fbx_out_link ( tree, id, 731 + i, nullptr );
		fbx_out_link ( tree, id, 701, "Lcl Translation" );
		fbx_curve_add ( tree, id + 1, id, i == 0 ? "d|X" : "d|Y", times, moved, 2, FBX_KEY_LINEAR );
		fbx_out_object ( tree, "AnimationCurveNode", id + 2, "R", "AnimCurveNode", "" );
		fbx_out_link ( tree, id + 2, 731 + i, nullptr );
		fbx_out_link ( tree, id + 2, 701, "Lcl Rotation" );
		fbx_curve_add ( tree, id + 3, id + 2, i == 0 ? "d|X" : "d|Z", times, turned, 2, FBX_KEY_LINEAR );

	}

	fbx_out_object ( tree, "AnimationCurveNode", 764, "S", "AnimCurveNode", "" );
	fbx_out_link ( tree, 764, 732, nullptr );
	fbx_out_link ( tree, 764, 701, "Lcl Scaling" );
	fbx_curve_add ( tree, 765, 764, "d|X", times, grown, 2, FBX_KEY_LINEAR );

	if ( kind != FBX_LAYERS_FADES )
		return;

	fbx_out_object ( tree, "AnimationCurveNode", 770, "Weight", "AnimCurveNode", "" );
	fbx_out_link ( tree, 770, 732, "Weight" );
	fbx_curve_add ( tree, 771, 770, "d|Weight", times, faded, 2, FBX_KEY_LINEAR );

}

void tests::fbx_layers_add_up ( check& report ) {

	const double ends [ 6 ] [ 3 ] = { { 1.0, 0.5, 2.0 }, { 0.5, 0.5, 2.0 }, { 1.0, 0.0, 1.0 }, { 0.0, 0.5, 2.0 }, { 1.0, 0.5, 3.0 }, { 1.0, 1.0, 4.0 } };
	const char* says [ 6 ] = { "a layer above adds its moves, turns and sizes at its weight", "one that replaces is mixed in at its weight", "a muted layer counts for nothing", "a layer alone is the only one heard", "sizes and angles add up when the layer says so", "a layer's weight can move too" };

	for ( int32_t kind = 0; kind < 6; kind++ ) {

		fbx_out tree;
		models::model shape;
		stock::list < stock::matrix4 > deltas;
		stock::text why;

		fbx_layers_tree ( tree, kind );

		if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ) && shape.clips.count ( ) == 1, why.empty ( ) ? "a stack of two layers is one clip" : why.get ( ) ) )
			return;

		models::model_pose ( shape.nodes, &shape.clips [ 0 ], 1.0f, deltas );

		stock::vector3 origin = stock::transform_point ( deltas [ 0 ], { 0.0f, 0.0f, 0.0f } );
		stock::vector3 right = stock::transform_vector ( deltas [ 0 ], { 1.0f, 0.0f, 0.0f } );
		bool placed = stock::abs ( origin.x - ends [ kind ] [ 0 ] ) < 0.0001 && stock::abs ( origin.y - ends [ kind ] [ 1 ] ) < 0.0001;
		bool sized = stock::abs ( stock::length ( right ) - ends [ kind ] [ 2 ] ) < 0.0001;

		report.expect ( placed && sized, says [ kind ] );

		if ( kind != FBX_LAYERS_ADDS && kind != FBX_LAYERS_SUMS )
			continue;

		stock::vector3 facing = stock::normalize ( right );
		float half = 0.70710678f;
		bool turned = kind == FBX_LAYERS_ADDS ? stock::length ( facing - stock::vector3 { half, 0.0f, half } ) < 0.0001f : stock::length ( facing - stock::vector3 { half, half, 0.0f } ) < 0.0001f;

		report.expect ( turned, kind == FBX_LAYERS_ADDS ? "a turn is added in the frame of the turn under it" : "and angles are summed before they turn" );

	}

}

void tests::fbx_degrees_undo_every_order ( check& report ) {

	const double given [ 4 ] [ 3 ] = { { 20.0, -35.0, 75.0 }, { -120.0, 60.0, 10.0 }, { 5.0, 89.9, -170.0 }, { 0.0, 90.0, 40.0 } };
	double worst = 0.0;

	for ( int32_t order = 0; order < 6; order++ )
		for ( int32_t g = 0; g < 4; g++ )
			for ( int32_t shift = 0; shift < 3; shift++ ) {

				double degrees [ 3 ] = { given [ g ] [ shift ], given [ g ] [ ( shift + 1 ) % 3 ], given [ g ] [ ( shift + 2 ) % 3 ] };
				double back [ 3 ] = { };
				stock::matrix4 made = models::fbx_euler ( degrees, order );

				models::fbx_degrees ( made, order, back );

				stock::matrix4 again = models::fbx_euler ( back, order );

				for ( int32_t c = 0; c < 3; c++ )
					worst = stock::max ( worst, static_cast < double > ( stock::length ( stock::vector3 { again.columns [ c ].x - made.columns [ c ].x, again.columns [ c ].y - made.columns [ c ].y, again.columns [ c ].z - made.columns [ c ].z } ) ) );

			}

	report.expect ( worst < 0.0001, "the angles taken from a turn make the same turn, in all six orders and at the poles" );

}

void tests::fbx_textures_tree ( fbx_out& tree, const stock::list < uint8_t >& png ) {

	const double points [ 27 ] = { 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 2.0, 0.0, 0.0, 3.0, 0.0, 0.0, 2.0, 1.0, 0.0, 4.0, 0.0, 0.0, 5.0, 0.0, 0.0, 4.0, 1.0, 0.0 };
	const int64_t corners [ 9 ] = { 0, 1, -3, 3, 4, -6, 6, 7, -9 };
	const int64_t slots [ 3 ] = { 0, 1, 2 };

	fbx_out_start ( tree, 7400 );
	fbx_out_settings ( tree, 1, 1, 2, 1, 0, 1, 100.0 );
	fbx_slots_add ( tree, fbx_mesh_add ( tree, 600, "PlateShape", points, 9, corners, 9 ), "ByPolygon", slots, 3 );
	fbx_model_add ( tree, 601, "Plate", "Mesh", 0 );
	fbx_out_link ( tree, 600, 601, nullptr );
	fbx_out_object ( tree, "Material", 610, "Embedded", "Material", "" );
	fbx_out_object ( tree, "Material", 611, "Beside", "Material", "" );
	fbx_out_object ( tree, "Material", 612, "Named", "Material", "" );

	for ( int64_t material = 610; material <= 612; material++ )
		fbx_out_link ( tree, material, 601, nullptr );

	int32_t base = fbx_out_object ( tree, "Texture", 620, "Base", "Texture", "" );
	int32_t inside = fbx_out_object ( tree, "Video", 621, "Inside", "Video", "Clip" );
	int32_t stone = fbx_out_object ( tree, "Texture", 622, "Stone", "Texture", "" );
	int32_t stone_clip = fbx_out_object ( tree, "Video", 623, "StoneClip", "Video", "Clip" );
	int32_t rock = fbx_out_object ( tree, "Texture", 624, "Rock", "Texture", "" );

	fbx_out_leaf_text ( tree, base, "Type", "TextureVideoClip" );
	fbx_out_leaf_text ( tree, inside, "Type", "Clip" );
	fbx_out_leaf_text ( tree, inside, "Filename", "Z:\\gone\\inside.png" );
	fbx_out_leaf_text ( tree, inside, "RelativeFilename", "gone\\inside.png" );
	fbx_out_raw ( tree, fbx_out_add ( tree, inside, "Content" ), png );
	fbx_out_leaf_text ( tree, stone, "FileName", "D:\\somewhere\\maps\\stone.png" );
	fbx_out_leaf_text ( tree, stone, "RelativeFilename", "maps\\stone.png" );
	fbx_out_leaf_text ( tree, stone_clip, "Filename", "D:\\somewhere\\maps\\stone.png" );
	fbx_out_leaf_text ( tree, rock, "FileName", "C:/elsewhere/rock.png" );
	fbx_out_leaf_text ( tree, rock, "RelativeFilename", "missing/rock.png" );
	fbx_out_link ( tree, 620, 610, "DiffuseColor" );
	fbx_out_link ( tree, 621, 620, nullptr );
	fbx_out_link ( tree, 622, 611, "DiffuseColor" );
	fbx_out_link ( tree, 623, 622, nullptr );
	fbx_out_link ( tree, 624, 612, "NormalMap" );

}

void tests::fbx_pose_vertex ( const models::model& made, int32_t clip, float time, int32_t vertex, float* out ) {

	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	models::model_vertex bent;
	const models::model_bind& bind = made.binds [ vertex ];

	models::model_pose ( made.nodes, &made.clips [ clip ], time, deltas );
	models::model_skin_matrices ( made.skins [ bind.skin ], made.nodes, deltas, joints );
	models::model_skin_vertex ( bind, joints, bent );

	for ( int32_t a = 0; a < 3; a++ )
		out [ a ] = bent.position [ a ];

}

void tests::fbx_reads_a_cube_with_two_materials ( check& report ) {

	fbx_out tree;
	models::model shape;
	stock::text why;

	fbx_cube_tree ( tree, 7400, false );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	report.same ( shape.parts.count ( ), 2, "the polygons are kept together by material, one part each, in the order the model names them" );
	report.same ( shape.vertices.count ( ), 24, "corners that share a point, a normal and a place are one vertex, and each face keeps its own normal" );
	report.same ( shape.indices.count ( ), 36, "each quad is split into two triangles" );

	const models::model_part& red = shape.parts [ 0 ];
	const models::model_part& blue = shape.parts [ 1 ];

	report.expect ( red.material == "Red" && red.index_count == 18 && red.color [ 0 ] == 1.0f && red.color [ 1 ] == 0.0f && red.color [ 3 ] == 1.0f && red.rough == 1.0f && red.metal == 0.0f, "a Lambert material gives its diffuse color and no shine" );
	report.expect ( blue.material == "Blue" && blue.index_count == 18 && blue.color [ 2 ] == 0.5f && blue.color [ 3 ] == 0.25f && stock::abs ( blue.rough - 0.2f ) < 0.0001f && blue.metal == 0.75f && blue.glow [ 1 ] == 2.0f, "diffuse color times factor, opacity, shininess as roughness, emissive times factor and the template's reflection factor as metal" );
	report.expect ( shape.nodes.count ( ) == 1 && shape.nodes [ 0 ].name == "Box" && red.node == 0, "the model is a node and its parts follow it" );
	report.expect ( fbx_near ( shape.low, -1.0f, 0.0f, -1.0f ) && fbx_near ( shape.high, 1.0f, 2.0f, 1.0f ), "the points are placed by the model's move" );

	const models::model_vertex& first = shape.vertices [ 0 ];

	report.expect ( fbx_near ( first.position, -1.0f, 0.0f, 1.0f ) && fbx_near ( first.normal, 0.0f, 0.0f, 1.0f ) && first.uv [ 0 ] == 0.0f && first.uv [ 1 ] == 1.0f, "normals come from the file, and texture places from the lowest UV set, flipped to Lathe's top-down v" );
	report.expect ( fbx_winding_agrees ( shape, 0 ), "every triangle winds the way its normals face" );

}

void tests::fbx_reads_every_array_form_the_same ( check& report ) {

	const int32_t versions [ 6 ] = { 7100, 7400, 7500, 7700, 7400, 7700 };
	const bool packed [ 6 ] = { false, true, true, false, false, false };
	const bool ascii [ 6 ] = { false, false, false, false, true, true };
	models::model first;
	bool same = true;
	stock::text why;

	for ( int32_t i = 0; i < 6; i++ ) {

		fbx_out tree;
		models::model shape;

		fbx_cube_tree ( tree, versions [ i ], false );
		tree.packed = packed [ i ];

		if ( !report.expect ( fbx_tree_read ( tree, versions [ i ], ascii [ i ], stock::text ( ), shape, why ), why.get ( ) ) )
			return;

		if ( i == 0 )
			first = shape;
		else
			same = same && fbx_same_models ( first, shape );

	}

	report.expect ( same, "binary 7100 to 7700 with 32- and 64-bit records, packed and plain arrays, and text FBX all read to the same model" );

	stock::list < uint8_t > plain;
	stock::list < uint8_t > squeezed;
	fbx_out tree;

	fbx_cube_tree ( tree, 7400, false );
	fbx_out_binary ( tree, 7400, plain );
	tree.packed = true;
	fbx_out_binary ( tree, 7400, squeezed );
	report.expect ( squeezed.count ( ) < plain.count ( ), "the packed file is smaller, so its arrays really were packed" );

	models::model bent_text;
	models::model bent_binary;
	fbx_out bend;

	fbx_bend_tree ( bend, 0 );
	report.expect ( fbx_tree_read ( bend, 7400, true, stock::text ( ), bent_text, why ) && fbx_tree_read ( bend, 7500, false, stock::text ( ), bent_binary, why ) && fbx_same_models ( bent_text, bent_binary ), "a skinned, animated file reads the same from text and from binary" );

}

void tests::fbx_maps_normals_uvs_and_tangents_every_way ( check& report ) {

	models::model shapes [ 5 ];
	stock::text why;

	for ( int32_t variant = 0; variant < 5; variant++ ) {

		fbx_out tree;

		fbx_strip_tree ( tree, variant );

		if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shapes [ variant ], why ), why.get ( ) ) )
			return;

	}

	const models::model& by_point = shapes [ 0 ];
	int32_t far = fbx_vertex_at ( by_point, 2.0f, 0.0f, 0.0f, 0 );
	stock::vector3 tilted = stock::normalize ( stock::vector3 { 0.4f, 0.0f, 1.0f } );

	report.same ( by_point.vertices.count ( ), 8, "with places per corner, the two points the quads share split into two vertices each" );
	report.expect ( far >= 0 && fbx_near ( by_point.vertices [ far ].normal, tilted.x, tilted.y, tilted.z ) && stock::abs ( by_point.vertices [ far ].uv [ 0 ] - 0.625f ) < 0.0001f && stock::abs ( by_point.vertices [ far ].uv [ 1 ] - ( 1.0f - 0.3125f ) ) < 0.0001f, "ByVertice normals follow the point and ByPolygonVertex places the corner" );

	const models::model& all_same = shapes [ 1 ];
	int32_t corner = fbx_vertex_at ( all_same, 1.0f, 0.0f, 0.0f, 0 );
	int32_t origin = fbx_vertex_at ( all_same, 0.0f, 0.0f, 0.0f, 0 );
	bool facing = true;

	for ( const models::model_vertex& one : all_same.vertices )
		facing = facing && fbx_near ( one.normal, 0.0f, 0.0f, 1.0f );

	report.expect ( all_same.vertices.count ( ) == 6 && facing && corner >= 0 && origin >= 0 && all_same.vertices [ corner ].uv [ 1 ] == 0.5f && all_same.vertices [ origin ].uv [ 0 ] == 0.25f && all_same.vertices [ origin ].uv [ 1 ] == 0.25f, "an AllSame normal covers every corner and ByVertex IndexToDirect places follow the point" );

	const models::model& by_polygon = shapes [ 2 ];
	int32_t turned = fbx_vertex_at ( by_polygon, 2.0f, 0.0f, 0.0f, 0 );
	int32_t unplaced = fbx_vertex_at ( by_polygon, 1.0f, 0.0f, 0.0f, 1 );

	report.expect ( by_polygon.vertices.count ( ) == 8 && turned >= 0 && fbx_near ( by_polygon.vertices [ turned ].normal, 0.0f, 0.0f, -1.0f ) && stock::abs ( by_polygon.vertices [ turned ].uv [ 1 ] - 0.8f ) < 0.0001f, "ByPolygon normals follow the polygon, and IndexToDirect places their index" );
	report.expect ( unplaced >= 0 && by_polygon.vertices [ unplaced ].uv [ 0 ] == 0.0f && by_polygon.vertices [ unplaced ].uv [ 1 ] == 0.0f, "a place index of -1 leaves the corner at the texture's origin" );

	const models::model& given = shapes [ 3 ];
	const models::model& made = shapes [ 4 ];
	bool alike = given.vertices.count ( ) == made.vertices.count ( );

	for ( int32_t v = 0; alike && v < given.vertices.count ( ); v++ )
		alike = fbx_near ( given.vertices [ v ].tangent, made.vertices [ v ].tangent [ 0 ], made.vertices [ v ].tangent [ 1 ], made.vertices [ v ].tangent [ 2 ] ) && given.vertices [ v ].tangent [ 3 ] == made.vertices [ v ].tangent [ 3 ];

	report.expect ( alike && fbx_near ( given.vertices [ 0 ].tangent, 1.0f, 0.0f, 0.0f ), "tangents and binormals from the file give the same tangents and handedness Lathe makes from the places" );

}

void tests::fbx_turns_axes_and_units_into_meters_y_up ( check& report ) {

	const int64_t settings [ 5 ] [ 6 ] = { { 2, 1, 1, -1, 0, 1 }, { 1, 1, 2, 1, 0, 1 }, { 1, 1, 2, 1, 0, -1 }, { 1, 1, 2, 1, 0, 1 }, { 1, 1, 0, -1, 2, 1 } };
	const double units [ 5 ] = { 1.0, 100.0, 100.0, 2.54, 100.0 };
	const float wanted [ 5 ] [ 9 ] = { { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 2.0f, 0.0f }, { 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 200.0f }, { -100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 200.0f }, { 2.54f, 0.0f, 0.0f, 0.0f, 0.0f, 2.54f, 0.0f, 0.0f, 5.08f }, { 0.0f, 0.0f, -100.0f, 100.0f, 0.0f, 0.0f, 200.0f, 0.0f, 0.0f } };
	const char* said [ 5 ] = { "a Z-up file in centimeters turns so its Z is Lathe's Y and shrinks to meters", "a Y-up file in meters is taken as it is", "a left-handed file is mirrored on its X and its triangles turned to still face out", "a file in inches is scaled by 2.54 centimeters to the unit", "a file whose front is its -X axis turns so that front is Lathe's +Z" };
	stock::text why;

	for ( int32_t i = 0; i < 5; i++ ) {

		fbx_out tree;
		models::model shape;

		fbx_axes_tree ( tree, settings [ i ] [ 0 ], settings [ i ] [ 1 ], settings [ i ] [ 2 ], settings [ i ] [ 3 ], settings [ i ] [ 4 ], settings [ i ] [ 5 ], units [ i ] );

		if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
			return;

		const stock::vector4& marker = shape.nodes [ 1 ].rest_world.columns [ 3 ];
		float spot [ 3 ] = { marker.x, marker.y, marker.z };

		report.expect ( shape.vertices.count ( ) == 3 && fbx_near ( shape.vertices [ 1 ].position, wanted [ i ] [ 0 ], wanted [ i ] [ 1 ], wanted [ i ] [ 2 ] ) && fbx_near ( shape.vertices [ 2 ].position, wanted [ i ] [ 3 ], wanted [ i ] [ 4 ], wanted [ i ] [ 5 ] ) && fbx_near ( spot, wanted [ i ] [ 6 ], wanted [ i ] [ 7 ], wanted [ i ] [ 8 ] ) && fbx_winding_agrees ( shape, 0 ), said [ i ] );

	}

}

void tests::fbx_places_a_node_tree ( check& report ) {

	fbx_out tree;
	models::model shape;
	stock::text why;

	fbx_nodes_tree ( tree );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	const stock::vector4& child = shape.nodes [ 1 ].rest_world.columns [ 3 ];
	const stock::vector4& below = shape.nodes [ 7 ].rest_world.columns [ 3 ];
	float child_spot [ 3 ] = { child.x, child.y, child.z };
	float below_spot [ 3 ] = { below.x, below.y, below.z };

	report.expect ( shape.nodes.count ( ) == 8 && shape.nodes [ 1 ].name == "Child" && shape.nodes [ 1 ].parent == 0 && fbx_near ( child_spot, 2.0f, 0.0f, 0.0f ), "a child is moved, then turned and moved with its parent" );
	report.same ( shape.parts.count ( ), 5, "one geometry used by five models is drawn five times" );

	const char* named [ 5 ] = { "Pivot", "Ordered", "Pre", "Inactive", "Shaped" };
	const int32_t corner [ 5 ] = { 0, 1, 1, 1, 1 };
	const float wanted [ 5 ] [ 3 ] = { { 1.0f, -1.0f, 0.0f }, { 0.0f, 5.0f, 1.0f }, { 0.0f, 1.0f, 5.0f }, { 1.0f, 0.0f, 10.0f }, { 1.0f, 3.0f, -5.0f } };
	const char* said [ 5 ] = { "a turn swings the points around the rotation pivot", "rotation order ZYX turns about Z first", "a pre-rotation turns the model when rotation is active", "a pre-rotation is set aside when rotation is not active", "a geometric move shifts the points but not the children" };

	for ( int32_t i = 0; i < 5; i++ ) {

		int32_t part = fbx_part_of ( shape, named [ i ] );

		report.expect ( part >= 0 && fbx_near ( shape.vertices [ static_cast < int32_t > ( shape.indices [ shape.parts [ part ].first_index + corner [ i ] ] ) ].position, wanted [ i ] [ 0 ], wanted [ i ] [ 1 ], wanted [ i ] [ 2 ] ), said [ i ] );

	}

	report.expect ( shape.nodes [ 7 ].name == "Below" && fbx_near ( below_spot, 1.0f, 0.0f, -5.0f ), "a child of a model with a geometric move sits where the model is" );

}

void tests::fbx_bends_a_skin_with_its_clips ( check& report ) {

	fbx_out tree;
	models::model shape;
	stock::text why;

	fbx_bend_tree ( tree, 0 );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.get ( ) ) )
		return;

	int32_t top = fbx_vertex_at ( shape, 0.25f, 2.0f, 0.0f, 0 );
	int32_t middle = fbx_vertex_at ( shape, 0.25f, 1.0f, 0.0f, 0 );
	int32_t loose = fbx_vertex_at ( shape, 0.0f, -1.0f, 0.0f, 0 );

	if ( !report.expect ( shape.skins.count ( ) == 1 && shape.binds.count ( ) == shape.vertices.count ( ) && top >= 0 && middle >= 0 && loose >= 0, "the skin is read and every vertex has its joints and weights" ) )
		return;

	const models::model_skin& skin = shape.skins [ 0 ];

	report.expect ( skin.name == "Rig" && skin.joints.count ( ) == 3 && skin.joints [ 0 ] == 1 && skin.joints [ 1 ] == 2 && skin.joints [ 2 ] == 0 && skin.inverse_binds.count ( ) == 3, "each cluster's bone is a joint, and the mesh's own node is one for points no cluster names" );
	report.expect ( shape.binds [ middle ].weights [ 0 ] == 0.5f && shape.binds [ middle ].weights [ 1 ] == 0.5f && shape.binds [ loose ].joints [ 0 ] == 2 && shape.binds [ loose ].weights [ 0 ] == 1.0f, "a point named by two clusters is weighted to both" );
	report.expect ( shape.parts [ 0 ].skin == 0 && shape.clips.count ( ) == 3 && shape.clips [ 0 ].name == "Bend" && shape.clips [ 1 ].name == "Wave" && shape.clips [ 2 ].name == "Snap" && shape.clips [ 0 ].length == 1.0f, "each animation stack is a clip with its name and length" );

	float at [ 3 ] = { 0.0f, 0.0f, 0.0f };

	fbx_pose_vertex ( shape, 0, 0.0f, top, at );
	report.expect ( fbx_near ( at, 0.25f, 2.0f, 0.0f ), "at the clip's start the skin is at rest" );
	fbx_pose_vertex ( shape, 0, 0.5f, top, at );
	report.expect ( fbx_near ( at, 0.25f, 1.7071f, 0.7071f ), "halfway through a linear turn of 90 degrees the top has swung 45" );
	fbx_pose_vertex ( shape, 0, 1.0f, top, at );
	report.expect ( fbx_near ( at, 0.25f, 1.0f, 1.0f ), "at the end the top lies flat over the bend" );
	fbx_pose_vertex ( shape, 0, 1.0f, middle, at );
	report.expect ( fbx_near ( at, 0.25f, 1.0f, 0.0f ), "the joint itself stays where it is" );
	fbx_pose_vertex ( shape, 0, 1.0f, loose, at );
	report.expect ( fbx_near ( at, 0.0f, -1.0f, 0.0f ), "a point no cluster names stays with the mesh" );

	const models::model_clip& wave = shape.clips [ 1 ];

	report.expect ( wave.channels.count ( ) == 1 && wave.channels [ 0 ].path == MODEL_TURN && wave.channels [ 0 ].times.count ( ) == 31, "a cubic curve is sampled at the file's 30 frames a second" );
	fbx_pose_vertex ( shape, 1, 0.2f, top, at );
	report.expect ( fbx_near ( at, 0.25f, 1.98669f, 0.16263f ), "a cubic curve with flat slopes eases in: a fifth of the way it has turned 9.36 degrees" );

	const models::model_clip& snap = shape.clips [ 2 ];

	report.expect ( snap.channels.count ( ) == 1 && snap.channels [ 0 ].path == MODEL_MOVE && snap.channels [ 0 ].blend == MODEL_STEP, "constant keys become a stepped channel" );
	fbx_pose_vertex ( shape, 2, 0.75f, top, at );
	report.expect ( fbx_near ( at, 0.25f, 3.0f, 0.0f ), "a stepped move holds its last key until the next" );

	models::model broken;
	const char* damage [ 3 ] = { "names point 9 of 7", "back in time", "different number of indexes and weights" };

	for ( int32_t d = 1; d <= 3; d++ ) {

		fbx_out damaged;

		fbx_bend_tree ( damaged, d );
		report.expect ( !fbx_tree_read ( damaged, 7400, false, stock::text ( ), broken, why ) && why.find ( damage [ d - 1 ] ) >= 0, damage [ d - 1 ] );

	}

}

void tests::fbx_reads_blend_shapes_and_their_clips ( check& report ) {

	fbx_out tree;
	models::model shape;
	stock::list < float > weights;
	stock::text why;

	fbx_shapes_tree ( tree, false );

	if ( !report.expect ( fbx_tree_read ( tree, 7400, false, stock::text ( ), shape, why ), why.empty ( ) ? "a mesh with blend shapes is read" : why.get ( ) ) )
		return;

	const models::model_node& face = shape.nodes [ 0 ];

	report.expect ( face.morph_names.count ( ) == 3 && face.morph_names [ 0 ] == "Smile" && face.morph_names [ 1 ] == "Open 40" && face.morph_names [ 2 ] == "Open" && face.weights [ 0 ] == 0.25f && face.weights [ 2 ] == 0.0f, "each channel is a morph target with its name and weight, a shape on the way to full one of its own" );

	if ( !report.expect ( shape.morphs.count ( ) == 3 && shape.vertices.count ( ) == 4, "and each shape moves its points" ) )
		return;

	const models::model_morph& smile = shape.morphs [ 0 ];
	int32_t right = fbx_vertex_at ( shape, 1.0f, 0.0f, -1.0f, 0 ) - smile.first_vertex;
	int32_t near = fbx_vertex_at ( shape, 1.0f, 0.0f, 0.0f, 0 ) - smile.first_vertex;

	report.expect ( right >= 0 && right < smile.count && near >= 0 && near < smile.count && fbx_near ( smile.positions.data ( ) + right * 3, 0.0f, 0.2f, 0.0f ) && fbx_near ( smile.positions.data ( ) + near * 3, 0.0f, 0.1f, 0.0f ), "in meters with Y up, as far as the file says" );
	report.expect ( smile.normals.count ( ) == smile.count * 3 && fbx_near ( smile.normals.data ( ) + right * 3, 1.0f, -1.0f, 0.0f ) && shape.morphs [ 1 ].normals.empty ( ), "their normals turn with them, and are left alone when the file moves none" );

	if ( !report.expect ( shape.clips.count ( ) == 1 && shape.clips [ 0 ].name == "Talk" && shape.clips [ 0 ].length == 1.0f && shape.clips [ 0 ].channels.count ( ) == 1, "the clip moves the weights" ) )
		return;

	models::model_weights ( shape.nodes, &shape.clips [ 0 ], 0.2f, weights );
	report.expect ( stock::abs ( weights [ 0 ] - 0.25f ) < 0.001f && stock::abs ( weights [ 1 ] - 0.5f ) < 0.001f && weights [ 2 ] == 0.0f, "halfway to the first shape it alone counts half" );
	models::model_weights ( shape.nodes, &shape.clips [ 0 ], 0.7f, weights );
	report.expect ( stock::abs ( weights [ 1 ] - 0.5f ) < 0.001f && stock::abs ( weights [ 2 ] - 0.5f ) < 0.001f, "and halfway between the two each counts half" );

	fbx_out broken;

	fbx_shapes_tree ( broken, true );
	report.expect ( !fbx_tree_read ( broken, 7400, false, stock::text ( ), shape, why ) && why == "in the blend shape Smile, point 4 of 4 moves", "a shape that moves a point the mesh lacks is refused by name" );

}

void tests::fbx_finds_embedded_and_outside_textures ( check& report ) {

	stock::text root;
	stock::list < uint8_t > png;
	stock::list < uint8_t > stone;
	stock::list < uint8_t > rock;

	if ( !report.expect ( os::folder_temp_make ( "lathe-fbx", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "maps" ) );
	assets_png ( stock::path_join ( root, "inside.png" ), 2, 2, 10 );
	assets_png ( stock::path_join ( root, "maps/stone.png" ), 2, 2, 120 );
	assets_png ( stock::path_join ( root, "rock.png" ), 3, 3, 200 );
	os::file_load ( stock::path_join ( root, "inside.png" ), png );
	os::file_load ( stock::path_join ( root, "maps/stone.png" ), stone );
	os::file_load ( stock::path_join ( root, "rock.png" ), rock );
	os::file_remove ( stock::path_join ( root, "inside.png" ) );

	fbx_out tree;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > text;

	fbx_textures_tree ( tree, png );
	fbx_out_binary ( tree, 7400, bytes );
	fbx_out_ascii ( tree, 7400, text );
	os::file_replace ( stock::path_join ( root, "plate.fbx" ), bytes.data ( ), bytes.count ( ) );
	os::file_replace ( stock::path_join ( root, "plate text.fbx" ), text.data ( ), text.count ( ) );

	models::model shape;
	models::model worded;
	stock::text why;

	if ( !report.expect ( models::model_load ( stock::path_join ( root, "plate.fbx" ), shape, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( shape.images.count ( ) == 3 && shape.parts.count ( ) == 3, "three textures are read for three materials" );

	if ( shape.images.count ( ) == 3 && shape.parts.count ( ) == 3 ) {

		const models::model_image& inside = shape.images [ 0 ];
		const models::model_image& beside = shape.images [ 1 ];
		const models::model_image& named = shape.images [ 2 ];

		report.expect ( shape.parts [ 0 ].image == 0 && inside.name == "gone/inside.png" && inside.bytes.count ( ) == png.count ( ) && stock::bytes_equal ( inside.bytes.data ( ), png.data ( ), png.count ( ) ), "a video's embedded content is the picture, named by its relative file name" );
		report.expect ( shape.parts [ 1 ].image == 1 && beside.name == "maps/stone.png" && beside.bytes.count ( ) == stone.count ( ), "a texture's relative file name is read from beside the model" );
		report.expect ( shape.parts [ 2 ].bumps == 2 && shape.parts [ 2 ].image < 0 && named.name == "rock.png" && named.bytes.count ( ) == rock.count ( ), "a file missing at both names is found by its name beside the model, and a normal map is a part's bumps" );
		report.expect ( shape.parts [ 0 ].color [ 0 ] == 1.0f && shape.parts [ 0 ].color [ 2 ] == 1.0f, "a diffuse texture takes the place of the diffuse color" );

	}

	report.expect ( models::model_load ( stock::path_join ( root, "plate text.fbx" ), worded, why ) && fbx_same_models ( shape, worded ), "text FBX carries the embedded picture in base64 lines and finds the same files" );

	stock::list < stock::text > beside;

	models::loading_side_files ( stock::path_join ( root, "plate.fbx" ), beside );
	report.expect ( beside.count ( ) == 2 && beside [ 0 ] == "maps/stone.png" && beside [ 1 ] == "rock.png", "an FBX needs the pictures it does not embed, for shipping" );
	os::folder_remove_tree ( root );

}

void tests::fbx_refuses_damaged_files ( check& report ) {

	fbx_out tree;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > wide;
	models::model shape;
	stock::text why;

	fbx_cube_tree ( tree, 7400, false );
	fbx_out_binary ( tree, 7400, plain );
	fbx_out_binary ( tree, 7500, wide );

	const uint8_t nothing [ 1 ] = { 0 };

	report.expect ( !models::fbx_read ( nothing, 0, stock::text ( ), shape, why ) && why.find ( "empty" ) >= 0, "an empty file is refused" );
	report.expect ( !models::fbx_read ( plain.data ( ), 20, stock::text ( ), shape, why ) && why.find ( "cut short" ) >= 0, "a binary header cut short is refused" );

	stock::list < uint8_t > old = plain;

	stock::write_le32 ( old.data ( ) + 23, 5800 );
	report.expect ( !models::fbx_read ( old.data ( ), old.count ( ), stock::text ( ), shape, why ) && why.find ( "version 5800" ) >= 0, "FBX 5 files are refused by version" );

	stock::list < uint8_t > long_record = plain;

	stock::write_le32 ( long_record.data ( ) + 27, static_cast < uint32_t > ( plain.count ( ) + 100 ) );
	report.expect ( !models::fbx_read ( long_record.data ( ), long_record.count ( ), stock::text ( ), shape, why ) && why.find ( "claims more bytes" ) >= 0, "a record reaching past the end of the file is refused" );

	stock::list < uint8_t > wide_short = wide;

	wide_short.cut ( wide.count ( ) / 2 );
	report.expect ( !models::fbx_read ( wide_short.data ( ), wide_short.count ( ), stock::text ( ), shape, why ) && why.find ( "at byte" ) >= 0, "a file with 64-bit records cut in half is refused with where it broke" );

	int32_t vertices = -1;

	for ( int32_t i = 0; i + 8 < plain.count ( ) && vertices < 0; i++ )
		if ( stock::bytes_equal ( plain.data ( ) + i, "Vertices", 8 ) )
			vertices = i + 8;

	stock::list < uint8_t > strange = plain;
	stock::list < uint8_t > short_array = plain;

	strange [ vertices ] = 'Q';
	stock::write_le32 ( short_array.data ( ) + vertices + 9, 64 );
	report.expect ( vertices > 0 && !models::fbx_read ( strange.data ( ), strange.count ( ), stock::text ( ), shape, why ) && why.find ( "type Lathe does not know" ) >= 0, "a value of an unknown type is refused" );
	report.expect ( !models::fbx_read ( short_array.data ( ), short_array.count ( ), stock::text ( ), shape, why ) && why.find ( "byte length does not match" ) >= 0, "a plain array whose byte length is not its values is refused" );

	stock::list < uint8_t > squeezed;

	tree.packed = true;
	fbx_out_binary ( tree, 7400, squeezed );

	for ( int32_t i = vertices + 13 + 2; i < vertices + 13 + 12 && i < squeezed.count ( ); i++ )
		squeezed [ i ] = 0xFF;

	report.expect ( !models::fbx_read ( squeezed.data ( ), squeezed.count ( ), stock::text ( ), shape, why ) && why.find ( "cannot be unpacked" ) >= 0, "a packed array that does not unpack is refused" );

	fbx_out wrong;

	fbx_cube_tree ( wrong, 7400, true );
	report.expect ( !fbx_tree_read ( wrong, 7400, false, stock::text ( ), shape, why ) && why.find ( "BoxShape" ) >= 0 && why.find ( "names point 9 of 8" ) >= 0, "a polygon naming a point the mesh does not have is refused with the mesh's name" );

	const char* texts [ 7 ] = {
		"FBXHeaderExtension:  {\n\tFBXVersion: 7400\n",
		"FBXHeaderExtension:  {\n\tFBXVersion: 7400\n}\nObjects:  {\n\tGeometry: 1, \"Geometry::A\", \"Mesh\" {\n\t\tVertices: *4 {\n\t\t\ta: 1,2,3\n\t\t}\n\t}\n}\n",
		"Objects:  {\n}\n",
		"FBXHeaderExtension:  {\n\tFBXVersion: 7400\n}\n",
		"FBXHeaderExtension:  {\n\tFBXVersion: 7x00\n}\n",
		"FBXHeaderExtension:  {\n\tFBXVersion: 7400\n}\nObjects:  {\n\tModel: 1, \"Model::A\", \"Null\" {\n\t}\n}\n",
		"FBXHeaderExtension:  {\n\tFBXVersion: 7400\n}\n}\n"
	};
	const char* said [ 7 ] = { "never closed", "fewer values", "names no FBX version", "no Objects section", "not a number", "no meshes with faces", "closes nothing" };
	bool refused = true;

	for ( int32_t i = 0; i < 7; i++ ) {

		bool read = models::fbx_read ( reinterpret_cast < const uint8_t* > ( texts [ i ] ), stock::length ( texts [ i ] ), stock::text ( ), shape, why );

		refused = refused && !read && why.find ( said [ i ] ) >= 0;

	}

	report.expect ( refused, "text files with an open brace, a short array, no version, no objects, a bad number, no faces or a stray brace are refused with the line" );

	fbx_out looped;

	fbx_out_start ( looped, 7400 );
	fbx_model_add ( looped, 1, "A", "Null", 2 );
	fbx_model_add ( looped, 2, "B", "Null", 1 );
	report.expect ( !fbx_tree_read ( looped, 7400, false, stock::text ( ), shape, why ) && why.find ( "loop" ) >= 0, "nodes that are each other's parents are refused" );

}

void tests::fbx_survives_mutated_files ( check& report ) {

	stock::list < uint8_t > bases [ FBX_TESTS_BASES ];
	stock::list < uint8_t > png;
	fbx_out bend;
	fbx_out cube;
	fbx_out plate;
	fbx_out face;
	fbx_out flag;
	fbx_out set;
	stock::random_state dice = stock::random_seeded ( 0xF8C0FFEEull );
	int32_t read = 0;
	int32_t refused = 0;
	bool valid = true;

	for ( int32_t i = 0; i < 64; i++ )
		png.push ( static_cast < uint8_t > ( i * 7 ) );

	fbx_bend_tree ( bend, 0 );
	fbx_cube_tree ( cube, 7400, false );
	fbx_textures_tree ( plate, png );
	bend.packed = true;
	fbx_out_binary ( bend, 7400, bases [ 0 ] );
	bend.packed = false;
	fbx_out_binary ( bend, 7500, bases [ 1 ] );
	fbx_out_ascii ( bend, 7400, bases [ 2 ] );
	fbx_out_binary ( cube, 7700, bases [ 3 ] );
	fbx_out_ascii ( plate, 7400, bases [ 4 ] );
	fbx_shapes_tree ( face, false );
	fbx_out_binary ( face, 7400, bases [ 5 ] );
	fbx_out_ascii ( face, 7400, bases [ 6 ] );
	fbx_layers_tree ( flag, FBX_LAYERS_FADES );
	fbx_out_binary ( flag, 7400, bases [ 7 ] );
	fixtures_tree ( set, true );
	fbx_out_binary ( set, 7400, bases [ 8 ] );

	for ( const stock::list < uint8_t >& base : bases ) {

		for ( int32_t round = 0; round < FBX_TESTS_MUTATIONS; round++ ) {

			stock::list < uint8_t > bytes = base;
			uint32_t kind = stock::random_below ( dice, 4 );

			if ( kind == 0 ) {

				uint32_t flips = 1 + stock::random_below ( dice, 6 );

				for ( uint32_t k = 0; k < flips; k++ )
					bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

			} else if ( kind == 1 ) {

				bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

			} else if ( kind == 2 && bytes.count ( ) > 8 ) {

				int32_t at = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) - 4 ) ) );
				uint32_t values [ 4 ] = { 0xFFFFFFFFu, 0x7FFFFFFFu, 0u, stock::random_next ( dice ) };

				stock::write_le32 ( bytes.data ( ) + at, values [ stock::random_below ( dice, 4 ) ] );

			} else {

				const uint8_t marks [ 8 ] = { '-', '{', '}', ',', '"', '*', '0', '9' };

				for ( int32_t k = 0; k < 3; k++ )
					bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = marks [ stock::random_below ( dice, 8 ) ];

			}

			models::model shape;
			stock::text why;

			if ( models::fbx_read ( bytes.data ( ), bytes.count ( ), stock::text ( ), shape, why ) ) {

				read++;
				valid = valid && models::model_valid ( shape, why );

			} else {

				refused++;
				valid = valid && !why.empty ( );

			}

		}

	}

	report.expect ( read + refused == FBX_TESTS_BASES * FBX_TESTS_MUTATIONS && valid, "damaged files are each either read to a valid model or refused with a reason, never a crash" );
	report.expect ( refused > 0, "damage is noticed" );

}

void tests::fbx_loads_through_the_model_loader ( check& report ) {

	stock::text root;
	fbx_out tree;
	stock::list < uint8_t > bytes;
	models::model shape;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-fbx", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	fbx_cube_tree ( tree, 7400, false );
	fbx_out_binary ( tree, 7400, bytes );
	os::file_replace ( stock::path_join ( root, "Box.FBX" ), bytes.data ( ), bytes.count ( ) );
	report.expect ( models::model_load ( stock::path_join ( root, "Box.FBX" ), shape, why ) && shape.parts.count ( ) == 2, "model_load reads an FBX file by its ending in any case" );
	report.expect ( !models::model_load ( stock::path_join ( root, "gone.fbx" ), shape, why ) && why.find ( "cannot read" ) >= 0, "a missing FBX file is refused by name" );
	report.expect ( models::loading_known ( stock::text ( "hero.Fbx" ) ) && content::kinds_of ( stock::text ( "art/hero.fbx" ) ) == content::asset_kind::MODEL && workshop::listing_kind_of ( stock::text ( "hero.fbx" ), false ) == workshop::listing_kind::MODEL, "the loader, the content kinds and the editor's listing know .fbx" );
	os::folder_remove_tree ( root );

}

void tests::fbx_tests ( suite& into ) {

	into.add ( "fbx_reads_a_cube_with_two_materials", fbx_reads_a_cube_with_two_materials );
	into.add ( "fbx_reads_every_array_form_the_same", fbx_reads_every_array_form_the_same );
	into.add ( "fbx_maps_normals_uvs_and_tangents_every_way", fbx_maps_normals_uvs_and_tangents_every_way );
	into.add ( "fbx_turns_axes_and_units_into_meters_y_up", fbx_turns_axes_and_units_into_meters_y_up );
	into.add ( "fbx_places_a_node_tree", fbx_places_a_node_tree );
	into.add ( "fbx_bends_a_skin_with_its_clips", fbx_bends_a_skin_with_its_clips );
	into.add ( "fbx_reads_blend_shapes_and_their_clips", fbx_reads_blend_shapes_and_their_clips );
	into.add ( "fbx_layers_add_up", fbx_layers_add_up );
	into.add ( "fbx_degrees_undo_every_order", fbx_degrees_undo_every_order );
	into.add ( "fbx_finds_embedded_and_outside_textures", fbx_finds_embedded_and_outside_textures );
	into.add ( "fbx_refuses_damaged_files", fbx_refuses_damaged_files );
	into.add ( "fbx_survives_mutated_files", fbx_survives_mutated_files );
	into.add ( "fbx_loads_through_the_model_loader", fbx_loads_through_the_model_loader );

}