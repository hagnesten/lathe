#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "models/model/model.h"

#define MOLDING_KIND 43
#define MOLDING_CHANNELS 14
#define MOLDING_STREAMS 4
#define MOLDING_FORMATS 12
#define MOLDING_OLD_CHANNELS 8
#define MOLDING_NEW_CHANNELS 12
#define MOLDING_PLACE 0
#define MOLDING_NORMAL 1
#define MOLDING_TINT 3
#define MOLDING_UV 4
#define MOLDING_UV_BITS 4
#define MOLDING_UV_KNOWN 4u
#define MOLDING_ENDING "_meshes.glb"

namespace content {

	struct mold_channel {

		int32_t stream = 0;
		int32_t offset = 0;
		int32_t format = 0;
		int32_t parts = 0;

	};

	struct mold {

		const sheet& held;
		int32_t root = SHEETS_NONE;
		int32_t year = 0;
		int32_t vertices = 0;
		int32_t node = 0;
		models::model& out;
		mold_channel channels [ MOLDING_CHANNELS ];
		stock::list < uint8_t > bytes;
		int64_t starts [ MOLDING_STREAMS ] = { };
		int32_t strides [ MOLDING_STREAMS ] = { };
		stock::list < uint32_t > indices;
		bool normals = false;

	};

	int32_t molding_file ( const guest_company& company, const guest_cast& cast, const guest_part& part, guest_link& link );

	bool molding_holds ( guest_company& company, int32_t file, int64_t id );

	void molding_look ( guest_company& company, int32_t file, guest_model& out );

	bool molding_mesh ( mold& in, guest_shape& shape );

	bool molding_plain ( mold& in );

	void molding_channels ( mold& in );

	bool molding_reads ( const mold& in, int32_t channel, int32_t vertex, float ( &out ) [ 4 ] );

	bool molding_pressed ( mold& in );

	bool molding_floats ( const mold& in, const char* name, stock::list < float >& out );

	bool molding_wholes ( const mold& in, const char* name, stock::list < uint32_t >& out );

	void molding_pressed_normals ( mold& in );

	void molding_pressed_uvs ( mold& in );

	void molding_parts ( mold& in, guest_shape& shape );

	void molding_corner ( mold& in, int64_t base, int64_t at, uint32_t ( &out ) [ 3 ], const int32_t ( &order ) [ 3 ] );

	void molding_shapes ( mold& in );

	int32_t molding_size ( int32_t format );

}