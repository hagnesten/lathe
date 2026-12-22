#include "models/obj/obj.h"
#include "content/packs/mounting/mounting.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::obj_text ( const stock::text& path, stock::list < uint8_t >& out ) {

	int64_t size = 0;

	out.clear ( );

	return content::mounting_size ( path, size ) == os::file_error::NONE && size >= 0 && size <= OBJ_FILE_MOST && content::mounting_load ( path, out ) == os::file_error::NONE;

}

bool models::obj_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !obj_text ( path, bytes ) ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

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

bool models::obj_corner_read ( const obj_reading& state, const char* letters, const obj_word& word, obj_corner& out ) {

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
	out.uv = found [ 1 ];
	out.normal = found [ 2 ];

	return true;

}

int32_t models::obj_material_find ( obj_reading& state, const stock::text& name ) {

	for ( int32_t i = 0; i < state.materials.count ( ); i++ )
		if ( state.materials [ i ].name == name )
			return i;

	if ( state.materials.count ( ) >= OBJ_MATERIALS_MOST )
		return 0;

	obj_material made;

	made.name = name;
	state.materials.push ( made );
	state.groups.push ( stock::list < obj_corner > ( ) );

	return state.materials.count ( ) - 1;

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

			current = obj_material_find ( state, stock::text ( line + from, to - from ) );

			continue;

		}

		if ( current < 0 )
			continue;

		obj_material& one = state.materials [ current ];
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

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a point needs three numbers" ).get ( ) );

			return false;

		}

		state.positions.add ( values, 3 );

	} else if ( obj_word_is ( letters, words [ 0 ], "vt" ) ) {

		if ( !obj_floats ( letters, words, 1, 1, 2, values ) ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a texture place needs a number" ).get ( ) );

			return false;

		}

		state.uvs.add ( values, 2 );

	} else if ( obj_word_is ( letters, words [ 0 ], "vn" ) ) {

		if ( !obj_floats ( letters, words, 1, 3, 3, values ) ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a normal needs three numbers" ).get ( ) );

			return false;

		}

		state.normals.add ( values, 3 );

	} else if ( obj_word_is ( letters, words [ 0 ], "f" ) ) {

		if ( words.count ( ) < 4 || words.count ( ) > OBJ_CORNERS_MOST + 1 ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": a face needs three corners or more" ).get ( ) );

			return false;

		}

		state.face.clear ( );

		for ( int32_t i = 1; i < words.count ( ); i++ ) {

			obj_corner one;

			if ( !obj_corner_read ( state, letters, words [ i ], one ) ) {

				why = stock::text ( stock::writer ( ).add ( "line " ).number ( state.line ).add ( ": the corner " ).add ( stock::text ( letters + words [ i ].from, words [ i ].size ) ).add ( " names something not read yet" ).get ( ) );

				return false;

			}

			state.face.push ( one );

		}

		obj_face_normals ( state );

		stock::list < obj_corner >& group = state.groups [ state.material ];

		for ( int32_t i = 1; i + 1 < state.face.count ( ); i++ ) {

			group.push ( state.face [ 0 ] );
			group.push ( state.face [ i ] );
			group.push ( state.face [ i + 1 ] );

		}

	} else if ( obj_word_is ( letters, words [ 0 ], "s" ) && words.count ( ) >= 2 ) {

		state.smooth = !obj_word_is ( letters, words [ 1 ], "off" ) && !obj_word_is ( letters, words [ 1 ], "0" );

	} else if ( obj_word_is ( letters, words [ 0 ], "usemtl" ) && words.count ( ) >= 2 ) {

		int32_t from = words [ 1 ].from;
		int32_t to = words.back ( ).from + words.back ( ).size;

		state.material = obj_material_find ( state, stock::text ( letters + from, to - from ) );

	} else if ( obj_word_is ( letters, words [ 0 ], "mtllib" ) ) {

		for ( int32_t i = 1; i < words.count ( ); i++ )
			state.libraries.push ( stock::text ( letters + words [ i ].from, words [ i ].size ) );

	}

	return true;

}

void models::obj_face_normals ( obj_reading& state ) {

	bool missing = false;

	for ( const obj_corner& one : state.face )
		missing = missing || one.normal < 0;

	if ( !missing )
		return;

	if ( state.smooth ) {

		state.smoothed = true;

		return;

	}

	float facing [ 3 ] = { 0.0f, 0.0f, 0.0f };

	for ( int32_t i = 0; i < state.face.count ( ); i++ ) {

		const float* here = state.positions.data ( ) + state.face [ i ].position * 3;
		const float* next = state.positions.data ( ) + state.face [ ( i + 1 ) % state.face.count ( ) ].position * 3;

		facing [ 0 ] += ( here [ 1 ] - next [ 1 ] ) * ( here [ 2 ] + next [ 2 ] );
		facing [ 1 ] += ( here [ 2 ] - next [ 2 ] ) * ( here [ 0 ] + next [ 0 ] );
		facing [ 2 ] += ( here [ 0 ] - next [ 0 ] ) * ( here [ 1 ] + next [ 1 ] );

	}

	float length = stock::sqrt ( facing [ 0 ] * facing [ 0 ] + facing [ 1 ] * facing [ 1 ] + facing [ 2 ] * facing [ 2 ] );

	if ( length > MODEL_FLAT_NORMAL ) {

		for ( int32_t k = 0; k < 3; k++ )
			facing [ k ] /= length;

	} else {

		facing [ 0 ] = 0.0f;
		facing [ 1 ] = 1.0f;
		facing [ 2 ] = 0.0f;

	}

	int32_t flat = state.flats.count ( ) / 3;

	state.flats.add ( facing, 3 );

	for ( obj_corner& one : state.face )
		if ( one.normal < 0 )
			one.flat = flat;

}

void models::obj_smooth ( model& made, const stock::list < bool >& smoothed ) {

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ )
		if ( smoothed [ v ] )
			for ( int32_t k = 0; k < 3; k++ )
				made.vertices [ v ].normal [ k ] = 0.0f;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		int32_t corner [ 3 ] = { static_cast < int32_t > ( made.indices [ i ] ), static_cast < int32_t > ( made.indices [ i + 1 ] ), static_cast < int32_t > ( made.indices [ i + 2 ] ) };

		if ( !smoothed [ corner [ 0 ] ] && !smoothed [ corner [ 1 ] ] && !smoothed [ corner [ 2 ] ] )
			continue;

		const float* a = made.vertices [ corner [ 0 ] ].position;
		const float* b = made.vertices [ corner [ 1 ] ].position;
		const float* c = made.vertices [ corner [ 2 ] ].position;
		float one [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float two [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float facing [ 3 ] = { one [ 1 ] * two [ 2 ] - one [ 2 ] * two [ 1 ], one [ 2 ] * two [ 0 ] - one [ 0 ] * two [ 2 ], one [ 0 ] * two [ 1 ] - one [ 1 ] * two [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			if ( smoothed [ corner [ k ] ] )
				for ( int32_t axis = 0; axis < 3; axis++ )
					made.vertices [ corner [ k ] ].normal [ axis ] += facing [ axis ];

	}

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		if ( !smoothed [ v ] )
			continue;

		float* normal = made.vertices [ v ].normal;
		float length = stock::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		if ( length > MODEL_FLAT_NORMAL ) {

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] /= length;

		} else {

			normal [ 0 ] = 0.0f;
			normal [ 1 ] = 1.0f;
			normal [ 2 ] = 0.0f;

		}

	}

}

int32_t models::obj_image ( const stock::text& folder, const stock::text& file, model& made ) {

	if ( file.empty ( ) )
		return -1;

	stock::text named = file;

	for ( int32_t i = 0; i < made.images.count ( ); i++ )
		if ( made.images [ i ].name == named )
			return i;

	model_image one;
	stock::text path = stock::path_is_absolute ( named ) ? named : stock::path_join ( folder, named );

	if ( !obj_text ( path, one.bytes ) || one.bytes.empty ( ) )
		return -1;

	one.source = made.images.count ( );
	one.name = named;
	made.images.push ( stock::move ( one ) );

	return made.images.count ( ) - 1;

}

bool models::obj_build ( obj_reading& state, const stock::text& folder, model& out, stock::text& why ) {

	int32_t points = state.positions.count ( ) / 3;
	int32_t places = state.uvs.count ( ) / 2;
	int32_t normals = state.normals.count ( ) / 3;
	int32_t flats = state.flats.count ( ) / 3;
	int32_t limit = ( 1 << OBJ_INDEX_BITS ) - 2;
	bool shared = points < limit && places < limit && normals + flats < limit;
	stock::lookup seen;
	stock::list < bool > smoothed;

	out = model ( );

	for ( int32_t g = 0; g < state.groups.count ( ); g++ ) {

		const stock::list < obj_corner >& group = state.groups [ g ];

		if ( group.empty ( ) )
			continue;

		const obj_material& look = state.materials [ g ];
		model_part part;

		part.first_index = out.indices.count ( );

		for ( const obj_corner& one : group ) {

			int32_t facing = one.normal >= 0 ? one.normal + 1 : one.flat >= 0 ? normals + one.flat + 1 : 0;
			uint64_t key = static_cast < uint64_t > ( one.position + 1 ) | ( static_cast < uint64_t > ( one.uv + 1 ) << OBJ_INDEX_BITS ) | ( static_cast < uint64_t > ( facing ) << ( OBJ_INDEX_BITS * 2 ) );
			int32_t known = shared ? stock::lookup_find ( seen, key ) : -1;

			if ( known >= 0 ) {

				out.indices.push ( static_cast < uint32_t > ( known ) );

				continue;

			}

			if ( out.vertices.count ( ) >= MODEL_VERTICES_MOST ) {

				why = stock::text ( "the model has too many points" );

				return false;

			}

			model_vertex made;

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = state.positions [ one.position * 3 + k ];

			if ( one.uv >= 0 ) {

				made.uv [ 0 ] = state.uvs [ one.uv * 2 ];
				made.uv [ 1 ] = 1.0f - state.uvs [ one.uv * 2 + 1 ];

			}

			if ( one.normal >= 0 )
				for ( int32_t k = 0; k < 3; k++ )
					made.normal [ k ] = state.normals [ one.normal * 3 + k ];
			else if ( one.flat >= 0 )
				for ( int32_t k = 0; k < 3; k++ )
					made.normal [ k ] = state.flats [ one.flat * 3 + k ];

			if ( shared )
				stock::lookup_set ( seen, key, out.vertices.count ( ) );

			out.indices.push ( static_cast < uint32_t > ( out.vertices.count ( ) ) );
			out.vertices.push ( made );
			smoothed.push ( one.normal < 0 && one.flat < 0 );

		}

		part.index_count = out.indices.count ( ) - part.first_index;
		part.material = look.name;
		part.metal = look.metal;
		part.rough = look.rough;
		part.bump_scale = look.bump_scale;

		for ( int32_t k = 0; k < 4; k++ )
			part.color [ k ] = look.color [ k ];

		for ( int32_t k = 0; k < 3; k++ )
			part.glow [ k ] = look.glow [ k ];

		part.image = obj_image ( folder, look.image, out );
		part.bumps = obj_image ( folder, look.bumps, out );
		part.glow_image = obj_image ( folder, look.glow_image, out );
		out.parts.push ( part );

	}

	if ( out.indices.empty ( ) ) {

		why = stock::text ( "the file has no faces" );

		return false;

	}

	if ( state.smoothed )
		obj_smooth ( out, smoothed );

	model_tangents ( out, 0, 0 );
	model_bounds ( out );

	return model_valid ( out, why );

}

bool models::obj_read ( const char* letters, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	obj_reading state;
	int64_t at = 0;

	out = model ( );

	if ( !letters || size <= 0 || size > OBJ_FILE_MOST ) {

		why = stock::text ( "the file is empty" );

		return false;

	}

	obj_material_find ( state, stock::text ( ) );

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

			if ( obj_text ( stock::path_join ( folder, state.libraries [ i ] ), bytes ) )
				obj_library_read ( state, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		}

		at = end + 1;

	}

	return obj_build ( state, folder, out, why );

}

void models::obj_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::text folder = stock::path_parent ( path );
	obj_reading state;
	stock::text why;

	out.clear ( );

	if ( !obj_text ( path, bytes ) )
		return;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	int64_t at = 0;

	obj_material_find ( state, stock::text ( ) );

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

				if ( obj_text ( stock::path_join ( folder, named ), library ) )
					obj_library_read ( state, reinterpret_cast < const char* > ( library.data ( ) ), library.count ( ) );

			}

		}

		at = end + 1;

	}

	for ( const obj_material& one : state.materials ) {

		const stock::text* maps [ 3 ] = { &one.image, &one.bumps, &one.glow_image };

		for ( const stock::text* map : maps )
			if ( !map->empty ( ) && !stock::path_is_absolute ( *map ) && out.find ( *map ) < 0 )
				out.push ( *map );

	}

}