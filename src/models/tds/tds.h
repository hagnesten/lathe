#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"

#define TDS_HEAD 6
#define TDS_NAME_MOST 256
#define TDS_NEIGHBORS_MOST 256
#define TDS_FILE 0x4D4D
#define TDS_COLOR_FLOAT 0x0010
#define TDS_COLOR_BYTE 0x0011
#define TDS_COLOR_BYTE_LINEAR 0x0012
#define TDS_COLOR_FLOAT_LINEAR 0x0013
#define TDS_PERCENT_WHOLE 0x0030
#define TDS_PERCENT_FLOAT 0x0031
#define TDS_SCENE 0x3D3D
#define TDS_OBJECT 0x4000
#define TDS_MESH 0x4100
#define TDS_POINTS 0x4110
#define TDS_FACES 0x4120
#define TDS_FACE_LOOK 0x4130
#define TDS_PLACES 0x4140
#define TDS_SMOOTHING 0x4150
#define TDS_LOOK 0xAFFF
#define TDS_LOOK_NAME 0xA000
#define TDS_LOOK_COLOR 0xA020
#define TDS_LOOK_SHINE 0xA040
#define TDS_LOOK_CLEAR 0xA050
#define TDS_LOOK_LIGHTS_ITSELF 0xA080
#define TDS_LOOK_GLOW 0xA084
#define TDS_LOOK_IMAGE 0xA200
#define TDS_LOOK_BUMPS 0xA230
#define TDS_LOOK_GLOW_IMAGE 0xA33D
#define TDS_IMAGE_FILE 0xA300

namespace models {

	struct tds_chunk {

		int32_t kind = 0;
		int64_t from = 0;
		int64_t end = 0;

	};

	struct tds_mesh {

		stock::text name;
		stock::list < float > points;
		stock::list < float > places;
		stock::list < int32_t > faces;
		stock::list < int32_t > looks;
		stock::list < uint32_t > smoothing;

	};

	struct tds_reading {

		const uint8_t* bytes = nullptr;
		stock::text folder;
		gathering shape;
		stock::list < tds_mesh > meshes;

	};

	bool tds_load ( const stock::text& path, model& out, stock::text& why );

	bool tds_read ( const uint8_t* bytes, int64_t size, const stock::text& folder, model& out, stock::text& why );

	bool tds_parse ( tds_reading& state, int64_t size, stock::text& why );

	bool tds_next ( const tds_reading& state, int64_t& at, int64_t end, tds_chunk& out );

	int32_t tds_two ( const tds_reading& state, int64_t at, int64_t end );

	float tds_real ( const tds_reading& state, int64_t at, int64_t end );

	stock::text tds_name ( const tds_reading& state, int64_t& at, int64_t end );

	bool tds_color ( const tds_reading& state, const tds_chunk& holder, float* out );

	float tds_part ( const tds_reading& state, const tds_chunk& holder, float fallback );

	stock::text tds_image ( const tds_reading& state, const tds_chunk& holder );

	void tds_look ( tds_reading& state, const tds_chunk& holder );

	bool tds_object ( tds_reading& state, const tds_chunk& holder, stock::text& why );

	bool tds_mesh_read ( tds_reading& state, const tds_chunk& holder, tds_mesh& out, stock::text& why );

	void tds_faces ( tds_reading& state, const tds_chunk& holder, tds_mesh& out );

	void tds_normals ( const tds_mesh& mesh, stock::list < float >& out, stock::list < int32_t >& facing_of );

	bool tds_build ( tds_reading& state, model& out, stock::text& why );

	void tds_side_files ( const stock::text& path, stock::list < stock::text >& out );

}