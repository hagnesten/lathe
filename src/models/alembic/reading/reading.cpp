#include "models/alembic/reading/reading.h"
#include "models/alembic/patches/patches.h"
#include "models/usd/motion/motion.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/writer/writer.h"

int32_t models::alembic_values::at ( int32_t point, int32_t corner ) const {

	int32_t place = corners ? corner : points ? point : 0;

	if ( indices.empty ( ) )
		return place;

	return place < indices.count ( ) ? indices [ place ] : -1;

}

bool models::alembic_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( gather_file ( path, bytes ) )
		return alembic_read ( bytes.data ( ), bytes.count ( ), out, why );

	out = model ( );
	why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

	return false;

}

bool models::alembic_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	alembic_scene in;

	out = model ( );

	bool fine = archive_open ( bytes, size, in.from ) && alembic_nodes ( in, out );

	for ( int32_t i = 0; i < in.from.objects.count ( ) && fine; i++ ) {

		const stock::text& schema = in.from.objects [ i ].schema;

		if ( schema.starts ( "AbcGeom_PolyMesh" ) || schema.starts ( "AbcGeom_SubD" ) )
			fine = alembic_build ( in, i, out );
		else if ( alembic_strand ( schema ) )
			fine = alembic_strands ( in, i, out );
		else if ( alembic_patch ( schema ) )
			fine = alembic_patches ( in, i, out );

	}

	if ( fine && alembic_clip ( in, out ) )
		return gather_finish ( out, why );

	out = model ( );
	why = in.from.why;

	return false;

}

bool models::alembic_nodes ( alembic_scene& in, model& out ) {

	in.node_of.fill ( in.from.objects.count ( ), -1 );

	for ( int32_t i = 0; i < in.from.objects.count ( ); i++ ) {

		const archive_object& object = in.from.objects [ i ];
		stock::list < archive_property > values;
		model_node made;
		stock::text schema = object.schema;
		bool mesh = schema.starts ( "AbcGeom_PolyMesh" ) || schema.starts ( "AbcGeom_SubD" ) || alembic_strand ( schema ) || alembic_patch ( schema );
		bool placed = schema.starts ( "AbcGeom_Xform" );

		made.parent = object.parent >= 0 ? in.node_of [ object.parent ] : -1;
		in.steps.push ( stock::list < archive_property > ( ) );
		in.node_of [ i ] = made.parent;

		if ( !placed && !mesh )
			continue;

		if ( placed ) {

			stock::list < double > inherits;

			if ( !alembic_inner ( in.from, object, ".xform", values ) || !alembic_local ( in.from, values, 0, made.matrix ) )
				return false;

			const archive_property* follows = archive_find ( values, ".inherits" );

			if ( follows && !archive_doubles ( in.from, *follows, 0, inherits ) )
				return false;

			if ( !inherits.empty ( ) && inherits [ 0 ] == 0.0 )
				made.parent = -1;

			in.steps [ i ] = stock::move ( values );

		}

		made.name = object.name;
		made.rest = model_split ( made.matrix );
		made.rest_world = made.parent >= 0 ? out.nodes [ made.parent ].rest_world * stock::transform_matrix ( made.rest ) : stock::transform_matrix ( made.rest );

		if ( !stock::invert ( made.rest_world, made.rest_inverse ) )
			made.rest_inverse = stock::matrix4 ( );

		in.node_of [ i ] = out.nodes.count ( );
		out.nodes.push ( stock::move ( made ) );

	}

	return true;

}

bool models::alembic_local ( archive& from, const stock::list < archive_property >& values, int32_t sample, stock::matrix4& out ) {

	const archive_property* kinds = archive_find ( values, ".ops" );
	const archive_property* numbers = archive_find ( values, ".vals" );
	stock::list < int32_t > steps;
	stock::list < double > given;
	int32_t at = 0;

	out = stock::matrix4 ( );

	if ( !kinds || !numbers )
		return true;

	if ( !archive_wholes ( from, *kinds, sample, steps ) || !archive_doubles ( from, *numbers, sample, given ) )
		return false;

	for ( int32_t step : steps ) {

		int32_t size = alembic_step_size ( step >> 4 );

		if ( size == 0 || at + size > given.count ( ) )
			return archive_fail ( from, "an object is placed by steps that do not fit their numbers" );

		out = out * alembic_step ( step >> 4, given.data ( ) + at );
		at += size;

	}

	for ( const stock::vector4& column : out.columns )
		if ( !stock::is_finite ( column.x ) || !stock::is_finite ( column.y ) || !stock::is_finite ( column.z ) || !stock::is_finite ( column.w ) )
			return archive_fail ( from, "an object is placed nowhere" );

	return true;

}

int32_t models::alembic_step_size ( int32_t kind ) {

	const int32_t sizes [ 7 ] = { 3, 3, 4, 16, 1, 1, 1 };

	return kind >= 0 && kind < 7 ? sizes [ kind ] : 0;

}

stock::matrix4 models::alembic_step ( int32_t kind, const double* values ) {

	stock::matrix4 made;
	float first = static_cast < float > ( values [ 0 ] );

	if ( kind == 0 )
		return stock::scaling ( stock::vector3 { first, static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) } );

	if ( kind == 1 )
		return stock::translation ( stock::vector3 { first, static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) } );

	if ( kind == 2 ) {

		stock::transform turned;

		turned.rotation = stock::normalize ( stock::axis_angle ( stock::normalize ( stock::vector3 { first, static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) } ), stock::radians ( static_cast < float > ( values [ 3 ] ) ) ) );
		return stock::transform_matrix ( turned );

	}

	if ( kind > 3 )
		return kind == 4 ? stock::rotation_x ( stock::radians ( first ) ) : kind == 5 ? stock::rotation_y ( stock::radians ( first ) ) : stock::rotation_z ( stock::radians ( first ) );

	for ( int32_t c = 0; c < 4; c++ )
		made.columns [ c ] = stock::vector4 { static_cast < float > ( values [ c * 4 ] ), static_cast < float > ( values [ c * 4 + 1 ] ), static_cast < float > ( values [ c * 4 + 2 ] ), static_cast < float > ( values [ c * 4 + 3 ] ) };

	return made;

}

void models::alembic_span ( alembic_scene& in, const archive_property& one ) {

	double first = archive_time ( in.from, one, 0 );
	double last = archive_time ( in.from, one, one.samples - 1 );

	in.start = in.moves ? stock::min ( in.start, first ) : first;
	in.end = in.moves ? stock::max ( in.end, last ) : last;
	in.moves = true;

}

bool models::alembic_inner ( archive& from, const archive_object& object, const char* name, stock::list < archive_property >& out ) {

	stock::list < archive_property > outer;

	out.clear ( );

	if ( !archive_properties ( from, object.values, outer ) )
		return false;

	const archive_property* found = archive_find ( outer, name );

	return !found || ( found->kind == archive_kind::COMPOUND ? archive_properties ( from, found->group, out ) : archive_fail ( from, "a value in it is damaged" ) );

}

bool models::alembic_values_read ( archive& from, const stock::list < archive_property >& geometry, const char* name, int32_t width, int32_t sample, alembic_values& out ) {

	const archive_property* found = archive_find ( geometry, name );
	stock::list < archive_property > inner;

	out = alembic_values ( );

	if ( !found )
		return true;

	stock::text scope = archive_note ( found->notes, "geoScope" );

	if ( found->kind == archive_kind::COMPOUND ) {

		if ( !archive_properties ( from, found->group, inner ) )
			return false;

		const archive_property* values = archive_find ( inner, ".vals" );
		const archive_property* indices = archive_find ( inner, ".indices" );

		if ( !values || ( indices && !archive_wholes ( from, *indices, sample, out.indices ) ) || !archive_reals ( from, *values, sample, out.values ) )
			return archive_fail ( from, "a value in it is damaged" );

	} else if ( !archive_reals ( from, *found, sample, out.values ) ) {

		return false;

	}

	out.corners = scope == "fvr";
	out.points = scope == "var" || scope == "vtx";

	for ( int32_t& index : out.indices )
		if ( index < 0 || index >= out.values.count ( ) / width )
			index = -1;

	return true;

}

bool models::alembic_build ( alembic_scene& in, int32_t object, model& out ) {

	stock::list < archive_property > geometry;
	stock::list < float > places;
	stock::list < int32_t > sizes;
	stock::list < int32_t > corners;
	stock::list < int32_t > looks;
	stock::list < int32_t > normal_of;
	alembic_values normals;
	alembic_values uvs;
	alembic_mesh mesh;
	int32_t node = in.node_of [ object ];
	int32_t from = 0;

	if ( !alembic_inner ( in.from, in.from.objects [ object ], ".geom", geometry ) )
		return false;

	const archive_property* points = archive_find ( geometry, "P" );
	const archive_property* counts = archive_find ( geometry, ".faceCounts" );
	const archive_property* faces = archive_find ( geometry, ".faceIndices" );
	const archive_property* facing = archive_find ( geometry, "N" );

	if ( !points || !counts || !faces || points->samples == 0 || node < 0 )
		return true;

	if ( !archive_reals ( in.from, *points, 0, places ) || !archive_wholes ( in.from, *counts, 0, sizes ) || !archive_wholes ( in.from, *faces, 0, corners ) )
		return false;

	if ( !alembic_values_read ( in.from, geometry, "N", 3, 0, normals ) || !alembic_values_read ( in.from, geometry, "uv", 2, 0, uvs ) || !alembic_looks ( in, object, sizes.count ( ), looks ) )
		return false;

	const stock::matrix4& world = out.nodes [ node ].rest_world;
	stock::matrix3 turning;
	int32_t count = places.count ( ) / 3;
	int32_t facings = normals.values.count ( ) / 3;
	int32_t spreads = uvs.values.count ( ) / 2;

	if ( !stock::normal_matrix ( world, turning ) )
		turning = stock::upper ( world );

	in.shape.positions.clear ( );
	in.shape.normals.clear ( );
	in.shape.flats.clear ( );
	in.shape.smoothed = false;
	in.shape.smooth = facings == 0;
	in.shape.uvs = uvs.values;

	for ( stock::list < gathered_corner >& group : in.shape.groups )
		group.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 at = stock::transform_point ( world, stock::vector3 { places [ i * 3 ], places [ i * 3 + 1 ], places [ i * 3 + 2 ] } );
		const float parts [ 3 ] = { at.x, at.y, at.z };

		in.shape.positions.add ( parts, 3 );

	}

	for ( int32_t i = 0; i < facings; i++ ) {

		stock::vector3 at = stock::normalize ( turning * stock::vector3 { normals.values [ i * 3 ], normals.values [ i * 3 + 1 ], normals.values [ i * 3 + 2 ] } );
		const float parts [ 3 ] = { at.x, at.y, at.z };

		in.shape.normals.add ( parts, 3 );

	}

	for ( int32_t f = 0; f < sizes.count ( ); f++ ) {

		if ( sizes [ f ] < 0 || sizes [ f ] > corners.count ( ) - from )
			return archive_fail ( in.from, "a mesh has faces with more corners than it lists" );

		in.shape.face.clear ( );

		for ( int32_t k = sizes [ f ] - 1; k >= 0; k-- ) {

			gathered_corner one;

			one.position = corners [ from + k ];
			one.normal = facings > 0 ? normals.at ( one.position, from + k ) : -1;
			one.uv = spreads > 0 ? uvs.at ( one.position, from + k ) : -1;

			if ( one.position < 0 || one.position >= count )
				return archive_fail ( in.from, "a face stands on a point that is not there" );

			if ( one.normal >= facings )
				one.normal = -1;

			if ( one.uv >= spreads )
				one.uv = -1;

			in.shape.face.push ( one );

		}

		from += sizes [ f ];
		in.shape.look = looks [ f ];

		if ( in.shape.face.count ( ) >= 3 )
			gather_face ( in.shape );

	}

	int32_t base = out.vertices.count ( );
	int32_t first_part = out.parts.count ( );
	stock::text why;

	if ( !gather_build ( in.shape, stock::text ( ), node, -1, out, why ) )
		return archive_fail ( in.from, why.get ( ) );

	normal_of.fill ( out.vertices.count ( ) - base, -1 );

	for ( int32_t g = 0, p = first_part; g < in.shape.groups.count ( ); g++ ) {

		const stock::list < gathered_corner >& group = in.shape.groups [ g ];

		for ( int32_t k = 0; k < group.count ( ); k++ )
			normal_of [ static_cast < int32_t > ( out.indices [ out.parts [ p ].first_index + k ] ) - base ] = group [ k ].normal;

		p += group.empty ( ) ? 0 : 1;

	}

	if ( stock::determinant ( stock::upper ( world ) ) < 0.0f && out.parts.count ( ) > first_part )
		gather_turn_over ( out, out.parts [ first_part ].first_index );

	mesh.object = object;
	mesh.node = node;
	mesh.points = *points;

	if ( facing )
		mesh.normals = *facing;

	bool moves = points->samples > 1 && points->last > 0;

	if ( moves && ( faces->last > 0 || counts->last > 0 ) )
		moves = false;

	if ( moves && out.vertices.count ( ) > base && !alembic_frames ( in, mesh, base, normal_of, out ) )
		return false;

	in.meshes.push ( stock::move ( mesh ) );

	return true;

}

bool models::alembic_strand ( const stock::text& schema ) {

	return schema.starts ( "AbcGeom_Curve" ) || schema.starts ( "AbcGeom_Points" );

}

bool models::alembic_strands_kind ( archive& from, const stock::list < archive_property >& geometry, strand_set& out ) {

	const archive_property* counts = archive_find ( geometry, "nVertices" );
	const archive_property* kinds = archive_find ( geometry, "curveBasisAndType" );
	const archive_property* orders = archive_find ( geometry, ".orders" );
	const archive_property* knots = archive_find ( geometry, ".knots" );
	const archive_property* weights = archive_find ( geometry, "w" );
	stock::list < int32_t > kind;

	if ( ( counts && !archive_wholes ( from, *counts, 0, out.counts ) ) || ( kinds && !archive_wholes ( from, *kinds, 0, kind ) ) || ( orders && !archive_wholes ( from, *orders, 0, out.orders ) ) || ( knots && !archive_doubles ( from, *knots, 0, out.knots ) ) || ( weights && weights->kind == archive_kind::ARRAY && !archive_doubles ( from, *weights, 0, out.weights ) ) )
		return false;

	if ( kind.count ( ) < 3 )
		return true;

	if ( kind [ 1 ] == 1 )
		out.ends = strand_ends::CLOSED;

	if ( kind [ 0 ] == 0 )
		out.shape = kind [ 2 ] == 2 ? strand_shape::SPLINE : kind [ 2 ] == 3 ? strand_shape::THROUGH : kind [ 2 ] == 1 ? strand_shape::BEZIER : strand_shape::STRAIGHT;

	if ( kind [ 0 ] == 1 && kind [ 2 ] == 3 ) {

		out.shape = strand_shape::THROUGH;
		out.ends = out.ends == strand_ends::CLOSED ? strand_ends::CLOSED : strand_ends::PINNED;

	}

	if ( kind [ 0 ] != 2 )
		return true;

	out.shape = strand_shape::KNOTTED;

	return !out.knots.empty ( ) || alembic_strands_even ( from, out );

}

bool models::alembic_strands_even ( archive& from, strand_set& out ) {

	bool cubic = true;

	for ( int32_t order : out.orders )
		cubic = cubic && order == 4;

	if ( cubic || out.ends == strand_ends::CLOSED ) {

		out.shape = strand_shape::SPLINE;

		return true;

	}

	for ( int32_t i = 0; i < out.counts.count ( ); i++ ) {

		int64_t needed = static_cast < int64_t > ( stock::max ( out.counts [ i ], 0 ) ) + stock::max ( strands_order ( out, i ), 0 );

		from.work += needed;

		if ( from.work > ARCHIVE_WORK_MOST )
			return archive_fail ( from, "it holds more than Lathe takes" );

		for ( int64_t k = 0; k < needed; k++ )
			out.knots.push ( static_cast < double > ( k ) );

	}

	return true;

}

bool models::alembic_strands_still ( archive& from, const archive_property& points ) {

	archive_piece first;
	archive_piece other;

	if ( points.samples < 2 || points.last == 0 || !archive_sample ( from, points, 0, first ) )
		return true;

	for ( int32_t i = 1; i < points.samples; i++ )
		if ( !archive_sample ( from, points, i, other ) || other.size != first.size )
			return true;

	return false;

}

bool models::alembic_strands ( alembic_scene& in, int32_t object, model& out ) {

	stock::list < archive_property > geometry;
	stock::list < float > places;
	stock::list < float > spots;
	stock::list < int32_t > normal_of;
	alembic_values widths;
	alembic_mesh mesh;
	strand_set set;
	stock::text why;
	int32_t node = in.node_of [ object ];
	bool loose = in.from.objects [ object ].schema.starts ( "AbcGeom_Points" );

	if ( !alembic_inner ( in.from, in.from.objects [ object ], ".geom", geometry ) )
		return false;

	const archive_property* points = archive_find ( geometry, "P" );
	const archive_property* counts = archive_find ( geometry, "nVertices" );

	if ( !points || points->samples == 0 || node < 0 )
		return true;

	if ( !archive_reals ( in.from, *points, 0, places ) || !alembic_strands_kind ( in.from, geometry, set ) || !alembic_values_read ( in.from, geometry, loose ? ".widths" : "width", 1, 0, widths ) )
		return false;

	set.points = places.count ( ) / 3;

	if ( loose )
		set.shape = strand_shape::LOOSE;

	if ( !strands_plan ( set, mesh.plan, why ) )
		return archive_fail ( in.from, why.get ( ) );

	in.from.work += mesh.plan.from.count ( ) + static_cast < int64_t > ( mesh.plan.samples.count ( ) ) * mesh.plan.sides * 3;

	if ( in.from.work > ARCHIVE_WORK_MOST )
		return archive_fail ( in.from, "it holds more than Lathe takes" );

	for ( int32_t index : widths.indices )
		mesh.widths.push ( index >= 0 ? widths.values [ index ] : 0.0f );

	if ( widths.indices.empty ( ) )
		mesh.widths = widths.values;

	strands_place ( mesh.plan, places, mesh.widths, spots );

	if ( spots.empty ( ) )
		return true;

	const stock::matrix4 world = out.nodes [ node ].rest_world;

	in.shape.positions.clear ( );
	in.shape.normals.clear ( );
	in.shape.flats.clear ( );
	in.shape.uvs.clear ( );
	in.shape.smoothed = false;
	in.shape.smooth = true;
	in.shape.look = gather_look ( in.shape, stock::text ( ) );

	for ( stock::list < gathered_corner >& group : in.shape.groups )
		group.clear ( );

	for ( int32_t i = 0; i + 2 < spots.count ( ); i += 3 ) {

		stock::vector3 at = stock::transform_point ( world, stock::vector3 { spots [ i ], spots [ i + 1 ], spots [ i + 2 ] } );
		const float parts [ 3 ] = { at.x, at.y, at.z };

		in.shape.positions.add ( parts, 3 );

	}

	strands_faces ( mesh.plan, stock::list < int32_t > ( ), in.shape );

	int32_t base = out.vertices.count ( );
	int32_t first_part = out.parts.count ( );

	if ( !gather_build ( in.shape, stock::text ( ), node, -1, out, why ) )
		return archive_fail ( in.from, why.get ( ) );

	if ( stock::determinant ( stock::upper ( world ) ) < 0.0f && out.parts.count ( ) > first_part )
		gather_turn_over ( out, out.parts [ first_part ].first_index );

	normal_of.fill ( out.vertices.count ( ) - base, -1 );
	mesh.object = object;
	mesh.node = node;
	mesh.points = *points;
	mesh.strands = true;

	bool moves = ( !counts || counts->last == 0 ) && !alembic_strands_still ( in.from, *points );

	if ( !in.from.why.empty ( ) || ( moves && out.vertices.count ( ) > base && !alembic_frames ( in, mesh, base, normal_of, out ) ) )
		return false;

	in.meshes.push ( stock::move ( mesh ) );

	return true;

}

bool models::alembic_looks ( alembic_scene& in, int32_t object, int32_t count, stock::list < int32_t >& looks ) {

	stock::list < archive_property > values;
	stock::list < int32_t > faces;

	looks.fill ( count, gather_look ( in.shape, stock::text ( ) ) );

	for ( int32_t i = object + 1; i < in.from.objects.count ( ) && in.from.objects [ i ].parent >= object; i++ ) {

		const archive_object& one = in.from.objects [ i ];

		if ( one.parent != object || !one.schema.starts ( "AbcGeom_FaceSet" ) )
			continue;

		if ( !alembic_inner ( in.from, one, ".faceset", values ) )
			return false;

		const archive_property* found = archive_find ( values, ".faces" );

		if ( !found )
			continue;

		if ( !archive_wholes ( in.from, *found, 0, faces ) )
			return false;

		int32_t look = gather_look ( in.shape, one.name );

		for ( int32_t face : faces ) {

			if ( face < 0 || face >= count )
				return archive_fail ( in.from, "a group of faces names one that is not there" );

			looks [ face ] = look;

		}

	}

	return true;

}

bool models::alembic_frames ( alembic_scene& in, alembic_mesh& mesh, int32_t base, const stock::list < int32_t >& normal_of, model& out ) {

	const stock::list < int32_t > point_of = in.shape.point_of;
	const stock::matrix4 world = out.nodes [ mesh.node ].rest_world;
	stock::list < archive_property > geometry;
	stock::list < stock::vector3 > still;
	stock::list < float > places;
	stock::matrix3 turning;
	int32_t points = in.shape.positions.count ( ) / 3;
	int32_t count = point_of.count ( );
	int32_t most = static_cast < int32_t > ( stock::clamp ( ALEMBIC_MOVED_MOST / ( count * 6ll ), 2ll, static_cast < int64_t > ( ALEMBIC_FRAMES_MOST ) ) );
	int32_t kept = stock::min ( mesh.points.samples, most );
	int32_t first_index = out.parts [ out.parts.count ( ) - 1 ].first_index;

	for ( const model_part& part : out.parts )
		if ( part.index_count > 0 && static_cast < int32_t > ( out.indices [ part.first_index ] ) >= base )
			first_index = stock::min ( first_index, part.first_index );

	if ( !alembic_inner ( in.from, in.from.objects [ mesh.object ], ".geom", geometry ) )
		return false;

	if ( !stock::normal_matrix ( world, turning ) )
		turning = stock::upper ( world );

	alembic_span ( in, mesh.points );

	for ( int32_t k = 0; k < kept; k++ ) {

		int32_t frame = static_cast < int32_t > ( static_cast < int64_t > ( k ) * ( mesh.points.samples - 1 ) / ( kept - 1 ) );
		stock::list < stock::vector3 > moved;
		stock::list < stock::vector3 > bends;
		alembic_values normals;
		model_morph made;

		if ( !archive_reals ( in.from, mesh.points, frame, places ) || ( !mesh.strands && !mesh.patched && !alembic_values_read ( in.from, geometry, "N", 3, frame, normals ) ) )
			return false;

		if ( mesh.patched && !alembic_patch_place ( in.from, mesh, places ) )
			return false;

		if ( mesh.strands ) {

			const stock::list < float > woven = places;

			strands_place ( mesh.plan, woven, mesh.widths, places );

		}

		if ( places.count ( ) / 3 != points )
			return archive_fail ( in.from, "a mesh changes how many points it has while it moves" );

		for ( int32_t i = 0; i < points; i++ )
			moved.push ( stock::transform_point ( world, stock::vector3 { places [ i * 3 ], places [ i * 3 + 1 ], places [ i * 3 + 2 ] } ) );

		mesh.frames.push ( frame );
		mesh.times.push ( static_cast < float > ( archive_time ( in.from, mesh.points, frame ) ) );
		in.from.work += count;

		if ( in.from.work > ARCHIVE_WORK_MOST )
			return archive_fail ( in.from, "it holds more than Lathe takes" );

		bool given = normals.values.count ( ) == in.shape.normals.count ( ) && !normals.values.empty ( );

		if ( !given )
			alembic_bends ( out, first_index, out.indices.count ( ) - first_index, base, point_of, moved, bends );

		if ( k == 0 ) {

			still = stock::move ( bends );
			continue;

		}

		made.node = mesh.node;
		made.target = out.nodes [ mesh.node ].weights.count ( );
		made.first_vertex = base;
		made.count = count;
		made.positions.reserve ( count * 3 );
		made.normals.reserve ( count * 3 );

		for ( int32_t v = 0; v < count; v++ ) {

			const model_vertex& vertex = out.vertices [ base + v ];
			stock::vector3 offset = moved [ point_of [ v ] ] - stock::vector3 { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] };
			stock::vector3 bend;
			int32_t facing = normal_of [ v ];

			if ( given && facing >= 0 )
				bend = stock::normalize ( turning * stock::vector3 { normals.values [ facing * 3 ], normals.values [ facing * 3 + 1 ], normals.values [ facing * 3 + 2 ] } ) - stock::vector3 { vertex.normal [ 0 ], vertex.normal [ 1 ], vertex.normal [ 2 ] };
			else if ( !given && !still.empty ( ) )
				bend = bends [ point_of [ v ] ] - still [ point_of [ v ] ];

			const float parts [ 6 ] = { offset.x, offset.y, offset.z, bend.x, bend.y, bend.z };

			made.positions.add ( parts, 3 );
			made.normals.add ( parts + 3, 3 );

		}

		out.nodes [ mesh.node ].morph_names.push ( stock::writer ( ).add ( "frame " ).number ( frame ).take ( ) );
		out.nodes [ mesh.node ].weights.push ( 0.0f );

		out.morphs.push ( stock::move ( made ) );

	}

	return true;

}

void models::alembic_bends ( const model& in, int32_t first_index, int32_t index_count, int32_t base, const stock::list < int32_t >& point_of, const stock::list < stock::vector3 >& places, stock::list < stock::vector3 >& out ) {

	out.clear ( );
	out.fill ( places.count ( ), stock::vector3 { 0.0f, 0.0f, 0.0f } );

	for ( int32_t i = first_index; i + 2 < first_index + index_count; i += 3 ) {

		int32_t a = point_of [ static_cast < int32_t > ( in.indices [ i ] ) - base ];
		int32_t b = point_of [ static_cast < int32_t > ( in.indices [ i + 1 ] ) - base ];
		int32_t c = point_of [ static_cast < int32_t > ( in.indices [ i + 2 ] ) - base ];
		stock::vector3 facing = stock::cross ( places [ b ] - places [ a ], places [ c ] - places [ a ] );

		out [ a ] = out [ a ] + facing;
		out [ b ] = out [ b ] + facing;
		out [ c ] = out [ c ] + facing;

	}

	for ( stock::vector3& one : out )
		one = stock::dot ( one, one ) > 0.0f ? stock::normalize ( one ) : stock::vector3 { 0.0f, 1.0f, 0.0f };

}

bool models::alembic_clip ( alembic_scene& in, model& out ) {

	model_clip made;

	for ( int32_t i = 0; i < in.steps.count ( ); i++ ) {

		const archive_property* numbers = archive_find ( in.steps [ i ], ".vals" );

		if ( numbers && numbers->samples > 1 && numbers->last > 0 )
			alembic_span ( in, *numbers );

	}

	if ( !in.moves || !( in.end > in.start ) )
		return true;

	made.name = stock::text ( "Take" );
	made.length = static_cast < float > ( in.end - in.start );

	for ( int32_t i = 0; i < in.steps.count ( ); i++ ) {

		const archive_property* numbers = archive_find ( in.steps [ i ], ".vals" );
		model_channel channels [ 3 ];

		if ( !numbers || numbers->samples < 2 || numbers->last == 0 )
			continue;

		for ( int32_t k = 0; k < numbers->samples; k++ ) {

			stock::matrix4 local;
			float time = static_cast < float > ( archive_time ( in.from, *numbers, k ) - in.start );

			if ( k > 0 && !( time > channels [ 0 ].times.back ( ) ) )
				continue;

			if ( !alembic_local ( in.from, in.steps [ i ], k, local ) )
				return false;

			motion_push ( channels, local, time );

		}

		for ( model_channel& one : channels )
			one.node = in.node_of [ i ];

		motion_add ( channels, made );

	}

	for ( const alembic_mesh& mesh : in.meshes ) {

		model_channel one;
		int32_t targets = out.nodes [ mesh.node ].weights.count ( );

		if ( targets == 0 )
			continue;

		one.node = mesh.node;
		one.path = MODEL_WEIGHTS;
		one.parts = targets;

		for ( int32_t k = 0; k < mesh.times.count ( ); k++ ) {

			float time = mesh.times [ k ] - static_cast < float > ( in.start );

			if ( k > 0 && !( time > one.times.back ( ) ) )
				continue;

			one.times.push ( time );

			for ( int32_t t = 0; t < targets; t++ )
				one.values.push ( k > 0 && t == k - 1 ? 1.0f : 0.0f );

		}

		made.channels.push ( stock::move ( one ) );

	}

	if ( !made.channels.empty ( ) )
		out.clips.push ( stock::move ( made ) );

	return true;

}