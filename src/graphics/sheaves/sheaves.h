#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/frames/frames.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/sprites/sprites.h"

#define SHEAVES_IDLE 120

namespace graphics {

	struct sheaf_run {

		int32_t first = 0;
		int32_t count = 0;
		int32_t name = 0;
		bool crisp = false;

	};

	struct sprite_sheaf {

		uint64_t stamp = 0;
		uint64_t before = 0;
		const sprite_instance* instances = nullptr;
		int32_t count = 0;
		int32_t dirty_first = 0;
		int32_t dirty_count = 0;
		const stock::text* names = nullptr;
		int32_t name_count = 0;
		uint64_t arranged = 0;
		const sheaf_run* runs = nullptr;
		int32_t run_count = 0;

	};

	struct sheaf_window {

		int32_t first = 0;
		int32_t count = 0;
		float left = 0.0f;
		float top = 0.0f;
		float wide = 1.0f;
		float high = 1.0f;
		hull_shelf* hulls = nullptr;

	};

	struct sheaf_slot {

		uint64_t stamp = 0;
		gpu::buffer buffer;
		int64_t capacity = 0;
		int64_t used = 0;
		stock::list < int32_t > pictures;
		int64_t given_away = 0;
		int64_t layout = 0;
		uint64_t arranged = 0;
		int32_t send_first = 0;
		int32_t send_count = 0;
		stock::list < sheaf_window > windows;
		gpu::upload_slice waiting;
		int64_t waiting_at = 0;
		int64_t waiting_bytes = 0;

	};

	struct sheaf_shelf {

		stock::list < sheaf_slot > slots;
		int64_t sent = 0;

	};

	int32_t sheaves_take ( sheaf_shelf& shelf, const sprite_sheaf& from, int64_t frame );

	bool sheaves_send ( sheaf_shelf& shelf, sheaf_slot& slot, gpu::device on, const sprite_sheaf& from );

	void sheaves_window ( const sheaf_window& window, const sprite_instance* from, int32_t first, int32_t count, uint8_t* into );

	bool sheaves_upload ( sheaf_shelf& shelf, gpu::commands list );

	void sheaves_settle ( sheaf_shelf& shelf, gpu::device on, int64_t frame, bool everything );

}