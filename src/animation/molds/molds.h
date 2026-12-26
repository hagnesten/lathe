#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "animation/skins/skins.h"

#define MOLDS_MOST 64
#define MOLDS_HEAD_BYTES 8
#define MOLDS_NAME_MOST 64
#define MOLDS_FAINT 0.01f

namespace animation {

	struct mold_shape {

		stock::text name;
		stock::list < float > moves;

	};

	struct mold_data {

		uint32_t columns = 1;
		uint32_t rows = 1;
		stock::list < mold_shape > shapes;

	};

	struct mold_grab {

		stock::list < int32_t > points;
		stock::list < float > shares;

	};

	bool molds_is ( const world::world& in, world::entity one );

	bool molds_decode ( const uint8_t* bytes, int32_t size, mold_data& data, stock::text& why );

	void molds_encode ( const mold_data& data, stock::list < uint8_t >& out );

	bool molds_read ( const world::world& in, world::entity one, mold_data& out, stock::text& why );

	bool molds_write ( world::world& in, world::entity one, const mold_data& data );

	void molds_resample ( const float* from, uint32_t columns, uint32_t rows, uint32_t to_columns, uint32_t to_rows, stock::list < float >& out );

	int32_t molds_points ( uint32_t columns, uint32_t rows );

	void molds_sample ( const float* from, uint32_t columns, uint32_t rows, const web& at, stock::list < float >& out );

	void molds_fit ( mold_data& data, const skin_data& skin );

	void molds_carry ( mold_data& data, const web& from, const skin_data& skin );

	int32_t molds_find ( const mold_data& data, const char* name );

	float molds_weight ( const world::world& in, world::entity one, const char* name );

	bool molds_sum ( const world::world& in, world::entity one, const skin_data& skin, stock::list < float >& out );

	bool molds_reach ( const stock::list < double >& points, double x, double y, double radius, mold_grab& out );

	void molds_pull ( const world::world& in, world::entity one, const skin_data& skin, mold_shape& shape, const mold_grab& grab, float weight, double x, double y );

	void molds_ease ( mold_data& data, const skin_data& skin, int32_t which, const mold_grab& grab, float amount, bool smooth );

}