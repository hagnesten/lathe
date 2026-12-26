#include "models/splats/plied/plied.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

models::plied_kind models::plied_kind_of ( const ply_file& file ) {

	bool faces = false;
	const ply_element* points = nullptr;

	for ( const ply_element& one : file.elements ) {

		faces = faces || ( one.count > 0 && ( one.name == "face" || one.name == "tristrips" ) );

		if ( one.name == "vertex" )
			points = &one;

	}

	if ( !points )
		return plied_kind::NONE;

	if ( ply_find ( *points, "packed_position" ) >= 0 && ply_find ( *points, "packed_rotation" ) >= 0 && ply_find ( *points, "packed_scale" ) >= 0 && ply_find ( *points, "packed_color" ) >= 0 )
		return plied_kind::PACKED;

	if ( ply_find ( *points, "x" ) < 0 || ply_find ( *points, "y" ) < 0 || ply_find ( *points, "z" ) < 0 )
		return plied_kind::NONE;

	if ( ply_find ( *points, "scale_0" ) >= 0 && ply_find ( *points, "rot_0" ) >= 0 && ply_find ( *points, "opacity" ) >= 0 )
		return plied_kind::SPLATS;

	return faces ? plied_kind::MESH : plied_kind::POINTS;

}

models::plied_kind models::plied_look ( const uint8_t* bytes, int64_t size ) {

	ply_file file;
	stock::text why;

	return ply_open ( file, bytes, size, why ) ? plied_kind_of ( file ) : plied_kind::NONE;

}

bool models::plied_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why ) {

	plied_reading state;

	out = splat_cloud ( );

	if ( !ply_open ( state.file, bytes, size, why ) )
		return false;

	plied_kind kind = plied_kind_of ( state.file );

	if ( kind == plied_kind::NONE ) {

		why = stock::text ( "the PLY file has no points with x, y and z" );

		return false;

	}

	for ( int32_t i = 0; i < state.file.elements.count ( ); i++ ) {

		const ply_element& one = state.file.elements [ i ];
		const ply_element* next = i + 1 < state.file.elements.count ( ) ? &state.file.elements [ i + 1 ] : nullptr;

		if ( one.name == "vertex" ) {

			bool fine = kind == plied_kind::PACKED ? plied_packed ( state, one, next, out, why ) : kind == plied_kind::SPLATS ? plied_splats ( state, one, out, why ) : plied_points ( state, one, out, why );

			if ( !fine || !cloud_finish ( out, why ) )
				break;

			return true;

		}

		if ( kind == plied_kind::PACKED && one.name == "chunk" ) {

			if ( !plied_chunks ( state, one, why ) )
				break;

		} else if ( !ply_skip ( state.file, one ) ) {

			why = stock::writer ( ).add ( "the file ends inside \"" ).add ( one.name ).add ( "\"" ).take ( );

			break;

		}

	}

	out = splat_cloud ( );

	return false;

}

bool models::plied_rows ( plied_reading& state, const ply_element& one, stock::text& why ) {

	bool listed = state.file.form == ply_form::TEXT;

	for ( const ply_property& property : one.properties )
		listed = listed || property.counted >= 0;

	state.start = state.file.at;
	state.count = one.count;
	state.stride = listed ? 0 : one.least;
	state.numbers.clear ( );
	state.numbers.resize ( one.properties.count ( ) );

	if ( one.least > 0 && one.count <= ( state.file.size - state.file.at ) / one.least )
		return true;

	why = stock::writer ( ).add ( "the file ends before the last of its " ).number ( one.count ).add ( " points" ).take ( );

	return false;

}

bool models::plied_row_open ( plied_reading& state, const ply_element& one, int64_t index ) {

	if ( state.stride > 0 ) {

		state.file.at = state.start + state.stride * ( index + 1 );

		return true;

	}

	for ( int32_t i = 0; i < one.properties.count ( ); i++ ) {

		const ply_property& property = one.properties [ i ];
		int64_t many = 1;
		double value = 0.0;

		if ( property.counted >= 0 && ( !ply_whole ( state.file, property.counted, many ) || many < 0 ) )
			return false;

		for ( int64_t k = 0; k < many; k++ ) {

			int64_t before = state.file.at;

			if ( !ply_value ( state.file, property.type, value ) ) {

				if ( state.file.form == ply_form::TEXT || state.file.at == before )
					return false;

				value = stock::double_nan;

			}

		}

		state.numbers [ i ] = many == 1 ? value : 0.0;

	}

	return true;

}

models::plied_row models::plied_find ( const ply_element& one, const char* name ) {

	plied_row made;

	made.at = ply_find ( one, name );

	if ( made.at < 0 )
		return made;

	made.type = one.properties [ made.at ].type;

	for ( int32_t i = 0; i < made.at; i++ )
		made.offset += ply_types [ one.properties [ i ].type ].size;

	return made;

}

double models::plied_number ( plied_reading& state, const plied_row& row, int64_t index ) {

	if ( state.stride == 0 )
		return state.numbers [ row.at ];

	int64_t from = state.start + state.stride * index + row.offset;

	if ( state.file.form == ply_form::LITTLE && ply_types [ row.type ].real && ply_types [ row.type ].size == 4 ) {

		float value = 0.0f;

		stock::bytes_copy ( &value, state.file.bytes + from, 4 );

		return static_cast < double > ( value );

	}

	int64_t before = state.file.at;
	double value = 0.0;

	state.file.at = from;

	if ( !ply_value ( state.file, row.type, value ) )
		value = stock::double_nan;

	state.file.at = before;

	return value;

}

int32_t models::plied_bands ( int32_t columns ) {

	return columns >= 45 ? 3 : columns >= 24 ? 2 : columns >= 9 ? 1 : 0;

}

bool models::plied_splats ( plied_reading& state, const ply_element& one, splat_cloud& out, stock::text& why ) {

	const char* const names [ 14 ] = { "x", "y", "z", "scale_0", "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3", "opacity", "f_dc_0", "f_dc_1", "f_dc_2" };
	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	plied_row rows [ 14 ];
	plied_row terms [ PLIED_TERMS ];
	int32_t columns = 0;

	if ( !plied_rows ( state, one, why ) )
		return false;

	for ( int32_t i = 0; i < 14; i++ ) {

		rows [ i ] = plied_find ( one, names [ i ] );

		if ( rows [ i ].at >= 0 || i == 5 )
			continue;

		why = stock::writer ( ).add ( "the splats have no \"" ).add ( names [ i ] ).add ( "\"" ).take ( );

		return false;

	}

	while ( columns < PLIED_TERMS * 2 ) {

		plied_row found = plied_find ( one, stock::writer ( ).add ( "f_rest_" ).number ( columns ).get ( ) );

		if ( found.at < 0 )
			break;

		if ( columns < PLIED_TERMS )
			terms [ columns ] = found;

		columns++;

	}

	int32_t whole = columns / 3;

	out.bands = plied_bands ( columns );
	out.terms_most = 0.0f;

	int32_t used = cloud_terms ( out.bands );
	int32_t step = static_cast < int32_t > ( ( one.count + CLOUD_DOTS_MOST - 1 ) / CLOUD_DOTS_MOST );

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t k = 0; k < used && columns > PLIED_TERMS; k++ )
			terms [ c * used + k ] = plied_find ( one, stock::writer ( ).add ( "f_rest_" ).number ( c * whole + k ).get ( ) );

	if ( columns > PLIED_TERMS )
		whole = used;

	for ( int64_t i = 0; state.stride > 0 && i < one.count; i += 1 + one.count / CLOUD_SAMPLES ) {

		for ( int32_t k = 0; k < used * 3; k++ ) {

			float seen = stock::abs ( static_cast < float > ( plied_number ( state, terms [ ( k % 3 ) * whole + k / 3 ], i ) ) );

			if ( stock::is_finite ( seen ) )
				out.terms_most = stock::max ( out.terms_most, seen );

		}

	}

	out.terms_most = state.stride == 0 ? PLIED_PACKED_MOST * 0.5f : stock::clamp ( out.terms_most, 0.01f, PLIED_PACKED_MOST );

	for ( int64_t i = 0; i < one.count; i++ ) {

		cloud_raw raw;

		if ( !plied_row_open ( state, one, i ) ) {

			why = stock::writer ( ).add ( "splat " ).number ( i + 1 ).add ( " does not read" ).take ( );

			return false;

		}

		if ( i % step != 0 ) {

			out.told++;
			out.left_out++;

			continue;

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			raw.place [ c ] = plied_number ( state, rows [ c ], i );
			raw.size [ c ] = rows [ 3 + c ].at >= 0 ? stock::exp ( static_cast < float > ( plied_number ( state, rows [ 3 + c ], i ) ) ) : CLOUD_SIZE_LEAST;
			raw.color [ c ] = 0.5f + CLOUD_BASE * static_cast < float > ( plied_number ( state, rows [ 11 + c ], i ) );

		}

		raw.turn.w = static_cast < float > ( plied_number ( state, rows [ 6 ], i ) );
		raw.turn.x = static_cast < float > ( plied_number ( state, rows [ 7 ], i ) );
		raw.turn.y = static_cast < float > ( plied_number ( state, rows [ 8 ], i ) );
		raw.turn.z = static_cast < float > ( plied_number ( state, rows [ 9 ], i ) );
		raw.alpha = cloud_logistic ( static_cast < float > ( plied_number ( state, rows [ 10 ], i ) ) );

		for ( int32_t k = 0; k < used * 3; k++ )
			raw.terms [ k ] = static_cast < float > ( plied_number ( state, terms [ ( k % 3 ) * whole + k / 3 ], i ) );

		cloud_push ( out, frame, raw );

	}

	return true;

}

bool models::plied_points ( plied_reading& state, const ply_element& one, splat_cloud& out, stock::text& why ) {

	const char* const names [ 3 ] [ 4 ] = { { "red", "r", "diffuse_red", "scalar_red" }, { "green", "g", "diffuse_green", "scalar_green" }, { "blue", "b", "diffuse_blue", "scalar_blue" } };
	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } );
	const plied_row places [ 3 ] = { plied_find ( one, "x" ), plied_find ( one, "y" ), plied_find ( one, "z" ) };
	plied_row inks [ 3 ];

	out.kind = cloud_kind::POINTS;

	if ( !plied_rows ( state, one, why ) )
		return false;

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t k = 0; k < 4 && inks [ c ].at < 0; k++ )
			inks [ c ] = plied_find ( one, names [ c ] [ k ] );

	bool inked = inks [ 0 ].at >= 0 && inks [ 1 ].at >= 0 && inks [ 2 ].at >= 0;
	int32_t step = static_cast < int32_t > ( ( one.count + CLOUD_DOTS_MOST - 1 ) / CLOUD_DOTS_MOST );

	for ( int64_t i = 0; i < one.count; i++ ) {

		cloud_raw raw;

		if ( !plied_row_open ( state, one, i ) ) {

			why = stock::writer ( ).add ( "point " ).number ( i + 1 ).add ( " does not read" ).take ( );

			return false;

		}

		if ( i % step != 0 ) {

			out.told++;
			out.left_out++;

			continue;

		}

		for ( int32_t c = 0; i == 0 && c < 3; c++ ) {

			out.origin [ c ] = plied_number ( state, places [ c ], i );
			out.moved = out.moved || stock::abs ( out.origin [ c ] ) > PLIED_FAR;

		}

		if ( !out.moved )
			out.origin [ 0 ] = out.origin [ 1 ] = out.origin [ 2 ] = 0.0;

		for ( int32_t c = 0; c < 3; c++ ) {

			raw.place [ c ] = plied_number ( state, places [ c ], i );
			raw.color [ c ] = inked ? stock::clamp ( static_cast < float > ( plied_number ( state, inks [ c ], i ) / ply_most ( inks [ c ].type ) ), 0.0f, 1.0f ) : 0.8f;

		}

		cloud_push ( out, frame, raw );

	}

	return true;

}

bool models::plied_chunks ( plied_reading& state, const ply_element& one, stock::text& why ) {

	const char* const names [ PLIED_BOUNDS ] = { "min_x", "min_y", "min_z", "max_x", "max_y", "max_z", "min_scale_x", "min_scale_y", "min_scale_z", "max_scale_x", "max_scale_y", "max_scale_z", "min_r", "min_g", "min_b", "max_r", "max_g", "max_b" };
	plied_row rows [ PLIED_BOUNDS ];

	if ( !plied_rows ( state, one, why ) )
		return false;

	if ( one.count > CLOUD_DOTS_MOST / PLIED_CHUNK + 1 ) {

		why = stock::text ( "the file has too many splats" );

		return false;

	}

	for ( int32_t i = 0; i < PLIED_BOUNDS; i++ ) {

		rows [ i ] = plied_find ( one, names [ i ] );

		if ( rows [ i ].at < 0 && i < 12 ) {

			why = stock::writer ( ).add ( "its chunks have no \"" ).add ( names [ i ] ).add ( "\"" ).take ( );

			return false;

		}

	}

	state.bound_columns = rows [ 12 ].at >= 0 && rows [ 13 ].at >= 0 && rows [ 14 ].at >= 0 && rows [ 15 ].at >= 0 && rows [ 16 ].at >= 0 && rows [ 17 ].at >= 0 ? PLIED_BOUNDS : 12;
	state.bounds.clear ( );

	for ( int64_t i = 0; i < one.count; i++ ) {

		if ( !plied_row_open ( state, one, i ) ) {

			why = stock::text ( "the file ends inside its chunks" );

			return false;

		}

		for ( int32_t k = 0; k < state.bound_columns; k++ )
			state.bounds.push ( static_cast < float > ( plied_number ( state, rows [ k ], i ) ) );

	}

	return true;

}

float models::plied_share ( uint32_t bits, int32_t shift, int32_t width ) {

	uint32_t most = ( 1u << width ) - 1u;

	return static_cast < float > ( ( bits >> shift ) & most ) / static_cast < float > ( most );

}

bool models::plied_packed ( plied_reading& state, const ply_element& one, const ply_element* shining, splat_cloud& out, stock::text& why ) {

	const char* const names [ 4 ] = { "packed_position", "packed_rotation", "packed_scale", "packed_color" };
	const int32_t shifts [ 3 ] = { 21, 11, 0 };
	const int32_t widths [ 3 ] = { 11, 10, 11 };
	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	plied_row rows [ 4 ];
	stock::list < uint8_t > shine;
	int32_t columns = 0;
	int64_t chunks = state.bound_columns > 0 ? state.bounds.count ( ) / state.bound_columns : 0;

	if ( ( one.count + PLIED_CHUNK - 1 ) / PLIED_CHUNK > chunks ) {

		why = stock::text ( "the file has fewer chunks than its splats need" );

		return false;

	}

	if ( !plied_rows ( state, one, why ) )
		return false;

	if ( state.stride == 0 ) {

		why = stock::text ( "packed splats are read from binary PLY files only" );

		return false;

	}

	if ( shining && shining->name == "sh" && shining->count == one.count ) {

		int64_t start = state.start;

		state.file.at = start + state.stride * one.count;

		if ( !plied_shine ( state, *shining, shine, columns, why ) )
			return false;

		state.file.at = start;

		if ( !plied_rows ( state, one, why ) )
			return false;

	}

	out.bands = plied_bands ( columns );
	out.terms_most = PLIED_PACKED_MOST;

	int32_t used = cloud_terms ( out.bands );

	for ( int32_t i = 0; i < 4; i++ )
		rows [ i ] = plied_find ( one, names [ i ] );

	for ( int64_t i = 0; i < one.count; i++ ) {

		const float* bound = state.bounds.data ( ) + i / PLIED_CHUNK * state.bound_columns;
		uint32_t place = static_cast < uint32_t > ( stock::clamp ( plied_number ( state, rows [ 0 ], i ), 0.0, 4294967295.0 ) );
		uint32_t turn = static_cast < uint32_t > ( stock::clamp ( plied_number ( state, rows [ 1 ], i ), 0.0, 4294967295.0 ) );
		uint32_t size = static_cast < uint32_t > ( stock::clamp ( plied_number ( state, rows [ 2 ], i ), 0.0, 4294967295.0 ) );
		uint32_t color = static_cast < uint32_t > ( stock::clamp ( plied_number ( state, rows [ 3 ], i ), 0.0, 4294967295.0 ) );
		cloud_raw raw;

		for ( int32_t c = 0; c < 3; c++ ) {

			float tone = plied_share ( color, 24 - c * 8, 8 );

			raw.place [ c ] = static_cast < double > ( bound [ c ] + ( bound [ 3 + c ] - bound [ c ] ) * plied_share ( place, shifts [ c ], widths [ c ] ) );
			raw.size [ c ] = stock::exp ( bound [ 6 + c ] + ( bound [ 9 + c ] - bound [ 6 + c ] ) * plied_share ( size, shifts [ c ], widths [ c ] ) );
			raw.color [ c ] = state.bound_columns == PLIED_BOUNDS ? bound [ 12 + c ] + ( bound [ 15 + c ] - bound [ 12 + c ] ) * tone : tone;

		}

		raw.alpha = plied_share ( color, 0, 8 );
		raw.turn = plied_turn ( turn );

		for ( int32_t k = 0; k < used * 3; k++ ) {

			uint8_t bits = shine [ static_cast < int32_t > ( i * columns + ( k % 3 ) * ( columns / 3 ) + k / 3 ) ];
			float share = bits == 0 ? 0.0f : bits == 255 ? 1.0f : ( static_cast < float > ( bits ) + 0.5f ) / 256.0f;

			raw.terms [ k ] = ( share - 0.5f ) * PLIED_PACKED_MOST * 2.0f;

		}

		cloud_push ( out, frame, raw );

	}

	return true;

}

stock::quaternion models::plied_turn ( uint32_t bits ) {

	stock::quaternion read = cloud_turn_open ( bits );

	return { read.y, read.z, read.w, read.x };

}

bool models::plied_shine ( plied_reading& state, const ply_element& one, stock::list < uint8_t >& out, int32_t& columns, stock::text& why ) {

	if ( !plied_rows ( state, one, why ) )
		return false;

	columns = one.properties.count ( );

	bool fine = state.stride == columns && ( columns == 9 || columns == 24 || columns == PLIED_TERMS );

	for ( const ply_property& property : one.properties )
		fine = fine && ply_types [ property.type ].size == 1;

	if ( !fine || one.count * columns > LATHE_INT32_MOST ) {

		why = stock::text ( "the shine of its splats does not read" );

		return false;

	}

	out.clear ( );
	out.add ( state.file.bytes + state.start, static_cast < int32_t > ( one.count * columns ) );

	return true;

}