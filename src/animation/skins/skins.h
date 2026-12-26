#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "animation/affine/affine.h"
#include "animation/webs/webs.h"

#define SKINS_BONES 8
#define SKINS_INFLUENCES 4
#define SKINS_VERTEX_BYTES 12
#define SKINS_BIND_BYTES 24
#define SKINS_GRID_MOST 64
#define SKINS_WHOLE 65535u
#define SKINS_NO_SLOT 255

namespace animation {

	struct skin_vertex {

		uint8_t slots [ SKINS_INFLUENCES ] = { SKINS_NO_SLOT, SKINS_NO_SLOT, SKINS_NO_SLOT, SKINS_NO_SLOT };
		uint16_t weights [ SKINS_INFLUENCES ] = { 0, 0, 0, 0 };

	};

	struct skin_bind {

		float m [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
		float x = 0.0f;
		float y = 0.0f;

	};

	struct skin_data {

		world::entity bones [ SKINS_BONES ];
		skin_bind binds [ SKINS_BONES ];
		uint32_t columns = 1;
		uint32_t rows = 1;
		web mesh;
		stock::list < skin_vertex > vertices;
		bool own = false;
		bool weighted = false;
		bool bound = false;

	};

	struct skin_mesh {

		stock::list < double > points;
		stock::list < float > corners;
		stock::list < int32_t > triangles;
		uint32_t columns = 1;
		uint32_t rows = 1;
		bool own = false;

	};

	bool skins_is ( const world::world& in, world::entity one );

	bool skins_held ( const world::world& in, world::entity one );

	bool skins_read ( const world::world& in, world::entity one, skin_data& out, stock::text& why );

	int32_t skins_vertex_count ( uint32_t columns, uint32_t rows );

	int32_t skins_count ( const skin_data& data );

	void skins_place ( const skin_data& data, const float* size, const float* pivot, int32_t index, float& x, float& y, float& u, float& v );

	void skins_near ( const skin_data& data, int32_t index, stock::list < int32_t >& out );

	void skins_web ( const world::world& in, world::entity one, const skin_data& data, web& out );

	void skins_local ( const float* size, const float* pivot, uint32_t columns, uint32_t rows, int32_t index, float& x, float& y, float& u, float& v );

	void skins_sprite ( const world::world& in, world::entity one, float* size, float* pivot );

	bool skins_mesh ( const world::world& in, world::entity one, skin_mesh& out );

	affine_2d skins_lean ( const world::world& in, world::entity one, const skin_data& data, int32_t index );

	void skins_triangles ( uint32_t columns, uint32_t rows, stock::list < int32_t >& out );

	bool skins_bind ( world::world& in, world::entity one, const world::entity* bones, int32_t count, stock::text& why );

	bool skins_weights_write ( world::world& in, world::entity one, uint32_t columns, uint32_t rows, const stock::list < skin_vertex >& vertices );

	bool skins_weights_keep ( world::world& in, world::entity one, const skin_data& data, const stock::list < skin_vertex >& vertices );

	bool skins_mesh_write ( world::world& in, world::entity one, const web& mesh, const stock::list < skin_vertex >& vertices );

	void skins_weights_encode ( const stock::list < skin_vertex >& vertices, stock::list < uint8_t >& out );

	bool skins_weights_decode ( const uint8_t* bytes, int32_t size, int32_t count, stock::list < skin_vertex >& out, stock::text& why, const char* on = "grid" );

	int32_t skins_slot_of ( const skin_data& data, world::entity bone );

}