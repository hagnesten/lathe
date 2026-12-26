#include "models/obj/obj.h"
#include "models/painting/painting.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::obj_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return obj_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

void models::obj_words ( const char* letters, int32_t size, stock::list < obj_word >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( at < size && out.count ( ) < OBJ_WORDS_MOST ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' ) )
			at++;

		if ( at >= size || letters [ at ] == '#' )
			return;

		obj_word one;

		one.from = at;

		while ( at < size && letters [ at ] != ' ' && letters [ at ] != '\t' && letters [ at ] != '\r' && letters [ at ] != '#' )
			at++;

		one.size = at - one.from;
		out.push ( one );

	}

}

bool models::obj_word_is ( const char* letters, const obj_word& word, const char* named ) {

	int32_t length = stock::length ( named );

	if ( word.size != length )
		return false;

	for ( int32_t i = 0; i < length; i++ )
		if ( stock::lower ( letters [ word.from + i ] ) != stock::lower ( named [ i ] ) )
			return false;

	return true;

}

bool models::obj_float ( const char* letters, const obj_word& word, float& out ) {

	stock::scanned read = stock::scan_real ( letters + word.from, word.size, out );

	return read.fine && read.used == word.size && !stock::is_nan ( out ) && !stock::is_infinite ( out );

}

bool models::obj_floats ( const char* letters, const stock::list < obj_word >& words, int32_t first, int32_t least, int32_t most, float* out ) {

	int32_t got = 0;

	for ( int32_t i = first; i < words.count ( ) && got < most; i++ ) {

		if ( !obj_float ( letters, words [ i ], out [ got ] ) )
			break;

		got++;

	}

	return got >= least;

}

int32_t models::obj_resolve ( int64_t given, int32_t count ) {

	if ( given > 0 && given <= count )
		return static_cast < int32_t > ( given - 1 );

	if ( given < 0 && -given <= count )
		return static_cast < int32_t > ( count + given );

	return -1;

}

bool models::obj_corner_read ( const gathering& state, const char* letters, const obj_word& word, gathered_corner& out ) {

	int32_t counts [ 3 ] = { state.positions.count ( ) / 3, state.uvs.count ( ) / 2, state.normals.count ( ) / 3 };
	int32_t found [ 3 ] = { -1, -1, -1 };
	int32_t at = word.from;
	int32_t end = word.from + word.size;

	for ( int32_t part = 0; part < 3 && at <= end; part++ ) {

		int32_t stop = at;

		while ( stop < end && letters [ stop ] != '/' )
			stop++;

		if ( stop > at ) {

			int64_t value = 0;
			stock::scanned read = stock::scan_number ( letters + at, stop - at, value );

			if ( !read.fine || read.used != stop - at )
				return false;

			found [ part ] = obj_resolve ( value, counts [ part ] );

			if ( found [ part ] < 0 )
				return false;

		} else if ( part == 0 ) {

			return false;

		}

		at = stop + 1;

	}

	out.position = found [ 0 ];
	out.tint = found [ 0 ];
	out.uv = found [ 1 ];
	out.normal = found [ 2 ];

	return true;

}

models::weave_part models::obj_map_part ( const char* letters, const stock::list < obj_word >& words ) {

	const char* const parts [ 4 ] = { "r", "g", "b", "m" };

	for ( int32_t i = 1; i + 2 < words.count ( ); i++ )
		for ( int32_t k = 0; k < 4 && obj_word_is ( letters, words [ i ], "-imfchan" ); k++ )
			if ( obj_word_is ( letters, words [ i + 1 ], parts [ k ] ) )
				return static_cast < weave_part > ( k );

	return weave_part::GRAY;

}

stock::text models::obj_map_file ( const char* letters, int32_t size, const stock::list < obj_word >& words ) {

	const char* single [ 10 ] = { "-blendu", "-blendv", "-bm", "-boost", "-cc", "-clamp", "-imfchan", "-texres", "-type", "-mm" };
	int32_t i = 1;

	while ( i < words.count ( ) && letters [ words [ i ].from ] == '-' && words [ i ].size > 1 ) {

		int32_t takes = 0;

		for ( int32_t k = 0; k < 10; k++ )
			if ( obj_word_is ( letters, words [ i ], single [ k ] ) )
				takes = k == 9 ? 2 : 1;

		i++;

		if ( takes > 0 ) {

			i += takes;

			continue;

		}

		float ignored = 0.0f;

		for ( int32_t k = 0; k < 3 && i < words.count ( ) - 1 && obj_float ( letters, words [ i ], ignored ); k++ )
			i++;

	}

	if ( i >= words.count ( ) )
		return stock::text ( );

	int32_t from = words [ i ].from;
	int32_t to = words.back ( ).from + words.back ( ).size;

	return stock::text ( letters + from, to - from );

}

bool models::obj_library_read ( obj_reading& state, const char* letters, int64_t size ) {

	stock::list < obj_word > words;
	int32_t current = -1;
	int64_t at = 0;

	while ( at < size ) {

		int64_t end = at;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		const char* line = letters + at;
		int32_t length = static_cast < int32_t > ( end - at );

		at = end + 1;
		obj_words ( line, length, words );

		if ( words.empty ( ) )
			continue;

		if ( obj_word_is ( line, words [ 0 ], "newmtl" ) && words.count ( ) >= 2 ) {

			int32_t from = words [ 1 ].from;
			int32_t to = words.back ( ).from + words.back ( ).size;

			current = gather_look ( state.shape, stock::text ( line + from, to - from ) );

			continue;

		}

		if ( current < 0 )
			continue;

		gathered_look& one = state.shape.looks [ current ];
		float values [ 3 ] = { 0.0f, 0.0f, 0.0f };

		if ( obj_word_is ( line, words [ 0 ], "Kd" ) && obj_floats ( line, words, 1, 3, 3, values ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				one.color [ k ] = stock::clamp ( values [ k ], 0.0f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "Ke" ) && obj_floats ( line, words, 1, 3, 3, values ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				one.glow [ k ] = stock::max ( values [ k ], 0.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "d" ) && obj_floats ( line, words, 1, 1, 1, values ) ) {

			one.color [ 3 ] = stock::clamp ( values [ 0 ], 0.0f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "Tr" ) && obj_floats ( line, words, 1, 1, 1, values ) ) {

			one.color [ 3 ] = stock::clamp ( 1.0f - values [ 0 ], 0.0f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "Ns" ) && obj_floats ( line, words, 1, 1, 1, values ) ) {

			one.rough = stock::clamp ( stock::sqrt ( 2.0f / ( stock::max ( values [ 0 ], 0.0f ) + 2.0f ) ), 0.02f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "Pr" ) && obj_floats ( line, words, 1, 1, 1, values ) ) {

			one.rough = stock::clamp ( values [ 0 ], 0.0f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "Pm" ) && obj_floats ( line, words, 1, 1, 1, values ) ) {

			one.metal = stock::clamp ( values [ 0 ], 0.0f, 1.0f );

		} else if ( obj_word_is ( line, words [ 0 ], "map_Kd" ) ) {

			one.image = obj_map_file ( line, length, words );

		} else if ( obj_word_is ( line, words [ 0 ], "map_Pr" ) ) {

			one.rough_image = { obj_map_file ( line, length, words ), obj_map_part ( line, words ), false };

		} else if ( obj_word_is ( line, words [ 0 ], "map_Pm" ) ) {

			one.metal_image = { obj_map_file ( line, length, words ), obj_map_part ( line, words ), false };

		} else if ( obj_word_is ( line, words [ 0 ], "map_d" ) ) {

			one.clear_image = { obj_map_file ( line, length, words ), obj_map_part ( line, words ), false };

		} else if ( obj_word_is ( line, words [ 0 ], "map_Ke" ) ) {

			one.glow_image = obj_map_file ( line, length, words );

			if ( one.glow [ 0 ] + one.glow [ 1 ] + one.glow [ 2 ] <= 0.0f )
				one.glow [ 0 ] = one.glow [ 1 ] = one.glow [ 2 ] = 1.0f;

		} else if ( obj_word_is ( line, words [ 0 ], "map_Bump" ) || obj_word_is ( line, words [ 0 ], "bump" ) || obj_word_is ( line, words [ 0 ], "norm" ) ) {

			one.bumps = obj_map_file ( line, length, words );

			for ( int32_t k = 1; k + 1 < words.count ( ); k++ )
				if ( obj_word_is ( line, words [ k ], "-bm" ) && obj_float ( line, words [ k + 1 ], values [ 0 ] ) )
					one.bump_scale = values [ 0 ];

		}

	}

	return true;

}

bool models::obj_line ( obj_reading& state, const char* letters, int32_t size, stock::text& why ) {

	stock::list < obj_word > words;

	obj_words ( letters, size, words );

	if ( words.empty ( ) )
		return true;

	float values [ 3 ] = { 0.0f, 0.0f, 0.0f };

	if ( obj_word_is ( letters, words [ 0 ], "v" ) ) {

		if ( !obj_floats ( letters, words, 1, 3, 3, values ) ) {

			why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a point needs three numbers" ).take ( );

			return false;

		}

		int32_t point = state.shape.positions.count ( ) / 3;

		state.shape.positions.add ( values, 3 );

		if ( words.count ( ) >= OBJ_COLORED_WORDS && obj_floats ( letters, words, 4, 3, 3, values ) ) {

			while ( state.shape.tints.count ( ) < point )
				state.shape.tints.push ( { 1.0f, 1.0f, 1.0f, 1.0f } );

			state.shape.tints.push ( painting_light ( values, 3 ) );

		}

	} else if ( obj_word_is ( letters, words [ 0 ], "vt" ) ) {

		if ( !obj_floats ( letters, words, 1, 1, 2, values ) ) {

			why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a texture place needs a number" ).take ( );

			return false;

		}

		state.shape.uvs.add ( values, 2 );

	} else if ( obj_word_is ( letters, words [ 0 ], "vn" ) ) {

		if ( !obj_floats ( letters, words, 1, 3, 3, values ) ) {

			why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a normal needs three numbers" ).take ( );

			return false;

		}

		state.shape.normals.add ( values, 3 );

	} else if ( obj_word_is ( letters, words [ 0 ], "f" ) ) {

		if ( words.count ( ) < 4 || words.count ( ) > OBJ_CORNERS_MOST + 1 ) {

			why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a face needs three corners or more" ).take ( );

			return false;

		}

		state.shape.face.clear ( );

		for ( int32_t i = 1; i < words.count ( ); i++ ) {

			gathered_corner one;

			if ( !obj_corner_read ( state.shape, letters, words [ i ], one ) ) {

				why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": the corner " ).add ( stock::text ( letters + words [ i ].from, words [ i ].size ) ).add ( " names something not read yet" ).take ( );

				return false;

			}

			state.shape.face.push ( one );

		}

		gather_face ( state.shape );

	} else if ( obj_word_is ( letters, words [ 0 ], "s" ) && words.count ( ) >= 2 ) {

		state.shape.smooth = !obj_word_is ( letters, words [ 1 ], "off" ) && !obj_word_is ( letters, words [ 1 ], "0" );

	} else if ( obj_word_is ( letters, words [ 0 ], "usemtl" ) && words.count ( ) >= 2 ) {

		int32_t from = words [ 1 ].from;
		int32_t to = words.back ( ).from + words.back ( ).size;

		state.shape.look = gather_look ( state.shape, stock::text ( letters + from, to - from ) );

	} else if ( obj_word_is ( letters, words [ 0 ], "mtllib" ) ) {

		for ( int32_t i = 1; i < words.count ( ); i++ )
			state.libraries.push ( stock::text ( letters + words [ i ].from, words [ i ].size ) );

	}

	return true;

}

bool models::obj_read ( const char* letters, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	obj_reading state;
	int64_t at = 0;

	out = model ( );

	if ( !letters || size <= 0 || size > GATHER_FILE_MOST ) {

		why = stock::text ( "the file is empty" );

		return false;

	}

	gather_look ( state.shape, stock::text ( ) );

	while ( at < size ) {

		int64_t end = at;

		while ( end < size && letters [ end ] != '\n' )
			end++;

		state.line++;

		int32_t before = state.libraries.count ( );

		if ( !obj_line ( state, letters + at, static_cast < int32_t > ( end - at ), why ) )
			return false;

		for ( int32_t i = before; i < state.libraries.count ( ); i++ ) {

			stock::list < uint8_t > bytes;

			if ( gather_file ( stock::path_join ( folder, state.libraries [ i ] ), bytes ) )
				obj_library_read ( state, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		}

		at = end + 1;

	}

	return gather_build ( state.shape, folder, -1, -1, out, why ) && gather_finish ( out, why );

}

void models::obj_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::text folder = stock::path_parent ( path );
	obj_reading state;
	stock::text why;

	out.clear ( );

	if ( !gather_file ( path, bytes ) )
		return;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	int64_t at = 0;

	gather_look ( state.shape, stock::text ( ) );

	while ( at < bytes.count ( ) ) {

		int64_t end = at;
		stock::list < obj_word > words;

		while ( end < bytes.count ( ) && letters [ end ] != '\n' )
			end++;

		obj_words ( letters + at, static_cast < int32_t > ( end - at ), words );

		if ( !words.empty ( ) && obj_word_is ( letters + at, words [ 0 ], "mtllib" ) ) {

			for ( int32_t i = 1; i < words.count ( ); i++ ) {

				stock::text named ( letters + at + words [ i ].from, words [ i ].size );
				stock::list < uint8_t > library;

				if ( out.find ( named ) < 0 )
					out.push ( named );

				if ( gather_file ( stock::path_join ( folder, named ), library ) )
					obj_library_read ( state, reinterpret_cast < const char* > ( library.data ( ) ), library.count ( ) );

			}

		}

		at = end + 1;

	}

	gather_sides ( state.shape, folder, out );

}