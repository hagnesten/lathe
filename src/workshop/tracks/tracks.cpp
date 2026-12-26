#include "workshop/tracks/tracks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::tracks_line ( const lathe::path_3d& path, track_line& out ) {

	int32_t parts = lathe::path_parts ( path );
	int32_t fine = path.smooth ? TRACKS_FINE : 1;

	out = track_line ( );
	out.closed = parts > 2 && path.closed;

	for ( int32_t part = 0; part < parts; part++ )
		for ( int32_t i = part == 0 ? 0 : 1; i <= fine; i++ ) {

			lathe::vector3 spot = lathe::path_spot ( path, part, static_cast < float > ( i ) / static_cast < float > ( fine ) );
			stock::vector3 next = { spot.x, spot.y, spot.z };
			float gap = out.points.empty ( ) ? 0.0f : stock::length ( next - out.points.back ( ) );

			if ( !out.points.empty ( ) && gap < 1.0e-5f )
				continue;

			out.length += gap;
			out.points.push ( next );
			out.fars.push ( out.length );

		}

}

workshop::track_step workshop::tracks_at ( const track_line& line, float far, bool upright ) {

	track_step made;
	int32_t low = 0;
	int32_t high = line.points.count ( ) - 1;

	if ( high < 1 )
		return made;

	far = stock::clamp ( far, 0.0f, line.length );

	while ( high - low > 1 ) {

		int32_t middle = ( low + high ) / 2;

		if ( line.fars [ middle ] <= far )
			low = middle;
		else
			high = middle;

	}

	float gap = line.fars [ high ] - line.fars [ low ];
	float share = gap > 0.0f ? ( far - line.fars [ low ] ) / gap : 0.0f;
	stock::vector3 along = line.points [ high ] - line.points [ low ];
	int32_t last = line.points.count ( ) - 1;

	auto corner = [ & ] ( int32_t index ) {

		stock::vector3 before = index > 0 ? line.points [ index ] - line.points [ index - 1 ] : line.closed ? line.points [ last ] - line.points [ last - 1 ] : along;
		stock::vector3 after = index < last ? line.points [ index + 1 ] - line.points [ index ] : line.closed ? line.points [ 1 ] - line.points [ 0 ] : along;

		return stock::normalize ( stock::normalize ( before ) + stock::normalize ( after ) );

	};

	made.far = far;
	made.at = line.points [ low ] + along * share;
	along = corner ( low ) * ( 1.0f - share ) + corner ( high ) * share;

	if ( upright )
		along.y = 0.0f;

	if ( stock::length_squared ( along ) > 1.0e-12f )
		made.along = stock::normalize ( along );

	stock::vector3 side = stock::cross ( made.along, { 0.0f, 1.0f, 0.0f } );

	if ( stock::length_squared ( side ) > 1.0e-10f )
		made.side = stock::normalize ( side );

	made.up = stock::normalize ( stock::cross ( made.side, made.along ) );

	return made;

}

int32_t workshop::tracks_count ( float length, float spacing ) {

	if ( length <= 0.0f || spacing <= 0.0f )
		return 0;

	return stock::clamp ( static_cast < int32_t > ( stock::min ( length / spacing + 0.5f, static_cast < float > ( TRACKS_STEPS_MOST ) ) ), 1, TRACKS_STEPS_MOST );

}

void workshop::tracks_vertex ( models::model& into, stock::vector3 at, stock::vector3 normal, float u, float v ) {

	models::model_vertex& vertex = into.vertices.emplace ( );

	vertex.position [ 0 ] = at.x;
	vertex.position [ 1 ] = at.y;
	vertex.position [ 2 ] = at.z;
	vertex.normal [ 0 ] = normal.x;
	vertex.normal [ 1 ] = normal.y;
	vertex.normal [ 2 ] = normal.z;
	vertex.uv [ 0 ] = u;
	vertex.uv [ 1 ] = v;

}

void workshop::tracks_strip ( const track_line& line, const lathe::path_3d& path, const track_rise& rise, models::model& out ) {

	int32_t steps = tracks_count ( line.length, stock::max ( path.spacing, 0.25f ) );
	bool water = path.kind == lathe::PATH_RIVER;
	float width = stock::max ( path.width, 0.01f );
	float thick = water ? 0.0f : stock::max ( path.thick, 0.0f );
	stock::list < stock::vector3 > tops;

	out = models::model ( );

	if ( steps < 1 )
		return;

	for ( int32_t i = 0; i <= steps; i++ ) {

		track_step step = tracks_at ( line, line.length * static_cast < float > ( i ) / static_cast < float > ( steps ), false );
		stock::vector3 middle = step.at;

		if ( water && ( !path.ground || !rise.height || !rise.height ( rise.self, middle, path.lift ) ) )
			middle.y += path.lift;

		for ( int32_t j = 0; j <= TRACKS_ACROSS; j++ ) {

			stock::vector3 spot = step.at + step.side * ( ( static_cast < float > ( j ) / static_cast < float > ( TRACKS_ACROSS ) - 0.5f ) * width );

			if ( water )
				spot.y = middle.y;
			else if ( !path.ground || !rise.height || !rise.height ( rise.self, spot, path.lift ) )
				spot.y += path.lift;

			tops.push ( spot );

		}

	}

	int32_t across = TRACKS_ACROSS + 1;

	for ( int32_t i = 0; i <= steps; i++ ) {

		float far = line.length * static_cast < float > ( i ) / static_cast < float > ( steps );
		int32_t before = i > 0 ? i - 1 : line.closed ? steps - 1 : 0;
		int32_t after = i < steps ? i + 1 : line.closed ? 1 : steps;

		for ( int32_t j = 0; j < across; j++ ) {

			stock::vector3 along = tops [ after * across + j ] - tops [ before * across + j ];
			stock::vector3 side = tops [ i * across + stock::min ( j + 1, TRACKS_ACROSS ) ] - tops [ i * across + stock::max ( j - 1, 0 ) ];
			stock::vector3 normal = stock::normalize ( stock::cross ( side, along ) );

			tracks_vertex ( out, tops [ i * across + j ], stock::length_squared ( normal ) > 0.0f ? normal : stock::vector3 { 0.0f, 1.0f, 0.0f }, static_cast < float > ( j ) / static_cast < float > ( TRACKS_ACROSS ), far / width );

		}

	}

	auto quad = [ & ] ( int32_t a, int32_t b, int32_t c, int32_t d ) {

		const int32_t corners [ 6 ] = { a, b, c, a, c, d };

		for ( int32_t corner : corners )
			out.indices.push ( static_cast < uint32_t > ( corner ) );

	};

	for ( int32_t i = 0; i < steps; i++ )
		for ( int32_t j = 0; j < TRACKS_ACROSS; j++ )
			quad ( i * across + j, i * across + j + 1, ( i + 1 ) * across + j + 1, ( i + 1 ) * across + j );

	stock::vector3 down = { 0.0f, -thick, 0.0f };

	auto wall = [ & ] ( stock::vector3 a, stock::vector3 b, float from, float to ) {

		int32_t first = out.vertices.count ( );
		stock::vector3 normal = stock::normalize ( stock::cross ( down, b - a ) );

		tracks_vertex ( out, a, normal, from, 0.0f );
		tracks_vertex ( out, a + down, normal, from, thick / width );
		tracks_vertex ( out, b + down, normal, to, thick / width );
		tracks_vertex ( out, b, normal, to, 0.0f );
		quad ( first, first + 1, first + 2, first + 3 );

	};

	for ( int32_t i = 0; thick > 0.0f && i < steps; i++ ) {

		float from = line.length * static_cast < float > ( i ) / static_cast < float > ( steps ) / width;
		float to = line.length * static_cast < float > ( i + 1 ) / static_cast < float > ( steps ) / width;

		wall ( tops [ i * across + TRACKS_ACROSS ], tops [ ( i + 1 ) * across + TRACKS_ACROSS ], from, to );
		wall ( tops [ ( i + 1 ) * across ], tops [ i * across ], to, from );

	}

	for ( int32_t j = 0; thick > 0.0f && !line.closed && j < TRACKS_ACROSS; j++ ) {

		float from = static_cast < float > ( j ) / static_cast < float > ( TRACKS_ACROSS );
		float to = static_cast < float > ( j + 1 ) / static_cast < float > ( TRACKS_ACROSS );

		wall ( tops [ j ], tops [ j + 1 ], from, to );
		wall ( tops [ steps * across + j + 1 ], tops [ steps * across + j ], to, from );

	}

	models::model_part& part = out.parts.emplace ( );
	const float colors [ 2 ] [ 3 ] = { { 0.2f, 0.2f, 0.21f }, { 0.05f, 0.16f, 0.2f } };

	part.index_count = out.indices.count ( );
	part.rough = water ? 0.08f : 0.9f;

	for ( int32_t i = 0; i < 3; i++ )
		part.color [ i ] = colors [ water ? 1 : 0 ] [ i ];

	models::model_tangents ( out, 0, 0 );
	models::model_bounds ( out );

}

bool workshop::tracks_bend ( const track_line& line, const lathe::path_3d& path, const track_rise& rise, const models::model& from, models::model& out, stock::text& why ) {

	float low = 0.0f;
	float high = 0.0f;

	for ( int32_t i = 0; i < from.vertices.count ( ); i++ ) {

		float x = from.vertices [ i ].position [ 0 ];

		low = i == 0 ? x : stock::min ( low, x );
		high = i == 0 ? x : stock::max ( high, x );

	}

	float reach = high - low;

	if ( reach < 1.0e-4f ) {

		why = stock::text ( "the model has no length along x to lay along the path" );

		return false;

	}

	int32_t copies = tracks_count ( line.length, reach );

	if ( copies < 1 || static_cast < int64_t > ( copies ) * from.vertices.count ( ) > TRACKS_VERTICES_MOST || static_cast < int64_t > ( copies ) * from.indices.count ( ) > TRACKS_VERTICES_MOST * 6ll ) {

		why = stock::text ( "the model has too many points to be repeated along a path this long" );

		return false;

	}

	out = models::model ( );
	out.images = from.images;

	float share = line.length / static_cast < float > ( copies );

	for ( int32_t copy = 0; copy < copies; copy++ )
		for ( const models::model_vertex& vertex : from.vertices ) {

			track_step step = tracks_at ( line, share * ( static_cast < float > ( copy ) + ( vertex.position [ 0 ] - low ) / reach ), false );
			stock::vector3 base = step.at + step.side * vertex.position [ 2 ];
			models::model_vertex& made = out.vertices.emplace ( );

			made = vertex;

			if ( !path.ground || !rise.height || !rise.height ( rise.self, base, path.lift ) )
				base.y += path.lift;

			base = base + step.up * vertex.position [ 1 ];

			auto turned = [ & ] ( const float* way, float* into ) {

				stock::vector3 made_way = stock::normalize ( step.along * way [ 0 ] + step.up * way [ 1 ] + step.side * way [ 2 ] );

				into [ 0 ] = made_way.x;
				into [ 1 ] = made_way.y;
				into [ 2 ] = made_way.z;

			};

			made.position [ 0 ] = base.x;
			made.position [ 1 ] = base.y;
			made.position [ 2 ] = base.z;
			turned ( vertex.normal, made.normal );
			turned ( vertex.tangent, made.tangent );

		}

	for ( const models::model_part& each : from.parts ) {

		models::model_part part = each;

		part.first_index = out.indices.count ( );
		part.node = -1;
		part.skin = -1;
		part.level_count = 0;
		part.faces.clear ( );

		for ( int32_t copy = 0; copy < copies; copy++ )
			for ( int32_t i = 0; i < each.index_count; i++ )
				out.indices.push ( from.indices [ each.first_index + i ] + static_cast < uint32_t > ( copy * from.vertices.count ( ) ) );

		part.index_count = out.indices.count ( ) - part.first_index;
		out.parts.push ( stock::move ( part ) );

	}

	models::model_bounds ( out );

	return true;

}