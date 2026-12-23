#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/transforms/transforms.h"
#include "stock/strings/text/text.h"
#include "graphics/solids/solids.h"
#include "graphics/vistas/vistas.h"
#include "models/model/model.h"

#define DIORAMAS_SCENE ".scene"
#define DIORAMAS_PIECES_MOST 32768
#define DIORAMAS_CORNERS_MOST 3000000
#define DIORAMAS_FILES_MOST 32
#define DIORAMAS_DEEP_MOST 64
#define DIORAMAS_LEVEL 1
#define DIORAMAS_CIRCLE 48
#define DIORAMAS_CUTOUT 0.5f
#define DIORAMAS_CELLS_MOST 4096
#define DIORAMAS_INSET 0.001f
#define DIORAMAS_TILES_MOST 65536
#define DIORAMAS_TILES_HEAD 4
#define DIORAMAS_TILES_SIDE 4096
#define DIORAMAS_FLIP_X 1u
#define DIORAMAS_FLIP_Y 2u
#define DIORAMAS_FLIP_ACROSS 4u
#define DIORAMAS_SUN_LEAST 0.05f

namespace graphics {

	struct diorama_piece {

		uint64_t id = 0;
		uint64_t parent = 0;
		stock::transform local;
		int32_t solid = -1;
		int32_t flat = -1;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		float size [ 2 ] = { 1.0f, 1.0f };
		float pivot [ 2 ] = { 0.5f, 0.5f };
		int32_t frame = 0;
		int32_t columns = 1;
		int32_t rows = 1;
		bool flip_x = false;
		bool flip_y = false;
		int32_t facing = -1;
		float cutout = DIORAMAS_CUTOUT;
		float cell [ 2 ] = { 1.0f, 1.0f };
		int32_t wide = 16;
		int32_t high = 16;
		stock::text model;
		stock::text picture;
		stock::text tiles;
		stock::text material;
		stock::list < uint8_t > cells;

	};

	struct diorama_file {

		stock::text path;
		int32_t first_image = 0;
		bool read = false;
		models::model made;

	};

	struct diorama_dress {

		stock::text path;
		bool read = false;
		models::model_part look;
		float placing [ 4 ] = { 1.0f, 1.0f, 0.0f, 0.0f };

	};

	struct diorama_work {

		stock::text root;
		stock::list < diorama_piece > pieces;
		stock::table < uint64_t, int32_t > known;
		stock::list < diorama_file > files;
		stock::list < stock::text > pictures;
		stock::list < int32_t > images;
		stock::list < diorama_dress > dresses;
		solid_set solids;
		vista view;
		int64_t bytes = 0;

	};

	bool dioramas_is ( const stock::text& path );

	bool dioramas_scene ( const stock::text& path );

	bool dioramas_read ( const stock::text& path, models::model& out, vista& view, stock::text& why );

	void dioramas_look ( diorama_work& work, bool scene );

	bool dioramas_gather ( const stock::list < uint8_t >& bytes, stock::list < diorama_piece >& out, vista& view, stock::text& why );

	void dioramas_take ( const stock::lines_document& from, int32_t line, int32_t which, diorama_piece& into, vista& view );

	bool dioramas_take_sprite ( const stock::lines_document& from, int32_t line, diorama_piece& into );

	bool dioramas_take_tiles ( const stock::lines_document& from, int32_t line, diorama_piece& into );

	int32_t dioramas_whole ( const stock::lines_document& from, int32_t line, int32_t least, int32_t most, int32_t otherwise );

	bool dioramas_place ( const diorama_work& work, int32_t which, stock::transform& out );

	bool dioramas_flat ( const stock::list < diorama_piece >& pieces );

	bool dioramas_solid_piece ( const diorama_piece& piece );

	void dioramas_solid ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_shape ( const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_sprite ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_face ( const vista& view, const diorama_piece& piece, stock::transform& place );

	void dioramas_tiles ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_tile ( const diorama_piece& piece, int32_t x, int32_t y, uint32_t value, uint32_t flips, const stock::transform& place, models::model& out );

	const diorama_dress* dioramas_dress ( diorama_work& work, const stock::text& relative, models::model& out );

	void dioramas_model ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	models::model_part& dioramas_part ( const diorama_piece& piece, models::model& out );

	void dioramas_corner ( const stock::transform& place, const float* at, const float* normal, const float* uv, models::model& out );

	int32_t dioramas_image ( diorama_work& work, const stock::text& relative, models::model& out );

	bool dioramas_poster ( const stock::text& path, stock::list < uint8_t >& out );

	bool dioramas_within ( const stock::text& root, const stock::text& relative, stock::text& out );

}