#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "gpu/device/device.h"
#include "graphics/meshes/meshes.h"
#include "models/model/model.h"

#define TURNING_EYE_FAR 10000.0f
#define TURNING_CELL_LEAST 4
#define TURNING_CELL_MOST 512
#define TURNING_SHEET_MOST 8192
#define TURNING_ANGLES_MOST 16
#define TURNING_CLIPS_MOST 32
#define TURNING_FRAMES_MOST 240
#define TURNING_RATE_MOST 120.0f
#define TURNING_MARGIN 1.0f
#define TURNING_AMBIENT 0.3f
#define TURNING_SPLIT 0.5f

namespace graphics {

	struct turning_request {

		stock::text root;
		stock::text model;
		stock::list < stock::text > clips;
		stock::list < float > yaws;
		float pitch = 0.0f;
		float rate = 12.0f;
		int32_t cell = 32;
		bool lit = true;

	};

	struct turning_row {

		stock::text clip;
		float yaw = 0.0f;
		int32_t frames = 1;
		float length = 0.0f;

	};

	struct turning_frame {

		stock::list < turning_row > rows;
		int32_t columns = 1;
		float scale = 1.0f;
		float origin [ 2 ] = { 0.0f, 0.0f };
		float near = 0.0f;
		float far = 1.0f;
		float reach = 1.0f;

	};

	struct turning_basis {

		stock::vector3 right = { 1.0f, 0.0f, 0.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		stock::vector3 forward = { 0.0f, 0.0f, -1.0f };

	};

	struct turning_sheet {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < float > color;
		stock::list < float > normal;
		stock::list < float > depth;

	};

	bool turning_load ( const turning_request& asked, models::model& out, stock::text& why );

	turning_basis turning_view_basis ( float yaw, float pitch );

	void turning_posed ( const models::model& data, const models::model_clip* clip, float time, stock::list < stock::vector3 >& out );

	bool turning_fit ( const models::model& data, const turning_request& asked, turning_frame& out, stock::text& why );

	void turning_matrix ( const turning_request& asked, const turning_frame& frame, float yaw, float* view_projection, float* eye );

	void turning_light ( const turning_frame& frame, float yaw, float pitch, int32_t output, mesh_light& out );

	bool turning_pass ( mesh_drawer& drawer, const turning_request& asked, const turning_frame& frame, int32_t output, stock::list < float >& out, stock::text& why );

	bool turning_draw ( gpu::device on, const turning_request& asked, const turning_frame& frame, turning_sheet& out, stock::text& why );

}