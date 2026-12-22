#include "models/ply/reading/reading.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const models::ply_role models::ply_roles [ PLY_NAMES ] = {

	{ "x", 0 }, { "y", 1 }, { "z", 2 }, { "nx", 3 }, { "ny", 4 }, { "nz", 5 },
	{ "u", 6 }, { "s", 6 }, { "texture_u", 6 }, { "v", 7 }, { "t", 7 }, { "texture_v", 7 },
	{ "red", 8 }, { "green", 9 }, { "blue", 10 }, { "alpha", 11 },
	{ "r", 8 }, { "g", 9 }, { "b", 10 }, { "a", 11 },
	{ "diffuse_red", 8 }, { "diffuse_green", 9 }, { "diffuse_blue", 10 }

};

bool models::ply_load ( const stock::text& path, model& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !gather_file ( path, bytes ) ) {

		out = model ( );
		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	return ply_read ( bytes.data ( ), bytes.count ( ), stock::path_parent ( path ), out, why );

}

void models::ply_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	ply_reading state;
	stock::text why;

	out.clear ( );

	if ( !gather_file ( path, bytes ) || !ply_open ( state.file, bytes.data ( ), bytes.count ( ), why ) )
		return;

	ply_pictures ( state );
	gather_sides ( state.shape, stock::path_parent ( path ), out );

}

void models::ply_pictures ( ply_reading& state ) {

	for ( const stock::text& comment : state.file.comments ) {

		int32_t at = 0;

		if ( !( ply_part ( comment, at ) == PLY_PICTURE ) || state.shape.looks.count ( ) >= PLY_PICTURES_MOST )
			continue;

		while ( at < comment.size ( ) && comment [ at ] == ' ' )
			at++;

		stock::text file = comment.part ( at, comment.size ( ) - at );
		int32_t look = gather_look ( state.shape, stock::path_name ( gather_name ( file ) ) );

		state.shape.looks [ look ].image = file;

	}

	if ( state.shape.looks.empty ( ) )
		gather_look ( state.shape, stock::text ( "Material" ) );

}

void models::ply_roles_of ( const ply_element& one, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( const ply_property& property : one.properties ) {

		int32_t role = -1;

		for ( const ply_role& known : ply_roles )
			if ( property.counted < 0 && property.name == known.name )
				role = known.role;

		out.push ( role );

	}

}

uint8_t models::ply_tone ( double value, int32_t type ) {

	return static_cast < uint8_t > ( stock::clamp ( value / ply_most ( type ), 0.0, 1.0 ) * 255.0 + 0.5 );

}

bool models::ply_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why ) {

	ply_reading state;

	out = model ( );

	if ( !ply_open ( state.file, bytes, size, why ) )
		return false;

	ply_pictures ( state );
	state.shape.smooth = true;

	bool fine = true;

	for ( int32_t i = 0; fine && i < state.file.elements.count ( ); i++ ) {

		const ply_element& one = state.file.elements [ i ];

		if ( one.count > 0 && one.least > 0 && one.count > ( size - state.file.at ) / one.least ) {

			why = stock::writer ( ).add ( "the file ends before the last " ).add ( one.name ).add ( " of " ).number ( one.count ).take ( );
			fine = false;

		} else if ( one.name == "vertex" && !state.pointed ) {

			fine = ply_points ( state, one, why );

		} else if ( one.name == "face" ) {

			fine = ply_faces ( state, one, why );

		} else if ( one.name == "tristrips" ) {

			fine = ply_strips ( state, one, why );

		} else if ( !ply_skip ( state.file, one ) ) {

			why = stock::writer ( ).add ( "the " ).add ( one.name ).add ( " list does not read" ).take ( );
			fine = false;

		}

	}

	bool faces = false;

	for ( const stock::list < gathered_corner >& group : state.shape.groups )
		faces = faces || !group.empty ( );

	if ( fine && !faces ) {

		why = stock::text ( state.points > 0 ? "the file holds points and no faces" : "the file has no faces" );
		fine = false;

	}

	fine = fine && gather_build ( state.shape, folder, -1, -1, out, why );

	bool pictured = false;

	for ( const model_part& part : out.parts )
		pictured = pictured || part.image >= 0;

	if ( fine && !pictured && ( state.inked || state.face_inked ) )
		painting_apply ( out, state.inks, state.shape.point_of );

	if ( fine && gather_finish ( out, why ) )
		return true;

	out = model ( );

	return false;

}

bool models::ply_points ( ply_reading& state, const ply_element& one, stock::text& why ) {

	stock::list < int32_t > roles;
	bool has [ PLY_ROLES ] = { };

	ply_roles_of ( one, roles );

	for ( int32_t role : roles )
		if ( role >= 0 )
			has [ role ] = true;

	if ( !has [ 0 ] || !has [ 1 ] || !has [ 2 ] || one.count > MODEL_VERTICES_MOST ) {

		why = stock::text ( one.count > MODEL_VERTICES_MOST ? "the model has too many points" : "the points have no x, y and z" );

		return false;

	}

	state.pointed = true;
	state.facing = has [ PLY_NORMAL ] && has [ PLY_NORMAL + 1 ] && has [ PLY_NORMAL + 2 ];
	state.placed = has [ PLY_PLACE ] && has [ PLY_PLACE + 1 ];
	state.inked = has [ PLY_INK ] && has [ PLY_INK + 1 ] && has [ PLY_INK + 2 ];

	for ( int64_t i = 0; i < one.count; i++ ) {

		double values [ PLY_ROLES ] = { };
		painting_ink ink;

		for ( int32_t p = 0; p < one.properties.count ( ); p++ ) {

			const ply_property& property = one.properties [ p ];
			int64_t many = 1;
			double value = 0.0;
			bool fine = property.counted < 0 || ( ply_whole ( state.file, property.counted, many ) && many >= 0 );

			for ( int64_t k = 0; fine && k < many; k++ )
				fine = ply_value ( state.file, property.type, value );

			if ( !fine ) {

				why = stock::writer ( ).add ( "point " ).number ( i + 1 ).add ( " does not read" ).take ( );

				return false;

			}

			if ( roles [ p ] >= PLY_INK )
				ink.parts [ roles [ p ] - PLY_INK ] = ply_tone ( value, property.type );
			else if ( roles [ p ] >= 0 )
				values [ roles [ p ] ] = value;

		}

		for ( int32_t k = 0; k < PLY_NORMAL; k++ )
			state.shape.positions.push ( static_cast < float > ( values [ k ] ) );

		for ( int32_t k = PLY_NORMAL; state.facing && k < PLY_PLACE; k++ )
			state.shape.normals.push ( static_cast < float > ( values [ k ] ) );

		for ( int32_t k = PLY_PLACE; state.placed && k < PLY_INK; k++ )
			state.shape.uvs.push ( static_cast < float > ( values [ k ] ) );

		state.inks.push ( ink );

	}

	state.points = static_cast < int32_t > ( one.count );

	return true;

}

bool models::ply_faces ( ply_reading& state, const ply_element& one, stock::text& why ) {

	stock::list < int32_t > roles;
	int32_t listed = ply_find ( one, "vertex_indices" );
	int32_t placed = ply_find ( one, "texcoord" );
	int32_t pictured = ply_find ( one, "texnumber" );
	bool inked = ply_find ( one, "red" ) >= 0 && ply_find ( one, "green" ) >= 0 && ply_find ( one, "blue" ) >= 0;

	ply_roles_of ( one, roles );
	listed = listed >= 0 ? listed : ply_find ( one, "vertex_index" );

	if ( one.count > 0 && ( !state.pointed || listed < 0 || one.properties [ listed ].counted < 0 ) ) {

		why = stock::text ( state.pointed ? "the faces do not list their points" : "the faces come before the points" );

		return false;

	}

	state.face_inked = state.face_inked || inked;

	for ( int64_t i = 0; i < one.count; i++ ) {

		painting_ink ink;
		int32_t look = 0;

		state.corners.clear ( );
		state.places.clear ( );

		for ( int32_t p = 0; p < one.properties.count ( ); p++ ) {

			const ply_property& property = one.properties [ p ];
			int64_t many = 1;
			double value = 0.0;
			bool fine = property.counted < 0 || ( ply_whole ( state.file, property.counted, many ) && many >= 0 );

			for ( int64_t k = 0; fine && k < many; k++ ) {

				int64_t point = 0;

				if ( p == listed ) {

					fine = ply_whole ( state.file, property.type, point );
					state.corners.push ( point );

				} else {

					fine = ply_value ( state.file, property.type, value );

					if ( fine && p == placed )
						state.places.push ( static_cast < float > ( value ) );

				}

			}

			if ( !fine ) {

				why = stock::writer ( ).add ( "face " ).number ( i + 1 ).add ( " does not read" ).take ( );

				return false;

			}

			if ( inked && roles [ p ] >= PLY_INK )
				ink.parts [ roles [ p ] - PLY_INK ] = ply_tone ( value, property.type );
			else if ( p == pictured && value >= 0.0 && value < static_cast < double > ( state.shape.looks.count ( ) ) )
				look = static_cast < int32_t > ( value );

		}

		if ( !ply_face ( state, inked ? &ink : nullptr, look, why ) ) {

			why = stock::writer ( ).add ( "face " ).number ( i + 1 ).add ( " " ).add ( why ).take ( );

			return false;

		}

	}

	return true;

}

bool models::ply_strips ( ply_reading& state, const ply_element& one, stock::text& why ) {

	int32_t listed = ply_find ( one, "vertex_indices" );

	if ( !state.pointed || one.properties.count ( ) != 1 || listed != 0 || one.properties [ 0 ].counted < 0 ) {

		why = stock::text ( "the triangle strips do not list their points" );

		return false;

	}

	for ( int64_t i = 0; i < one.count; i++ ) {

		int64_t many = 0;
		int64_t before [ 2 ] = { -1, -1 };
		int32_t length = 0;
		bool fine = ply_whole ( state.file, one.properties [ 0 ].counted, many );

		for ( int64_t k = 0; fine && k < many; k++ ) {

			int64_t point = 0;

			fine = ply_whole ( state.file, one.properties [ 0 ].type, point );

			if ( point < 0 ) {

				length = 0;

				continue;

			}

			if ( ++length > 2 ) {

				bool odd = length % 2 == 0;

				state.corners.clear ( );
				state.corners.push ( before [ odd ? 1 : 0 ] );
				state.corners.push ( before [ odd ? 0 : 1 ] );
				state.corners.push ( point );
				fine = fine && ply_face ( state, nullptr, 0, why );

			}

			before [ 0 ] = before [ 1 ];
			before [ 1 ] = point;

		}

		if ( !fine ) {

			why = stock::writer ( ).add ( "strip " ).number ( i + 1 ).add ( " does not read" ).take ( );

			return false;

		}

	}

	return true;

}

bool models::ply_face ( ply_reading& state, const painting_ink* ink, int32_t look, stock::text& why ) {

	gathering& shape = state.shape;
	int32_t corners = state.corners.count ( );
	bool placed = corners > 0 && state.places.count ( ) == corners * 2;
	int32_t first = shape.positions.count ( ) / 3;

	for ( int64_t point : state.corners )
		if ( point < 0 || point >= state.points ) {

			why = stock::writer ( ).add ( "names point " ).number ( point ).add ( " of " ).number ( state.points ).take ( );

			return false;

		}

	if ( corners < 3 )
		return true;

	if ( ink && first > MODEL_VERTICES_MOST - corners ) {

		why = stock::text ( "makes the model too large" );

		return false;

	}

	shape.face.clear ( );
	shape.look = look;

	for ( int32_t k = 0; k < corners; k++ ) {

		gathered_corner one;
		int32_t point = static_cast < int32_t > ( state.corners [ k ] );

		one.position = point;
		one.normal = state.facing ? point : -1;
		one.uv = state.placed ? point : -1;

		if ( placed ) {

			one.uv = shape.uvs.count ( ) / 2;
			shape.uvs.add ( state.places.data ( ) + k * 2, 2 );

		}

		if ( ink ) {

			float here [ 3 ] = { shape.positions [ point * 3 ], shape.positions [ point * 3 + 1 ], shape.positions [ point * 3 + 2 ] };

			one.position = first + k;
			shape.positions.add ( here, 3 );
			state.inks.push ( *ink );

		}

		shape.face.push ( one );

	}

	gather_face ( shape );

	return true;

}