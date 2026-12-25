#include "models/rounding/rounding.h"
#include "models/facets/facets.h"
#include "models/fitting/fitting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void models::round_steps::begin ( int32_t target ) {

	targets.push ( target );
	starts.push ( sources.count ( ) );

}

void models::round_steps::take ( int32_t source, float share ) {

	sources.push ( source );
	shares.push ( share );

}

bool models::rounding_apply ( model& made, int32_t times ) {

	rounding of;
	int64_t most = ROUNDING_CORNERS_MOST;

	times = stock::min ( times, ROUNDING_TIMES_MOST );

	for ( int32_t i = 0; i < times; i++ )
		most /= 4;

	if ( times <= 0 || made.indices.count ( ) % 3 != 0 || made.indices.count ( ) > most )
		return false;

	rounding_begin ( made, of );

	if ( of.mesh.parts.empty ( ) )
		return true;

	for ( int32_t i = 0; i < times; i++ ) {

		round_mesh finer;
		round_steps how;

		rounding_split ( of.mesh, finer, how );
		rounding_places ( how, of.places );
		rounding_holds ( how, of.holds );
		of.mesh = stock::move ( finer );
		of.steps.push ( stock::move ( how ) );

	}

	rounding_build ( of, made );

	return true;

}

void models::rounding_begin ( const model& from, rounding& out ) {

	stock::list < int32_t > groups;
	stock::list < int32_t > firsts;
	stock::list < int32_t > corners;
	stock::list < uint32_t > ring;
	stock::list < int32_t > points;
	stock::lookup seen;

	fitting_groups ( from, groups, firsts, corners );

	auto point_of = [ & ] ( const model_part& part, int32_t space, int32_t vertex ) {

		uint64_t key = static_cast < uint64_t > ( space ) << 32 | static_cast < uint64_t > ( groups [ vertex ] );
		int32_t found = stock::lookup_find ( seen, key );

		if ( found >= 0 )
			return found;

		round_hold hold;

		if ( part.skin >= 0 && vertex < from.binds.count ( ) )
			for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

				hold.joints [ k ] = from.binds [ vertex ].joints [ k ];
				hold.weights [ k ] = from.binds [ vertex ].weights [ k ];

			}

		found = out.vertex_of.count ( );
		stock::lookup_set ( seen, key, found );
		out.vertex_of.push ( vertex );
		out.holds.push ( hold );
		out.places.add ( fitting_position ( from, vertex ), 3 );

		return found;

	};

	for ( int32_t p = 0; p < from.parts.count ( ); p++ ) {

		const model_part& part = from.parts [ p ];
		bool whole = facets_whole ( part );
		int32_t faces = whole ? part.faces.count ( ) : part.index_count / 3;
		int32_t at = part.first_index;
		int32_t space = 0;

		while ( from.parts [ space ].node != part.node || from.parts [ space ].skin != part.skin )
			space++;

		for ( int32_t f = 0; f < faces; f++ ) {

			int32_t triangles = whole ? part.faces [ f ] : 1;
			bool ringed = facets_outline ( from.indices.data ( ) + at, triangles, ring );

			for ( int32_t t = 0; t < ( ringed ? 1 : triangles ); t++ ) {

				if ( !ringed ) {

					ring.clear ( );
					ring.add ( from.indices.data ( ) + at + t * 3, 3 );

				}

				points.clear ( );

				for ( uint32_t vertex : ring )
					points.push ( point_of ( part, space, static_cast < int32_t > ( vertex ) ) );

				rounding_face ( from, p, ring, points, out.mesh );

			}

			at += triangles * 3;

		}

	}

	out.mesh.starts.push ( out.mesh.corners.count ( ) );
	out.mesh.points = out.vertex_of.count ( );

}

void models::rounding_face ( const model& from, int32_t part, const stock::list < uint32_t >& ring, const stock::list < int32_t >& points, round_mesh& out ) {

	int32_t first = out.corners.count ( );
	int32_t count = points.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( points [ i ] == points [ ( i + 1 ) % count ] )
			continue;

		const model_vertex& one = from.vertices [ static_cast < int32_t > ( ring [ i ] ) ];

		out.corners.push ( points [ i ] );
		out.looks.add ( one.uv, 2 );

		for ( uint16_t tint : one.tint )
			out.looks.push ( model_tint_share ( tint ) );

	}

	if ( out.corners.count ( ) - first >= 3 ) {

		out.starts.push ( first );
		out.parts.push ( part );

		return;

	}

	out.corners.resize ( first );
	out.looks.resize ( first * ROUNDING_LOOKS );

}

void models::rounding_edges ( const round_mesh& from, stock::list < round_edge >& edges, stock::list < int32_t >& edge_of ) {

	stock::lookup seen;

	for ( int32_t f = 0; f < from.parts.count ( ); f++ ) {

		for ( int32_t c = from.starts [ f ]; c < from.starts [ f + 1 ]; c++ ) {

			int32_t a = from.corners [ c ];
			int32_t b = from.corners [ c + 1 < from.starts [ f + 1 ] ? c + 1 : from.starts [ f ] ];
			uint64_t key = static_cast < uint64_t > ( stock::min ( a, b ) ) << 32 | static_cast < uint64_t > ( stock::max ( a, b ) );
			int32_t found = stock::lookup_find ( seen, key );

			if ( found < 0 ) {

				round_edge made;

				made.ends [ 0 ] = a;
				made.ends [ 1 ] = b;
				found = edges.count ( );
				edges.push ( made );
				stock::lookup_set ( seen, key, found );

			}

			round_edge& one = edges [ found ];

			if ( one.count < 2 )
				one.faces [ one.count ] = f;

			one.count++;
			edge_of.push ( found );

		}

	}

}

void models::rounding_split ( const round_mesh& from, round_mesh& out, round_steps& how ) {

	stock::list < round_edge > edges;
	stock::list < int32_t > edge_of;

	rounding_edges ( from, edges, edge_of );
	how.before = from.points;
	how.after = from.points + edges.count ( ) + from.parts.count ( );

	for ( int32_t f = 0; f < from.parts.count ( ); f++ ) {

		int32_t first = from.starts [ f ];
		int32_t count = from.starts [ f + 1 ] - first;
		float share = 1.0f / static_cast < float > ( count );
		float middle [ ROUNDING_LOOKS ] = { };

		how.begin ( from.points + edges.count ( ) + f );

		for ( int32_t c = first; c < first + count; c++ ) {

			how.take ( from.corners [ c ], share );

			for ( int32_t k = 0; k < ROUNDING_LOOKS; k++ )
				middle [ k ] += from.looks [ c * ROUNDING_LOOKS + k ] * share;

		}

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t c = first + i;
			int32_t after = first + ( i + 1 ) % count;
			int32_t before = first + ( i + count - 1 ) % count;
			const float* own = from.looks.data ( ) + c * ROUNDING_LOOKS;
			const float* next = from.looks.data ( ) + after * ROUNDING_LOOKS;
			const float* last = from.looks.data ( ) + before * ROUNDING_LOOKS;
			float looks [ 4 * ROUNDING_LOOKS ];
			const int32_t corners [ 4 ] = { from.corners [ c ], from.points + edge_of [ c ], from.points + edges.count ( ) + f, from.points + edge_of [ before ] };

			for ( int32_t k = 0; k < ROUNDING_LOOKS; k++ ) {

				looks [ k ] = own [ k ];
				looks [ ROUNDING_LOOKS + k ] = ( own [ k ] + next [ k ] ) * 0.5f;
				looks [ 2 * ROUNDING_LOOKS + k ] = middle [ k ];
				looks [ 3 * ROUNDING_LOOKS + k ] = ( own [ k ] + last [ k ] ) * 0.5f;

			}

			out.starts.push ( out.corners.count ( ) );
			out.parts.push ( from.parts [ f ] );
			out.corners.add ( corners, 4 );
			out.looks.add ( looks, 4 * ROUNDING_LOOKS );

		}

	}

	out.starts.push ( out.corners.count ( ) );
	out.points = how.after;

	for ( int32_t e = 0; e < edges.count ( ); e++ ) {

		const round_edge& one = edges [ e ];
		bool inside = one.count == 2;

		how.begin ( from.points + e );
		how.take ( one.ends [ 0 ], inside ? 0.25f : 0.5f );
		how.take ( one.ends [ 1 ], inside ? 0.25f : 0.5f );

		for ( int32_t k = 0; inside && k < 2; k++ )
			how.take ( from.points + edges.count ( ) + one.faces [ k ], 0.25f );

	}

	rounding_points ( from, edges, how );
	how.starts.push ( how.sources.count ( ) );

}

void models::rounding_points ( const round_mesh& from, const stock::list < round_edge >& edges, round_steps& how ) {

	stock::list < round_around > around;
	stock::list < int32_t > firsts;
	stock::list < int32_t > near;

	around.fill ( from.points, round_around ( ) );
	firsts.fill ( from.points + 1, 0 );

	for ( int32_t point : from.corners )
		around [ point ].faces++;

	for ( const round_edge& one : edges ) {

		for ( int32_t k = 0; k < 2; k++ ) {

			round_around& at = around [ one.ends [ k ] ];

			at.edges++;

			if ( one.count == 2 )
				continue;

			if ( at.borders < 2 )
				at.next [ at.borders ] = one.ends [ 1 - k ];

			at.borders++;

		}

	}

	for ( int32_t p = 0; p < from.points; p++ )
		firsts [ p + 1 ] = firsts [ p ] + around [ p ].faces + around [ p ].edges;

	stock::list < int32_t > next = firsts;

	near.fill ( firsts [ from.points ], 0 );

	for ( int32_t f = 0; f < from.parts.count ( ); f++ )
		for ( int32_t c = from.starts [ f ]; c < from.starts [ f + 1 ]; c++ )
			near [ next [ from.corners [ c ] ]++ ] = from.points + edges.count ( ) + f;

	for ( const round_edge& one : edges )
		for ( int32_t k = 0; k < 2; k++ )
			near [ next [ one.ends [ k ] ]++ ] = one.ends [ 1 - k ];

	for ( int32_t p = 0; p < from.points; p++ ) {

		const round_around& at = around [ p ];
		bool smooth = at.borders == 0 && at.faces == at.edges && at.faces >= 3;
		bool border = at.borders == 2 && at.faces > 1 && at.edges == at.faces + 1;

		how.begin ( p );
		how.take ( p, smooth ? static_cast < float > ( at.faces - 2 ) / static_cast < float > ( at.faces ) : border ? 0.75f : 1.0f );

		for ( int32_t k = 0; border && k < 2; k++ )
			how.take ( at.next [ k ], 0.125f );

		float share = smooth ? 1.0f / ( static_cast < float > ( at.faces ) * static_cast < float > ( at.faces ) ) : 0.0f;

		for ( int32_t i = firsts [ p ]; smooth && i < firsts [ p + 1 ]; i++ )
			how.take ( near [ i ], share );

	}

}

void models::rounding_places ( const round_steps& how, stock::list < float >& places ) {

	stock::list < float > made;

	made.fill ( how.after * 3, 0.0f );

	for ( int32_t i = 0; i < how.targets.count ( ); i++ ) {

		float total [ 3 ] = { 0.0f, 0.0f, 0.0f };

		for ( int32_t s = how.starts [ i ]; s < how.starts [ i + 1 ]; s++ ) {

			const float* from = ( how.sources [ s ] < how.before ? places.data ( ) : made.data ( ) ) + how.sources [ s ] * 3;

			for ( int32_t k = 0; k < 3; k++ )
				total [ k ] += from [ k ] * how.shares [ s ];

		}

		for ( int32_t k = 0; k < 3; k++ )
			made [ how.targets [ i ] * 3 + k ] = total [ k ];

	}

	places = stock::move ( made );

}

void models::rounding_holds ( const round_steps& how, stock::list < round_hold >& holds ) {

	stock::list < round_hold > made;
	stock::list < float > sums;
	stock::list < int32_t > joints;
	stock::list < float > weights;

	made.fill ( how.after, round_hold ( ) );
	sums.fill ( MODEL_JOINTS_MOST, 0.0f );

	for ( int32_t i = 0; i < how.targets.count ( ); i++ ) {

		round_hold& into = made [ how.targets [ i ] ];
		float total = 0.0f;

		joints.clear ( );
		weights.clear ( );

		for ( int32_t s = how.starts [ i ]; s < how.starts [ i + 1 ]; s++ ) {

			const round_hold& from = how.sources [ s ] < how.before ? holds [ how.sources [ s ] ] : made [ how.sources [ s ] ];

			for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

				if ( !( from.weights [ k ] > 0.0f ) || from.joints [ k ] < 0 || from.joints [ k ] >= MODEL_JOINTS_MOST )
					continue;

				if ( sums [ from.joints [ k ] ] == 0.0f )
					joints.push ( from.joints [ k ] );

				sums [ from.joints [ k ] ] += from.weights [ k ] * how.shares [ s ];

			}

		}

		for ( int32_t joint : joints ) {

			weights.push ( sums [ joint ] );
			sums [ joint ] = 0.0f;

		}

		while ( joints.count ( ) < MODEL_INFLUENCES ) {

			joints.push ( 0 );
			weights.push ( 0.0f );

		}

		model_influences_keep ( joints.data ( ), weights.data ( ), joints.count ( ) );

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ )
			total += weights [ k ];

		for ( int32_t k = 0; k < MODEL_INFLUENCES && total > 0.0f; k++ ) {

			into.joints [ k ] = joints [ k ];
			into.weights [ k ] = weights [ k ] / total;

		}

	}

	holds = stock::move ( made );

}

void models::rounding_normals ( const rounding& of, stock::list < stock::vector3 >& out ) {

	out.fill ( of.mesh.points, stock::vector3 ( ) );

	for ( int32_t f = 0; f < of.mesh.parts.count ( ); f++ ) {

		const int32_t* ring = of.mesh.corners.data ( ) + of.mesh.starts [ f ];
		stock::vector3 one = fitting_read ( of.places.data ( ) + ring [ 2 ] * 3 ) - fitting_read ( of.places.data ( ) + ring [ 0 ] * 3 );
		stock::vector3 two = fitting_read ( of.places.data ( ) + ring [ 3 ] * 3 ) - fitting_read ( of.places.data ( ) + ring [ 1 ] * 3 );
		stock::vector3 facing = stock::cross ( one, two );

		for ( int32_t k = 0; k < 4; k++ )
			out [ ring [ k ] ] = out [ ring [ k ] ] + facing;

	}

	for ( stock::vector3& one : out ) {

		float size = stock::length ( one );

		one = size > 0.0f && stock::is_finite ( size ) ? one / size : stock::vector3 { 0.0f, 1.0f, 0.0f };

	}

}

void models::rounding_build ( const rounding& of, model& made ) {

	stock::list < stock::vector3 > normals;
	stock::list < model_vertex > vertices;
	stock::list < model_bind > binds;
	stock::list < uint32_t > indices;
	stock::list < int32_t > point_of;
	stock::list < int32_t > chain;
	stock::list < int32_t > heads;
	stock::list < model_morph > morphs;
	int32_t part = -1;

	rounding_normals ( of, normals );
	heads.fill ( of.mesh.points, -1 );

	for ( model_part& one : made.parts ) {

		one.first_index = 0;
		one.index_count = 0;
		one.faces.clear ( );

	}

	for ( int32_t f = 0; f < of.mesh.parts.count ( ); f++ ) {

		uint32_t ring [ 4 ] = { };

		if ( of.mesh.parts [ f ] != part )
			made.parts [ of.mesh.parts [ f ] ].first_index = indices.count ( );

		part = of.mesh.parts [ f ];

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t corner = of.mesh.starts [ f ] + k;
			int32_t point = of.mesh.corners [ corner ];
			const float* uv = of.mesh.looks.data ( ) + corner * ROUNDING_LOOKS;
			int32_t found = heads [ point ];
			uint16_t tint [ 4 ];

			for ( int32_t c = 0; c < 4; c++ )
				tint [ c ] = model_tint ( uv [ 2 + c ] );

			while ( found >= 0 && !( vertices [ found ].uv [ 0 ] == uv [ 0 ] && vertices [ found ].uv [ 1 ] == uv [ 1 ] && stock::bytes_equal ( vertices [ found ].tint, tint, sizeof ( tint ) ) ) )
				found = chain [ found ];

			if ( found < 0 ) {

				model_vertex one;

				fitting_write ( one.position, fitting_read ( of.places.data ( ) + point * 3 ) );
				fitting_write ( one.normal, normals [ point ] );
				one.uv [ 0 ] = uv [ 0 ];
				one.uv [ 1 ] = uv [ 1 ];
				stock::bytes_copy ( one.tint, tint, sizeof ( tint ) );

				if ( !made.binds.empty ( ) ) {

					model_bind bind;

					bind.skin = made.parts [ part ].skin;
					fitting_write ( bind.position, fitting_read ( one.position ) );
					fitting_write ( bind.normal, normals [ point ] );

					for ( int32_t w = 0; w < MODEL_INFLUENCES; w++ ) {

						bind.joints [ w ] = of.holds [ point ].joints [ w ];
						bind.weights [ w ] = of.holds [ point ].weights [ w ];

					}

					binds.push ( bind );

				}

				found = vertices.count ( );
				vertices.push ( one );
				point_of.push ( point );
				chain.push ( heads [ point ] );
				heads [ point ] = found;

			}

			ring [ k ] = static_cast < uint32_t > ( found );

		}

		const uint32_t corners [ 6 ] = { ring [ 0 ], ring [ 1 ], ring [ 2 ], ring [ 0 ], ring [ 2 ], ring [ 3 ] };

		indices.add ( corners, 6 );
		made.parts [ part ].index_count += 6;
		made.parts [ part ].faces.push ( 2 );

	}

	for ( const model_morph& morph : made.morphs ) {

		model_morph one;

		rounding_morph ( of, made, morph, point_of, one );

		if ( one.count > 0 )
			morphs.push ( stock::move ( one ) );

	}

	made.vertices = stock::move ( vertices );
	made.binds = stock::move ( binds );
	made.indices = stock::move ( indices );
	made.morphs = stock::move ( morphs );
	made.sways.clear ( );
	fitting_tangents ( made );

}

void models::rounding_morph ( const rounding& of, const model& before, const model_morph& morph, const stock::list < int32_t >& point_of, model_morph& out ) {

	const stock::list < float >* from [ 2 ] = { &morph.positions, &morph.normals };
	stock::list < float > moved [ 2 ];
	stock::list < int32_t > at;

	at.fill ( before.vertices.count ( ), -1 );

	for ( int32_t i = 0; i < morph.count; i++ ) {

		int32_t vertex = model_morph_vertex ( morph, i );

		if ( vertex >= 0 && vertex < at.count ( ) )
			at [ vertex ] = i;

	}

	for ( int32_t k = 0; k < 2; k++ ) {

		if ( from [ k ]->empty ( ) )
			continue;

		for ( int32_t vertex : of.vertex_of ) {

			const float none [ 3 ] = { 0.0f, 0.0f, 0.0f };

			moved [ k ].add ( at [ vertex ] >= 0 && at [ vertex ] * 3 + 2 < from [ k ]->count ( ) ? from [ k ]->data ( ) + at [ vertex ] * 3 : none, 3 );

		}

		for ( const round_steps& how : of.steps )
			rounding_places ( how, moved [ k ] );

	}

	out.node = morph.node;
	out.target = morph.target;
	out.bound = morph.bound;

	for ( int32_t v = 0; v < point_of.count ( ); v++ ) {

		bool still = true;

		for ( int32_t k = 0; k < 2; k++ )
			for ( int32_t a = 0; a < 3 && !moved [ k ].empty ( ); a++ )
				still = still && moved [ k ] [ point_of [ v ] * 3 + a ] == 0.0f;

		if ( still )
			continue;

		out.points.push ( v );

		if ( !moved [ 0 ].empty ( ) )
			out.positions.add ( moved [ 0 ].data ( ) + point_of [ v ] * 3, 3 );

		if ( !moved [ 1 ].empty ( ) )
			out.normals.add ( moved [ 1 ].data ( ) + point_of [ v ] * 3, 3 );

	}

	out.count = out.points.count ( );

}