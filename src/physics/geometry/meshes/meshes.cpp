#include "physics/geometry/meshes/meshes.h"
#include "physics/geometry/fields/fields.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::meshes_build ( const stock::vector3* points, int32_t point_count, const int32_t* corners, int32_t face_count, mesh& out, stock::text& why ) {

	stock::list < int32_t > where;

	out = mesh ( );

	if ( point_count < 3 || point_count > MESHES_POINTS_MOST || face_count < 1 ) {

		why = "a mesh collider needs at least one triangle and at most 16777216 points";

		return false;

	}

	for ( int32_t i = 0; i < face_count * 3; i++ ) {

		if ( corners [ i ] < 0 || corners [ i ] >= point_count ) {

			why = "a triangle of the mesh names a point it does not have";

			return false;

		}

	}

	meshes_weld ( points, point_count, out, where );
	out.faces.reserve ( face_count );

	for ( int32_t f = 0; f < face_count; f++ ) {

		mesh_face made;

		for ( int32_t c = 0; c < 3; c++ )
			made.corners [ c ] = where [ corners [ f * 3 + c ] ];

		stock::vector3 a = out.points [ made.corners [ 0 ] ];
		stock::vector3 across = stock::cross ( out.points [ made.corners [ 1 ] ] - a, out.points [ made.corners [ 2 ] ] - a );
		float size = stock::length ( across );

		if ( !( size > FRAMES_TINY ) )
			continue;

		made.source = f;
		made.normal = across / size;
		made.offset = stock::dot ( made.normal, a );
		out.faces.push ( made );

	}

	if ( out.faces.empty ( ) ) {

		why = "every triangle of the mesh is flat to a line";

		return false;

	}

	meshes_sort ( out );
	meshes_join ( out );

	return true;

}

void physics::meshes_weld ( const stock::vector3* points, int32_t count, mesh& out, stock::list < int32_t >& where ) {

	stock::list < int32_t > order;
	bounds box;

	order.resize ( count );
	where.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		order [ i ] = i;
		box = bounds_add ( box, points [ i ] );

	}

	out.center = ( box.least + box.most ) * 0.5f;
	out.half = ( box.most - box.least ) * 0.5f;
	stock::sort_stable ( order, [ & ] ( int32_t x, int32_t y ) {

		stock::vector3 a = points [ x ];
		stock::vector3 b = points [ y ];

		return a.x < b.x || ( a.x == b.x && ( a.y < b.y || ( a.y == b.y && a.z < b.z ) ) );

	} );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 here = points [ order [ i ] ];

		if ( i == 0 || !( here == points [ order [ i - 1 ] ] ) )
			out.points.push ( here - out.center );

		where [ order [ i ] ] = out.points.count ( ) - 1;

	}

}

int32_t physics::meshes_count ( const mesh& of ) {

	return of.field.columns > 0 ? of.field.columns * of.field.rows * 2 : of.faces.count ( );

}

bool physics::meshes_hole ( const mesh& of, int32_t face ) {

	return !of.field.holes.empty ( ) && of.field.holes [ face / 2 ];

}

const physics::mesh_face& physics::meshes_face ( const mesh& of, int32_t face, mesh_face& room ) {

	if ( of.field.columns == 0 )
		return of.faces [ face ];

	fields_face ( of, face, room );

	return room;

}

stock::vector3 physics::meshes_point ( const mesh& of, int32_t point ) {

	return of.field.columns > 0 ? fields_point ( of, point ) : of.points [ point ];

}

physics::mesh_edge physics::meshes_edge ( stock::vector3 mine, stock::vector3 beside, stock::vector3 along ) {

	return stock::dot ( stock::cross ( mine, beside ), along ) > MESHES_FLAT || stock::dot ( mine, beside ) < -0.999f ? mesh_edge::RIDGE : mesh_edge::FLAT;

}

stock::vector3 physics::meshes_middle ( const mesh& of, const mesh_face& face ) {

	return ( of.points [ face.corners [ 0 ] ] + of.points [ face.corners [ 1 ] ] + of.points [ face.corners [ 2 ] ] ) / 3.0f;

}

int32_t physics::meshes_split ( mesh& of, int32_t from, int32_t to ) {

	bounds middles;

	for ( int32_t f = from; f < to; f++ )
		middles = bounds_add ( middles, meshes_middle ( of, of.faces [ f ] ) );

	stock::vector3 size = middles.most - middles.least;
	stock::vector3 center = ( middles.least + middles.most ) * 0.5f;
	stock::vector3 axis = size.x >= size.y && size.x >= size.z ? stock::vector3 { 1.0f, 0.0f, 0.0f } : size.y >= size.z ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, 1.0f };
	float wall = stock::dot ( axis, center );
	int32_t split = from;

	for ( int32_t f = from; f < to; f++ ) {

		if ( stock::dot ( axis, meshes_middle ( of, of.faces [ f ] ) ) < wall ) {

			stock::swap ( of.faces [ f ], of.faces [ split ] );
			split++;

		}

	}

	int32_t least = ( to - from ) / 16 + 1;

	return split - from < least || to - split < least ? from + ( to - from ) / 2 : split;

}

void physics::meshes_sort ( mesh& of ) {

	stock::list < mesh_span > waiting;
	stock::list < int32_t > above;

	waiting.push ( mesh_span { 0, of.faces.count ( ) } );

	while ( !waiting.empty ( ) ) {

		mesh_span span = waiting.back ( );

		waiting.pop ( );

		while ( !above.empty ( ) && of.nodes [ above.back ( ) ].first + of.nodes [ above.back ( ) ].count <= span.from ) {

			of.nodes [ above.back ( ) ].next = of.nodes.count ( );
			above.pop ( );

		}

		int32_t index = of.nodes.count ( );
		mesh_node& made = of.nodes.emplace ( );

		made.first = span.from;
		made.count = span.to - span.from;

		for ( int32_t f = span.from; f < span.to; f++ )
			for ( int32_t c : of.faces [ f ].corners )
				made.box = bounds_add ( made.box, of.points [ c ] );

		above.push ( index );

		if ( made.count <= MESHES_LEAF )
			continue;

		int32_t split = meshes_split ( of, span.from, span.to );

		waiting.push ( mesh_span { split, span.to } );
		waiting.push ( mesh_span { span.from, split } );

	}

	for ( int32_t node : above )
		of.nodes [ node ].next = of.nodes.count ( );

}

void physics::meshes_join ( mesh& of ) {

	stock::list < mesh_half_edge > edges;

	edges.reserve ( of.faces.count ( ) * 3 );

	for ( int32_t f = 0; f < of.faces.count ( ); f++ ) {

		mesh_face& face = of.faces [ f ];

		for ( int32_t s = 0; s < 3; s++ ) {

			int32_t from = face.corners [ s ];
			int32_t to = face.corners [ ( s + 1 ) % 3 ];
			stock::vector3 along = stock::normalize ( of.points [ to ] - of.points [ from ] );

			face.sides [ s ] = stock::cross ( along, face.normal );
			face.far [ s ] = face.sides [ s ];
			face.past [ s ] = -face.normal;
			edges.push ( mesh_half_edge { ( static_cast < uint64_t > ( stock::min ( from, to ) ) << 32 ) | static_cast < uint64_t > ( stock::max ( from, to ) ), f, s } );

		}

	}

	stock::sort_stable ( edges, [ ] ( const mesh_half_edge& x, const mesh_half_edge& y ) {

		return x.key < y.key;

	} );

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t end = i + 1;

		while ( end < edges.count ( ) && edges [ end ].key == edges [ i ].key )
			end++;

		if ( end - i == 2 ) {

			for ( int32_t k = 0; k < 2; k++ ) {

				const mesh_half_edge& mine = edges [ i + k ];
				const mesh_half_edge& other = edges [ i + 1 - k ];
				mesh_face& face = of.faces [ mine.face ];
				const mesh_face& beside = of.faces [ other.face ];

				if ( face.corners [ mine.side ] == beside.corners [ other.side ] )
					continue;

				stock::vector3 along = stock::normalize ( of.points [ face.corners [ ( mine.side + 1 ) % 3 ] ] - of.points [ face.corners [ mine.side ] ] );

				face.edges [ mine.side ] = meshes_edge ( face.normal, beside.normal, along );
				face.far [ mine.side ] = beside.normal;
				face.past [ mine.side ] = stock::cross ( along, beside.normal );

			}

		}

		i = end;

	}

}

void physics::meshes_corners ( const mesh& of, int32_t face, stock::vector3* out ) {

	int32_t field_corners [ 3 ];

	if ( of.field.columns > 0 )
		fields_corners ( of.field, face, field_corners );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = meshes_point ( of, of.field.columns > 0 ? field_corners [ c ] : of.faces [ face ].corners [ c ] );

}

void physics::meshes_find ( const mesh& of, const bounds& area, stock::list < int32_t >& out ) {

	if ( of.field.columns > 0 )
		fields_find ( of, area, out );

	for ( int32_t n = 0; n < of.nodes.count ( ); ) {

		const mesh_node& node = of.nodes [ n ];

		if ( !bounds_overlap ( node.box, area ) ) {

			n = node.next;

			continue;

		}

		if ( node.count <= MESHES_LEAF ) {

			for ( int32_t f = node.first; f < node.first + node.count; f++ ) {

				bounds box;

				for ( int32_t c : of.faces [ f ].corners )
					box = bounds_add ( box, of.points [ c ] );

				if ( bounds_overlap ( box, area ) )
					out.push ( f );

			}

		}

		n++;

	}

}

void physics::meshes_find_along ( const mesh& of, stock::vector3 from, stock::vector3 way, stock::list < int32_t >& out ) {

	if ( of.field.columns > 0 )
		fields_find_along ( of, from, way, out );

	for ( int32_t n = 0; n < of.nodes.count ( ); ) {

		const mesh_node& node = of.nodes [ n ];

		if ( !bounds_ray ( bounds_grow ( node.box, MESHES_LEAN ), from, way, 1.0f ) ) {

			n = node.next;

			continue;

		}

		for ( int32_t f = node.first; node.count <= MESHES_LEAF && f < node.first + node.count; f++ )
			out.push ( f );

		n++;

	}

}

bool physics::meshes_ray ( const mesh& of, int32_t face, stock::vector3 from, stock::vector3 way, float& fraction, bool& front ) {

	mesh_face room;
	const mesh_face& one = meshes_face ( of, face, room );
	float rate = stock::dot ( one.normal, way );
	bool above = false;
	bool below = false;

	if ( rate == 0.0f )
		return false;

	for ( int32_t s = 0; s < 3; s++ ) {

		int32_t a = one.corners [ s ];
		int32_t b = one.corners [ ( s + 1 ) % 3 ];
		float turn = stock::dot ( way, stock::cross ( meshes_point ( of, stock::min ( a, b ) ) - from, meshes_point ( of, stock::max ( a, b ) ) - from ) );

		turn = a < b ? turn : -turn;
		above = above || turn > 0.0f;
		below = below || turn < 0.0f;

	}

	front = rate < 0.0f;

	if ( front ? above : below )
		return false;

	fraction = ( one.offset - stock::dot ( one.normal, from ) ) / rate;

	return fraction >= 0.0f && fraction <= 1.0f;

}

physics::mesh_lean physics::meshes_lean ( const mesh_face& face, stock::vector3 direction ) {

	mesh_lean made = mesh_lean::KEEP;

	for ( int32_t s = 0; s < 3; s++ ) {

		if ( stock::dot ( direction, face.sides [ s ] ) <= MESHES_LEAN )
			continue;

		if ( face.edges [ s ] == mesh_edge::FLAT )
			made = mesh_lean::FACE;
		else if ( stock::dot ( direction, face.past [ s ] ) > MESHES_LEAN )
			return mesh_lean::DROP;

	}

	return stock::dot ( direction, face.normal ) < -MESHES_LEAN && made == mesh_lean::KEEP ? mesh_lean::DROP : made;

}