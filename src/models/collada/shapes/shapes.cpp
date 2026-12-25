#include "models/collada/shapes/shapes.h"
#include "models/painting/painting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

models::collada_place_of models::collada_values_add ( const collada_file& file, int32_t source, int32_t width, stock::list < collada_place_of >& known, stock::list < float >& out ) {

	collada_source values;
	collada_place_of made;

	for ( const collada_place_of& one : known )
		if ( one.source == source )
			return one;

	made.source = source;
	made.base = out.count ( ) / width;

	if ( source >= 0 && collada_numbers ( file, source, values ) && values.width >= width ) {

		made.count = values.numbers.count ( ) / values.width;

		for ( int32_t i = 0; i < made.count; i++ )
			out.add ( values.numbers.data ( ) + i * values.width, width );

	}

	known.push ( made );

	return made;

}

models::collada_place_of models::collada_tints_add ( const collada_file& file, int32_t source, stock::list < collada_place_of >& known, stock::list < stock::vector4 >& out ) {

	collada_source values;
	collada_place_of made;

	for ( const collada_place_of& one : known )
		if ( one.source == source )
			return one;

	made.source = source;
	made.base = out.count ( );

	if ( source >= 0 && collada_numbers ( file, source, values ) && values.width >= 3 ) {

		made.count = values.numbers.count ( ) / values.width;

		for ( int32_t i = 0; i < made.count; i++ )
			out.push ( painting_light ( values.numbers.data ( ) + i * values.width, values.width ) );

	}

	known.push ( made );

	return made;

}

bool models::collada_shape_read ( const collada_file& file, int32_t geometry, collada_shape& out, stock::text& why ) {

	int32_t mesh = collada_child ( file, geometry, "mesh" );
	const char* kinds [ 5 ] = { "polylist", "triangles", "polygons", "trifans", "tristrips" };
	int32_t vertices = collada_child ( file, mesh, "vertices" );
	collada_shape_run run;
	collada_source points;

	out = collada_shape ( );
	out.node = geometry;
	out.name = collada_word ( file, geometry, "name" );

	if ( out.name.empty ( ) )
		out.name = collada_word ( file, geometry, "id" );

	if ( mesh < 0 )
		return true;

	if ( !collada_numbers ( file, collada_input ( file, vertices, "POSITION" ), points ) || points.width < 3 ) {

		why = stock::writer ( ).add ( "the mesh " ).add ( out.name ).add ( " has no points" ).take ( );

		return false;

	}

	run.points = points.numbers.count ( ) / points.width;

	for ( int32_t i = 0; i < run.points; i++ )
		out.positions.add ( points.numbers.data ( ) + i * points.width, 3 );

	for ( int32_t kind = 0; kind < 5; kind++ )
		for ( int32_t at = collada_child ( file, mesh, kinds [ kind ] ); at >= 0; at = collada_next ( file, at ) )
			if ( !collada_faces_read ( file, at, kind, run, out, why ) )
				return false;

	return true;

}

void models::collada_input_read ( const collada_file& file, int32_t input, bool shared, collada_shape_run& run, collada_shape& out, collada_inputs& made ) {

	stock::text meaning = collada_word ( file, input, "semantic" );
	int32_t offset = shared ? made.position : stock::clamp ( collada_whole ( file, input, "offset", 0 ), 0, 255 );
	int32_t set = collada_whole ( file, input, "set", 0 );
	int32_t source = collada_named ( file, input, "source" );

	made.stride = stock::max ( made.stride, offset + 1 );

	if ( meaning == "NORMAL" && made.normal < 0 ) {

		collada_place_of place = collada_values_add ( file, source, 3, run.normals, out.normals );

		made.normal = place.count > 0 ? offset : -1;
		made.normals_base = place.base;
		made.normals_count = place.count;

	} else if ( meaning == "COLOR" && made.tint < 0 ) {

		collada_place_of place = collada_tints_add ( file, source, run.tints, out.tints );

		made.tint = place.count > 0 ? offset : -1;
		made.tints_base = place.base;
		made.tints_count = place.count;

	} else if ( meaning == "TEXCOORD" && ( made.uv < 0 || set < made.uv_set ) ) {

		collada_place_of place = collada_values_add ( file, source, 2, run.uvs, out.uvs );

		if ( place.count == 0 )
			return;

		made.uv = offset;
		made.uv_set = set;
		made.uvs_base = place.base;
		made.uvs_count = place.count;

	}

}

bool models::collada_faces_read ( const collada_file& file, int32_t primitive, int32_t kind, collada_shape_run& run, collada_shape& out, stock::text& why ) {

	collada_inputs inputs;
	collada_faces made;
	stock::list < int32_t > indices;
	stock::list < int32_t > counts;
	int32_t vertices = XML_NO_NODE;
	bool fine = true;

	for ( int32_t at = collada_child ( file, primitive, "input" ); at >= 0; at = collada_next ( file, at ) ) {

		if ( collada_word ( file, at, "semantic" ) == "VERTEX" ) {

			inputs.position = stock::clamp ( collada_whole ( file, at, "offset", 0 ), 0, 255 );
			vertices = collada_named ( file, at, "source" );

		}

		collada_input_read ( file, at, false, run, out, inputs );

	}

	if ( inputs.position < 0 ) {

		why = stock::writer ( ).add ( "faces of the mesh " ).add ( out.name ).add ( " name no points" ).take ( );

		return false;

	}

	for ( int32_t at = collada_child ( file, vertices, "input" ); at >= 0; at = collada_next ( file, at ) )
		collada_input_read ( file, at, true, run, out, inputs );

	made.symbol = collada_word ( file, primitive, "material" );

	if ( kind == COLLADA_FACES_POLYLIST )
		collada_wholes ( file, collada_child ( file, primitive, "vcount" ), counts );

	for ( int32_t at = collada_child ( file, primitive, "p" ); at >= 0 && fine; at = collada_next ( file, at ) ) {

		collada_wholes ( file, at, indices );

		int32_t corners = indices.count ( ) / inputs.stride;
		int32_t first = 0;

		if ( kind == COLLADA_FACES_POLYGONS ) {

			fine = collada_face_add ( indices, 0, corners, inputs, run, made );

		} else if ( kind == COLLADA_FACES_POLYLIST ) {

			for ( int32_t i = 0; i < counts.count ( ) && fine; i++ ) {

				fine = counts [ i ] >= 0 && counts [ i ] <= corners - first && collada_face_add ( indices, first, counts [ i ], inputs, run, made );
				first += counts [ i ];

			}

		} else if ( kind == COLLADA_FACES_TRIANGLES ) {

			for ( ; first + 3 <= corners && fine; first += 3 )
				fine = collada_face_add ( indices, first, 3, inputs, run, made );

		} else {

			for ( int32_t i = 0; i + 2 < corners && fine; i++ ) {

				stock::list < int32_t > face;
				int32_t named [ 3 ] = { kind == COLLADA_FACES_FANS ? 0 : ( i & 1 ) ? i + 1 : i, kind == COLLADA_FACES_FANS || ( i & 1 ) == 0 ? i + 1 : i, i + 2 };

				for ( int32_t corner : named )
					face.add ( indices.data ( ) + corner * inputs.stride, inputs.stride );

				fine = collada_face_add ( face, 0, 3, inputs, run, made );

			}

		}

	}

	for ( int32_t holder = kind == COLLADA_FACES_POLYGONS ? collada_child ( file, primitive, "ph" ) : XML_NO_NODE; holder >= 0 && fine; holder = collada_next ( file, holder ) ) {

		collada_wholes ( file, collada_child ( file, holder, "p" ), indices );
		fine = collada_face_add ( indices, 0, indices.count ( ) / inputs.stride, inputs, run, made );

	}

	if ( !fine ) {

		why = stock::writer ( ).add ( "a face of the mesh " ).add ( out.name ).add ( " names something the mesh does not have" ).take ( );

		return false;

	}

	if ( !made.counts.empty ( ) )
		out.faces.push ( stock::move ( made ) );

	return true;

}

bool models::collada_face_add ( const stock::list < int32_t >& indices, int32_t first, int32_t count, const collada_inputs& inputs, const collada_shape_run& run, collada_faces& out ) {

	if ( count < 3 )
		return true;

	if ( count > COLLADA_CORNERS_MOST )
		return false;

	for ( int32_t i = first; i < first + count; i++ ) {

		const int32_t* from = indices.data ( ) + i * inputs.stride;
		gathered_corner made;

		made.position = from [ inputs.position ];

		if ( made.position < 0 || made.position >= run.points )
			return false;

		if ( inputs.normal >= 0 && from [ inputs.normal ] >= 0 && from [ inputs.normal ] < inputs.normals_count )
			made.normal = inputs.normals_base + from [ inputs.normal ];

		if ( inputs.uv >= 0 && from [ inputs.uv ] >= 0 && from [ inputs.uv ] < inputs.uvs_count )
			made.uv = inputs.uvs_base + from [ inputs.uv ];

		if ( inputs.tint >= 0 && from [ inputs.tint ] >= 0 && from [ inputs.tint ] < inputs.tints_count )
			made.tint = inputs.tints_base + from [ inputs.tint ];

		out.corners.push ( made );

	}

	out.counts.push ( count );

	return true;

}