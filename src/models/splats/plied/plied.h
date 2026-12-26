#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/ply/layout/layout.h"
#include "models/splats/cloud/cloud.h"

#define PLIED_CHUNK 256
#define PLIED_BOUNDS 18
#define PLIED_TERMS 45
#define PLIED_FAR 10000.0
#define PLIED_PACKED_MOST 4.0f

namespace models {

	enum class plied_kind : int32_t {

		NONE,
		MESH,
		POINTS,
		SPLATS,
		PACKED

	};

	struct plied_row {

		int32_t at = -1;
		int32_t type = 0;
		int32_t offset = 0;

	};

	struct plied_reading {

		ply_file file;
		int64_t start = 0;
		int64_t count = 0;
		int64_t stride = 0;
		stock::list < double > numbers;
		stock::list < float > bounds;
		int32_t bound_columns = 0;

	};

	plied_kind plied_kind_of ( const ply_file& file );

	plied_kind plied_look ( const uint8_t* bytes, int64_t size );

	bool plied_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why );

	bool plied_rows ( plied_reading& state, const ply_element& one, stock::text& why );

	bool plied_row_open ( plied_reading& state, const ply_element& one, int64_t index );

	plied_row plied_find ( const ply_element& one, const char* name );

	double plied_number ( plied_reading& state, const plied_row& row, int64_t index );

	bool plied_splats ( plied_reading& state, const ply_element& one, splat_cloud& out, stock::text& why );

	bool plied_points ( plied_reading& state, const ply_element& one, splat_cloud& out, stock::text& why );

	bool plied_chunks ( plied_reading& state, const ply_element& one, stock::text& why );

	bool plied_packed ( plied_reading& state, const ply_element& one, const ply_element* shining, splat_cloud& out, stock::text& why );

	stock::quaternion plied_turn ( uint32_t bits );

	bool plied_shine ( plied_reading& state, const ply_element& one, stock::list < uint8_t >& out, int32_t& columns, stock::text& why );

	int32_t plied_bands ( int32_t columns );

	float plied_share ( uint32_t bits, int32_t shift, int32_t width );

}