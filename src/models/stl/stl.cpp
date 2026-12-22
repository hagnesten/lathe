#include "models/stl/stl.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool models::stl_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return stl_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool models::stl_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why ) {

	stl_reading state;

	out = model ( );
	state.bytes = bytes;
	state.size = size;
	gather_look ( state.shape, stock::text ( "Material" ) );

	bool fine = stl_is_text ( bytes, size ) ? stl_written ( state, out, why ) : stl_packed ( state, out, why );

	if ( fine && gather_finish ( out, why ) )
		return true;

	out = model ( );

	return false;

}

bool models::stl_is_text ( const uint8_t* bytes, int64_t size ) {

	int64_t at = 0;

	if ( size >= STL_FIRST && size == STL_FIRST + static_cast < int64_t > ( stock::read_le32 ( bytes + STL_HEAD ) ) * STL_FACE )
		return false;

	for ( int64_t i = 0; i < stock::min < int64_t > ( size, STL_LOOK ); i++ )
		if ( bytes [ i ] == 0 )
			return false;

	while ( at < size && ( bytes [ at ] <= ' ' || bytes [ at ] >= 0x80 ) )
		at++;

	return size - at >= 5 && stock::lower ( static_cast < char > ( bytes [ at ] ) ) == 's' && stock::equal_folded ( stock::text ( reinterpret_cast < const char* > ( bytes + at ), 5 ).get ( ), "solid" );

}

bool models::stl_packed ( stl_reading& state, model& out, stock::text& why ) {

	if ( state.size < STL_FIRST ) {

		why = stock::text ( "it is not an STL file" );

		return false;

	}

	int64_t faces = stock::read_le32 ( state.bytes + STL_HEAD );
	bool listed = false;
	painting_ink whole;

	if ( faces > ( state.size - STL_FIRST ) / STL_FACE ) {

		why = stock::writer ( ).add ( "the file ends before the last of its " ).number ( faces ).add ( " triangles" ).take ( );

		return false;

	}

	if ( faces > MODEL_VERTICES_MOST / 3 ) {

		why = stock::text ( "the model has too many points" );

		return false;

	}

	for ( int32_t i = 0; i + 10 <= STL_HEAD; i++ ) {

		if ( !stock::bytes_equal ( state.bytes + i, "COLOR=", 6 ) )
			continue;

		listed = true;
		stock::bytes_copy ( whole.parts, state.bytes + i + 6, 4 );

	}

	for ( int64_t f = 0; f < faces; f++ ) {

		const uint8_t* face = state.bytes + STL_FIRST + f * STL_FACE;
		int32_t mark = stock::read_le16 ( face + 48 );
		painting_ink ink = whole;

		if ( listed ? ( mark & STL_MARK ) == 0 : ( mark & STL_MARK ) != 0 ) {

			for ( int32_t k = 0; k < 3; k++ )
				ink.parts [ listed ? k : 2 - k ] = static_cast < uint8_t > ( ( ( mark >> ( k * 5 ) & 31 ) * 255 + 15 ) / 31 );

			ink.parts [ 3 ] = 255;

		}

		for ( int32_t corner = 0; corner < 3; corner++ ) {

			float point [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t bits = stock::read_le32 ( face + 12 + corner * 12 + k * 4 );

				stock::bytes_copy ( &point [ k ], &bits, 4 );

				if ( !stock::is_finite ( point [ k ] ) ) {

					why = stock::writer ( ).add ( "triangle " ).number ( f + 1 ).add ( " has a point that is no number" ).take ( );

					return false;

				}

			}

			stl_point ( state, point );
			state.inks.push ( ink );

		}

		stl_face ( state );

	}

	if ( !stl_solid ( state, stock::text ( "Solid" ), out, why ) )
		return false;

	painting_apply ( out, state.inks, state.shape.point_of );

	return true;

}

bool models::stl_word ( stl_reading& state ) {

	while ( state.at < state.size && state.bytes [ state.at ] <= ' ' )
		state.at++;

	state.from = state.at;

	while ( state.at < state.size && state.bytes [ state.at ] > ' ' )
		state.at++;

	return state.at > state.from;

}

bool models::stl_word_is ( const stl_reading& state, const char* word ) {

	int64_t size = state.at - state.from;

	return size == stock::length ( word ) && stock::equal_folded ( stock::text ( reinterpret_cast < const char* > ( state.bytes + state.from ), static_cast < int32_t > ( size ) ).get ( ), word );

}

stock::text models::stl_rest ( stl_reading& state ) {

	while ( state.at < state.size && ( state.bytes [ state.at ] == ' ' || state.bytes [ state.at ] == '\t' ) )
		state.at++;

	int64_t from = state.at;

	while ( state.at < state.size && state.bytes [ state.at ] != '\n' && state.bytes [ state.at ] != '\r' )
		state.at++;

	int64_t end = state.at;

	while ( end > from && state.bytes [ end - 1 ] <= ' ' )
		end--;

	return stock::text ( reinterpret_cast < const char* > ( state.bytes + from ), static_cast < int32_t > ( stock::min < int64_t > ( end - from, STL_WORD_MOST ) ) );

}

int32_t models::stl_line ( const stl_reading& state ) {

	int32_t line = 1;

	for ( int64_t i = 0; i < state.from; i++ )
		line += state.bytes [ i ] == '\n' ? 1 : 0;

	return line;

}

bool models::stl_written ( stl_reading& state, model& out, stock::text& why ) {

	stock::text name;
	int32_t corners = 0;

	while ( stl_word ( state ) ) {

		if ( stl_word_is ( state, "solid" ) ) {

			if ( !stl_solid ( state, name, out, why ) )
				return false;

			name = stl_rest ( state );
			corners = 0;

		} else if ( stl_word_is ( state, "endsolid" ) ) {

			stl_rest ( state );

		} else if ( stl_word_is ( state, "facet" ) || stl_word_is ( state, "outer" ) ) {

			stl_rest ( state );
			corners = 0;

		} else if ( stl_word_is ( state, "vertex" ) ) {

			float point [ 3 ];

			for ( float& one : point ) {

				bool there = stl_word ( state ) && state.at - state.from <= STL_WORD_MOST;
				int32_t length = there ? static_cast < int32_t > ( state.at - state.from ) : 0;

				if ( !there || stock::scan_real ( reinterpret_cast < const char* > ( state.bytes + state.from ), length, one ).used != length || !stock::is_finite ( one ) ) {

					why = stock::writer ( ).add ( "line " ).number ( stl_line ( state ) ).add ( ": a vertex is three numbers" ).take ( );

					return false;

				}

			}

			stl_point ( state, point );

			if ( ++corners == 3 )
				stl_face ( state );

			if ( corners > 3 ) {

				why = stock::writer ( ).add ( "line " ).number ( stl_line ( state ) ).add ( ": a facet has three vertices" ).take ( );

				return false;

			}

		} else if ( !stl_word_is ( state, "endloop" ) && !stl_word_is ( state, "endfacet" ) ) {

			why = stock::writer ( ).add ( "line " ).number ( stl_line ( state ) ).add ( ": expected solid, facet, vertex or their ends" ).take ( );

			return false;

		}

	}

	return stl_solid ( state, name, out, why );

}

void models::stl_point ( stl_reading& state, const float* point ) {

	const float turned [ 3 ] = { point [ 0 ], point [ 2 ], -point [ 1 ] };

	state.shape.positions.add ( turned, 3 );

}

void models::stl_face ( stl_reading& state ) {

	int32_t last = state.shape.positions.count ( ) / 3;

	state.shape.face.clear ( );

	for ( int32_t k = 0; k < 3; k++ ) {

		gathered_corner one;

		one.position = last - 3 + k;
		state.shape.face.push ( one );

	}

	gather_face ( state.shape );

}

bool models::stl_solid ( stl_reading& state, const stock::text& name, model& out, stock::text& why ) {

	gathering& shape = state.shape;
	model_node node;

	if ( shape.groups [ 0 ].empty ( ) ) {

		shape.positions.clear ( );

		return true;

	}

	if ( out.nodes.count ( ) >= STL_SOLIDS_MOST ) {

		why = stock::text ( "the file has too many solids" );

		return false;

	}

	node.name = name.empty ( ) ? stock::text ( "Solid" ) : name;

	if ( !gather_build ( shape, stock::text ( ), out.nodes.count ( ), -1, out, why ) )
		return false;

	out.nodes.push ( stock::move ( node ) );
	shape.positions.clear ( );
	shape.flats.clear ( );
	shape.groups [ 0 ].clear ( );

	return true;

}