#include "models/fbx/geometry/geometry.h"
#include "models/fbx/materials/materials.h"
#include "models/fbx/morphs/morphs.h"
#include "models/fbx/nodes/nodes.h"
#include "models/fbx/skins/skins.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_meshes ( fbx_file& file, model& out, stock::text& why ) {

	for ( int32_t g = 0; g < file.objects.count ( ); g++ ) {

		if ( file.objects [ g ].kind != fbx_class::GEOMETRY )
			continue;

		bool placed = false;

		for ( int32_t at = file.objects [ g ].first_up; at >= 0; at = file.links [ at ].next_up ) {

			int32_t parent = file.links [ at ].parent;

			if ( parent < 0 || file.objects [ parent ].kind != fbx_class::MODEL )
				continue;

			if ( !fbx_mesh ( file, g, parent, out, why ) )
				return false;

			placed = true;

		}

		if ( !placed && !fbx_mesh ( file, g, -1, out, why ) )
			return false;

	}

	return true;

}

bool models::fbx_mesh ( fbx_file& file, int32_t geometry, int32_t model_object, model& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ geometry ].element;
	fbx_mesh_run run;

	run.points = fbx_array_of ( from, element, "Vertices" );
	run.corners = fbx_array_of ( from, element, "PolygonVertexIndex" );

	if ( !run.points || !run.corners )
		return true;

	run.point_count = run.points->count / 3;
	run.corner_count = run.corners->count;

	bool ragged = run.points->count % 3 != 0;
	bool crowded = run.point_count > MODEL_VERTICES_MOST;

	if ( ragged || crowded || !fbx_polygons ( from, run, why ) ) {

		if ( ragged || crowded )
			why = stock::text ( ragged ? "a point has fewer than three numbers" : "it has more points than Lathe takes" );

		why = stock::text ( stock::writer ( ).add ( "in the mesh " ).add ( fbx_object_name ( file, geometry ) ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	int32_t polygons = run.starts.count ( ) - 1;
	fbx_layer* layers [ 5 ] = { &run.normals, &run.uvs, &run.tangents, &run.binormals, &run.slots };

	fbx_layer_read ( from, element, "LayerElementNormal", "Normals", "NormalsIndex", 3, run.normals );
	fbx_layer_read ( from, element, "LayerElementUV", "UV", "UVIndex", 2, run.uvs );
	fbx_layer_read ( from, element, "LayerElementTangent", "Tangents", "TangentsIndex", 3, run.tangents );
	fbx_layer_read ( from, element, "LayerElementBinormal", "Binormals", "BinormalsIndex", 3, run.binormals );
	fbx_layer_read ( from, element, "LayerElementMaterial", "Materials", nullptr, 1, run.slots );

	for ( fbx_layer* one : layers )
		if ( !fbx_layer_check ( from, *one, run.corner_count, run.point_count, polygons ) )
			*one = fbx_layer ( );

	for ( int32_t at = model_object >= 0 ? file.objects [ model_object ].first_down : -1; at >= 0 && run.materials.count ( ) < FBX_SLOTS_MOST; at = file.links [ at ].next_down )
		if ( file.objects [ file.links [ at ].child ].kind == fbx_class::MATERIAL )
			run.materials.push ( file.links [ at ].child );

	fbx_slots ( from, run );

	int32_t node = model_object >= 0 ? file.objects [ model_object ].node : -1;
	stock::matrix4 shape = node >= 0 ? fbx_shape ( file.placings [ node ] ) : stock::matrix4 ( );
	int32_t skin_object = fbx_skin_of ( file, geometry );
	fbx_skinning skinning;

	if ( skin_object >= 0 && node >= 0 && !fbx_skin_read ( file, skin_object, run.point_count, node, shape, out, skinning, why ) )
		return false;

	int32_t first_index = out.indices.count ( );

	run.base = out.vertices.count ( );

	if ( !fbx_mesh_build ( file, run, node, skinning.skin, out, why ) )
		return false;

	if ( out.vertices.count ( ) == run.base )
		return true;

	if ( !run.normals.data )
		model_normals ( out, run.base, first_index );

	if ( !run.tangents.data )
		model_tangents ( out, run.base, first_index );

	bool skinned = skinning.skin >= 0;
	stock::matrix4 world = node >= 0 ? file.worlds [ node ] : stock::matrix4 ( );
	stock::matrix4 rest = node >= 0 ? out.nodes [ node ].rest_world : stock::matrix4 ( );
	stock::matrix4 facing = file.turn * ( skinned ? skinning.bind : world * shape );
	stock::matrix4 placed = skinned ? file.turn : rest * file.turn * shape;

	if ( stock::determinant ( facing ) < 0.0f ) {

		for ( int32_t i = first_index; i + 2 < out.indices.count ( ); i += 3 ) {

			uint32_t swap = out.indices [ i + 1 ];

			out.indices [ i + 1 ] = out.indices [ i + 2 ];
			out.indices [ i + 2 ] = swap;

		}

	}

	model_place ( out, run.base, placed );

	if ( skinned )
		fbx_binds ( out, run.base, run.point_of, skinning );

	return fbx_morphs ( file, geometry, node, run, placed, skinned, out, why );

}

bool models::fbx_mesh_build ( fbx_file& file, fbx_mesh_run& run, int32_t node, int32_t skin, model& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t polygons = run.starts.count ( ) - 1;
	int32_t slots = run.materials.count ( );
	stock::list < int32_t > counts;
	stock::list < int32_t > order;

	counts.fill ( slots + 2, 0 );
	order.fill ( polygons, 0 );

	for ( int32_t f = 0; f < polygons; f++ )
		counts [ run.slot_of [ f ] + 1 ]++;

	for ( int32_t s = 1; s < counts.count ( ); s++ )
		counts [ s ] += counts [ s - 1 ];

	stock::list < int32_t > place = counts;

	for ( int32_t f = 0; f < polygons; f++ )
		order [ place [ run.slot_of [ f ] ]++ ] = f;

	for ( int32_t s = 0; s <= slots; s++ ) {

		model_part part;

		part.first_index = out.indices.count ( );

		for ( int32_t k = counts [ s ]; k < counts [ s + 1 ]; k++ ) {

			int32_t f = order [ k ];
			int32_t first = run.starts [ f ];

			run.triangles.clear ( );
			fbx_triangulate ( from, run, first, run.starts [ f + 1 ] - first );

			for ( int32_t corner : run.triangles ) {

				fbx_corner made;

				fbx_corner_read ( from, run, corner, f, made );

				int32_t vertex = fbx_vertex_find ( from, run, made, out );

				if ( vertex < 0 || out.indices.count ( ) >= FBX_INDICES_MOST ) {

					why = stock::text ( "the model has more vertices or triangles than Lathe takes" );

					return false;

				}

				out.indices.push ( static_cast < uint32_t > ( vertex ) );

			}

		}

		part.index_count = out.indices.count ( ) - part.first_index;

		if ( part.index_count == 0 )
			continue;

		fbx_look look;

		if ( s < slots )
			fbx_look_read ( file, run.materials [ s ], out, look );

		fbx_look_apply ( look, part );
		part.node = node;
		part.skin = skin;
		out.parts.push ( part );

	}

	return true;

}

void models::fbx_layer_read ( const fbx_document& from, int32_t geometry, const char* layer, const char* data, const char* index, int32_t width, fbx_layer& out ) {

	int32_t chosen = -1;
	int64_t lowest = 0;

	out = fbx_layer ( );
	out.width = width;

	for ( int32_t at = fbx_child ( from, geometry, layer ); at >= 0; at = fbx_sibling ( from, at, layer ) ) {

		int64_t number = fbx_whole_of ( from, at, 0, 0 );

		if ( chosen < 0 || number < lowest ) {

			chosen = at;
			lowest = number;

		}

	}

	if ( chosen < 0 )
		return;

	const fbx_value* mapping = fbx_value_of ( from, fbx_child ( from, chosen, "MappingInformationType" ), 0 );
	const fbx_value* reference = fbx_value_of ( from, fbx_child ( from, chosen, "ReferenceInformationType" ), 0 );
	int32_t kind = FBX_MAP_NONE;

	if ( fbx_value_is ( from, mapping, "ByPolygonVertex" ) )
		kind = FBX_MAP_CORNER;
	else if ( fbx_value_is ( from, mapping, "ByVertex" ) || fbx_value_is ( from, mapping, "ByVertice" ) || fbx_value_is ( from, mapping, "ByControlPoint" ) )
		kind = FBX_MAP_POINT;
	else if ( fbx_value_is ( from, mapping, "ByPolygon" ) )
		kind = FBX_MAP_POLYGON;
	else if ( fbx_value_is ( from, mapping, "AllSame" ) )
		kind = FBX_MAP_SAME;

	const fbx_value* values = fbx_array_of ( from, chosen, data );

	if ( kind == FBX_MAP_NONE || !values )
		return;

	out.mapping = kind;
	out.data = values;
	out.items = values->count / width;

	if ( index && ( fbx_value_is ( from, reference, "IndexToDirect" ) || fbx_value_is ( from, reference, "Index" ) ) )
		out.index = fbx_array_of ( from, chosen, index );

}

bool models::fbx_layer_check ( const fbx_document& from, const fbx_layer& layer, int32_t corners, int32_t points, int32_t polygons ) {

	if ( !layer.data )
		return true;

	int32_t domain = layer.mapping == FBX_MAP_CORNER ? corners : layer.mapping == FBX_MAP_POINT ? points : layer.mapping == FBX_MAP_POLYGON ? polygons : 1;

	if ( !layer.index )
		return layer.items >= domain;

	if ( layer.index->count < domain )
		return false;

	for ( int32_t i = 0; i < domain; i++ ) {

		int64_t item = fbx_whole_at ( from, layer.index, i );

		if ( item < -1 || item >= layer.items )
			return false;

	}

	return true;

}

int32_t models::fbx_layer_item ( const fbx_document& from, const fbx_layer& layer, int32_t corner, int32_t point, int32_t polygon ) {

	int32_t at = layer.mapping == FBX_MAP_CORNER ? corner : layer.mapping == FBX_MAP_POINT ? point : layer.mapping == FBX_MAP_POLYGON ? polygon : 0;

	if ( !layer.index )
		return at >= 0 && at < layer.items ? at : -1;

	int64_t item = fbx_whole_at ( from, layer.index, at );

	return item >= 0 && item < layer.items ? static_cast < int32_t > ( item ) : -1;

}

int32_t models::fbx_point_of ( const fbx_document& from, const fbx_mesh_run& run, int32_t corner ) {

	int64_t value = fbx_whole_at ( from, run.corners, corner );

	return static_cast < int32_t > ( value < 0 ? ~value : value );

}

bool models::fbx_polygons ( const fbx_document& from, fbx_mesh_run& run, stock::text& why ) {

	int32_t start = 0;

	run.starts.clear ( );

	for ( int32_t c = 0; c < run.corner_count; c++ ) {

		int64_t value = fbx_whole_at ( from, run.corners, c );
		int64_t point = value < 0 ? ~value : value;

		if ( point >= run.point_count ) {

			why = stock::text ( stock::writer ( ).add ( "a polygon names point " ).number ( point ).add ( " of " ).number ( run.point_count ).get ( ) );

			return false;

		}

		if ( value < 0 ) {

			run.starts.push ( start );
			start = c + 1;

		}

	}

	if ( start < run.corner_count )
		run.starts.push ( start );

	run.starts.push ( run.corner_count );

	return true;

}

void models::fbx_slots ( const fbx_document& from, fbx_mesh_run& run ) {

	int32_t polygons = run.starts.count ( ) - 1;
	int32_t slots = run.materials.count ( );

	run.slot_of.fill ( polygons, 0 );

	for ( int32_t f = 0; f < polygons && run.slots.data; f++ ) {

		int32_t corner = run.starts [ f ];
		int32_t item = fbx_layer_item ( from, run.slots, corner, fbx_point_of ( from, run, corner ), f );
		int64_t value = item >= 0 ? fbx_whole_at ( from, run.slots.data, item ) : -1;

		run.slot_of [ f ] = value >= 0 && value < slots ? static_cast < int32_t > ( value ) : slots;

	}

}

float models::fbx_number ( const fbx_document& from, const fbx_value* array, int32_t at ) {

	double value = fbx_real_at ( from, array, at );

	return stock::is_finite ( value ) && value < 3.0e38 && value > -3.0e38 ? static_cast < float > ( value ) : 0.0f;

}

void models::fbx_corner_read ( const fbx_document& from, const fbx_mesh_run& run, int32_t corner, int32_t polygon, fbx_corner& out ) {

	out = fbx_corner ( );
	out.point = fbx_point_of ( from, run, corner );

	int32_t facing = run.normals.data ? fbx_layer_item ( from, run.normals, corner, out.point, polygon ) : -1;
	int32_t place = run.uvs.data ? fbx_layer_item ( from, run.uvs, corner, out.point, polygon ) : -1;
	int32_t along = run.tangents.data ? fbx_layer_item ( from, run.tangents, corner, out.point, polygon ) : -1;
	int32_t across = run.binormals.data ? fbx_layer_item ( from, run.binormals, corner, out.point, polygon ) : -1;

	for ( int32_t k = 0; k < 3 && facing >= 0; k++ )
		out.normal [ k ] = fbx_number ( from, run.normals.data, facing * 3 + k );

	if ( place >= 0 ) {

		out.uv [ 0 ] = fbx_number ( from, run.uvs.data, place * 2 );
		out.uv [ 1 ] = 1.0f - fbx_number ( from, run.uvs.data, place * 2 + 1 );

	}

	if ( along < 0 )
		return;

	float bent [ 3 ] = { 0.0f, 0.0f, 0.0f };

	for ( int32_t k = 0; k < 3; k++ ) {

		out.tangent [ k ] = fbx_number ( from, run.tangents.data, along * 3 + k );
		bent [ k ] = across >= 0 ? fbx_number ( from, run.binormals.data, across * 3 + k ) : 0.0f;

	}

	const float* n = out.normal;
	const float* t = out.tangent;
	float handed = ( n [ 1 ] * t [ 2 ] - n [ 2 ] * t [ 1 ] ) * bent [ 0 ] + ( n [ 2 ] * t [ 0 ] - n [ 0 ] * t [ 2 ] ) * bent [ 1 ] + ( n [ 0 ] * t [ 1 ] - n [ 1 ] * t [ 0 ] ) * bent [ 2 ];

	out.tangent [ 3 ] = handed < 0.0f ? 1.0f : -1.0f;

}

int32_t models::fbx_vertex_find ( const fbx_document& from, fbx_mesh_run& run, const fbx_corner& corner, model& out ) {

	int64_t size = static_cast < int64_t > ( sizeof ( fbx_corner ) );
	uint64_t key = stock::hash_bytes ( &corner, size );
	int32_t head = stock::lookup_find ( run.seen, key );

	for ( int32_t at = head; at >= 0; at = run.chain [ at ] )
		if ( stock::bytes_equal ( &run.made [ at ], &corner, size ) )
			return run.base + at;

	if ( out.vertices.count ( ) >= MODEL_VERTICES_MOST )
		return -1;

	model_vertex made;
	int32_t local = run.made.count ( );

	for ( int32_t k = 0; k < 3; k++ ) {

		made.position [ k ] = fbx_number ( from, run.points, corner.point * 3 + k );
		made.normal [ k ] = corner.normal [ k ];

	}

	made.uv [ 0 ] = corner.uv [ 0 ];
	made.uv [ 1 ] = corner.uv [ 1 ];

	for ( int32_t k = 0; k < 4; k++ )
		made.tangent [ k ] = corner.tangent [ k ];

	run.made.push ( corner );
	run.chain.push ( head );
	run.point_of.push ( corner.point );
	stock::lookup_set ( run.seen, key, local );
	out.vertices.push ( made );

	return run.base + local;

}

float models::fbx_turning ( const float* a, const float* b, const float* c ) {

	return ( b [ 0 ] - a [ 0 ] ) * ( c [ 1 ] - a [ 1 ] ) - ( b [ 1 ] - a [ 1 ] ) * ( c [ 0 ] - a [ 0 ] );

}

bool models::fbx_ear_blocked ( const fbx_mesh_run& run, int32_t a, int32_t b, int32_t c ) {

	const float* first = run.flat.data ( ) + a * 2;
	const float* second = run.flat.data ( ) + b * 2;
	const float* third = run.flat.data ( ) + c * 2;

	for ( int32_t one : run.ring ) {

		if ( one == a || one == b || one == c )
			continue;

		const float* p = run.flat.data ( ) + one * 2;
		bool shared = ( p [ 0 ] == first [ 0 ] && p [ 1 ] == first [ 1 ] ) || ( p [ 0 ] == second [ 0 ] && p [ 1 ] == second [ 1 ] ) || ( p [ 0 ] == third [ 0 ] && p [ 1 ] == third [ 1 ] );

		if ( !shared && fbx_turning ( first, second, p ) >= 0.0f && fbx_turning ( second, third, p ) >= 0.0f && fbx_turning ( third, first, p ) >= 0.0f )
			return true;

	}

	return false;

}

void models::fbx_triangulate ( const fbx_document& from, fbx_mesh_run& run, int32_t first, int32_t count ) {

	if ( count < 3 )
		return;

	if ( count == 3 || count > FBX_EARS_MOST ) {

		for ( int32_t i = 1; i + 1 < count; i++ ) {

			run.triangles.push ( first );
			run.triangles.push ( first + i );
			run.triangles.push ( first + i + 1 );

		}

		return;

	}

	float facing [ 3 ] = { 0.0f, 0.0f, 0.0f };

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t here = fbx_point_of ( from, run, first + i ) * 3;
		int32_t next = fbx_point_of ( from, run, first + ( i + 1 ) % count ) * 3;
		float h [ 3 ] = { fbx_number ( from, run.points, here ), fbx_number ( from, run.points, here + 1 ), fbx_number ( from, run.points, here + 2 ) };
		float n [ 3 ] = { fbx_number ( from, run.points, next ), fbx_number ( from, run.points, next + 1 ), fbx_number ( from, run.points, next + 2 ) };

		facing [ 0 ] += ( h [ 1 ] - n [ 1 ] ) * ( h [ 2 ] + n [ 2 ] );
		facing [ 1 ] += ( h [ 2 ] - n [ 2 ] ) * ( h [ 0 ] + n [ 0 ] );
		facing [ 2 ] += ( h [ 0 ] - n [ 0 ] ) * ( h [ 1 ] + n [ 1 ] );

	}

	int32_t drop = 2;

	if ( stock::abs ( facing [ 0 ] ) >= stock::abs ( facing [ 1 ] ) && stock::abs ( facing [ 0 ] ) >= stock::abs ( facing [ 2 ] ) )
		drop = 0;
	else if ( stock::abs ( facing [ 1 ] ) >= stock::abs ( facing [ 2 ] ) )
		drop = 1;

	int32_t u = ( drop + 1 ) % 3;
	int32_t v = ( drop + 2 ) % 3;

	if ( facing [ drop ] < 0.0f ) {

		int32_t swap = u;

		u = v;
		v = swap;

	}

	run.flat.clear ( );
	run.ring.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t point = fbx_point_of ( from, run, first + i ) * 3;

		run.flat.push ( fbx_number ( from, run.points, point + u ) );
		run.flat.push ( fbx_number ( from, run.points, point + v ) );
		run.ring.push ( i );

	}

	int32_t at = 1;

	while ( run.ring.count ( ) > 3 ) {

		int32_t size = run.ring.count ( );
		int32_t clipped = -1;

		for ( int32_t tries = 0; tries < size && clipped < 0; tries++ ) {

			int32_t i = ( at + tries ) % size;
			int32_t a = run.ring [ ( i + size - 1 ) % size ];
			int32_t b = run.ring [ i ];
			int32_t c = run.ring [ ( i + 1 ) % size ];

			if ( fbx_turning ( run.flat.data ( ) + a * 2, run.flat.data ( ) + b * 2, run.flat.data ( ) + c * 2 ) > 0.0f && !fbx_ear_blocked ( run, a, b, c ) )
				clipped = i;

		}

		if ( clipped < 0 )
			break;

		run.triangles.push ( first + run.ring [ ( clipped + size - 1 ) % size ] );
		run.triangles.push ( first + run.ring [ clipped ] );
		run.triangles.push ( first + run.ring [ ( clipped + 1 ) % size ] );
		run.ring.remove ( clipped );
		at = clipped % run.ring.count ( );

	}

	for ( int32_t i = 1; i + 1 < run.ring.count ( ); i++ ) {

		run.triangles.push ( first + run.ring [ 0 ] );
		run.triangles.push ( first + run.ring [ i ] );
		run.triangles.push ( first + run.ring [ i + 1 ] );

	}

}