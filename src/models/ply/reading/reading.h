#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"
#include "models/painting/painting.h"
#include "models/ply/layout/layout.h"

#define PLY_ROLES 12
#define PLY_NAMES 23
#define PLY_NORMAL 3
#define PLY_PLACE 6
#define PLY_INK 8
#define PLY_PICTURES_MOST 256
#define PLY_PICTURE "TextureFile"

namespace models {

	struct ply_role {

		const char* name = nullptr;
		int32_t role = 0;

	};

	struct ply_reading {

		ply_file file;
		gathering shape;
		stock::list < painting_ink > inks;
		stock::list < int64_t > corners;
		stock::list < float > places;
		int32_t points = 0;
		bool pointed = false;
		bool placed = false;
		bool facing = false;
		bool inked = false;
		bool face_inked = false;

	};

	extern const ply_role ply_roles [ PLY_NAMES ];

	bool ply_load ( const stock::text& path, model& out, stock::text& why );

	bool ply_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why );

	void ply_side_files ( const stock::text& path, stock::list < stock::text >& out );

	void ply_pictures ( ply_reading& state );

	void ply_roles_of ( const ply_element& one, stock::list < int32_t >& out );

	bool ply_points ( ply_reading& state, const ply_element& one, stock::text& why );

	bool ply_faces ( ply_reading& state, const ply_element& one, stock::text& why );

	bool ply_strips ( ply_reading& state, const ply_element& one, stock::text& why );

	bool ply_face ( ply_reading& state, const painting_ink* ink, int32_t look, stock::text& why );

	uint8_t ply_tone ( double value, int32_t type );

}