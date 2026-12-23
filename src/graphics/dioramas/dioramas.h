#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/transforms/transforms.h"
#include "stock/strings/text/text.h"
#include "graphics/solids/solids.h"
#include "models/model/model.h"

#define DIORAMAS_PIECES_MOST 4096
#define DIORAMAS_CORNERS_MOST 3000000
#define DIORAMAS_FILES_MOST 32
#define DIORAMAS_DEEP_MOST 64
#define DIORAMAS_LEVEL 1
#define DIORAMAS_CIRCLE 48
#define DIORAMAS_CUTOUT 0.5f
#define DIORAMAS_CELLS_MOST 4096
#define DIORAMAS_INSET 0.001f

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
		stock::text model;
		stock::text picture;

	};

	struct diorama_file {

		stock::text path;
		int32_t first_image = 0;
		bool read = false;
		models::model made;

	};

	struct diorama_work {

		stock::text root;
		stock::list < diorama_piece > pieces;
		stock::table < uint64_t, int32_t > known;
		stock::list < diorama_file > files;
		stock::list < stock::text > pictures;
		stock::list < int32_t > images;
		solid_set solids;
		int64_t bytes = 0;

	};

	bool dioramas_is ( const stock::text& path );

	bool dioramas_read ( const stock::text& path, models::model& out, bool& flat, stock::text& why );

	bool dioramas_gather ( const stock::list < uint8_t >& bytes, stock::list < diorama_piece >& out, stock::text& why );

	void dioramas_take ( const stock::lines_document& from, int32_t line, diorama_piece& into );

	bool dioramas_numbers ( const stock::lines_document& from, int32_t line, float* out, int32_t count );

	int32_t dioramas_whole ( const stock::lines_document& from, int32_t line, int32_t least, int32_t most, int32_t otherwise );

	bool dioramas_place ( const diorama_work& work, int32_t which, stock::transform& out );

	bool dioramas_flat ( const stock::list < diorama_piece >& pieces );

	void dioramas_solid ( const diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_shape ( const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_sprite ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	void dioramas_model ( diorama_work& work, const diorama_piece& piece, const stock::transform& place, models::model& out );

	models::model_part& dioramas_part ( const diorama_piece& piece, models::model& out );

	void dioramas_corner ( const stock::transform& place, const float* at, const float* normal, const float* uv, models::model& out );

	int32_t dioramas_image ( diorama_work& work, const stock::text& relative, models::model& out );

	bool dioramas_within ( const stock::text& root, const stock::text& relative, stock::text& out );

}