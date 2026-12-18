#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"

#define GPU_SURFACE_IMAGES_MOST 8

namespace gpu {

	struct surface {

		uint32_t value = 0;

	};

	enum class present_mode : int32_t {

		SYNC,
		MAILBOX,
		IMMEDIATE,
		ADAPTIVE

	};

	struct surface_desc {

		void* module = nullptr;
		void* window = nullptr;
		present_mode mode = present_mode::SYNC;
		bool hdr = false;
		int32_t images = 3;
		const char* name = "";

	};

	struct surface_images {

		void* objects [ GPU_SURFACE_IMAGES_MOST ] = { };
		int32_t count = 0;
		int32_t width = 0;
		int32_t height = 0;
		format pixels = format::UNDEFINED;
		present_mode mode = present_mode::SYNC;
		bool hdr = false;

	};

	struct surface_record {

		surface_desc desc;
		void* native = nullptr;
		texture images [ GPU_SURFACE_IMAGES_MOST ];
		surface_images facts;
		int32_t current = -1;
		uint64_t made_frame = 0;

	};

	surface surface_make ( device on, const surface_desc& desc );

	void surface_destroy ( device on, surface which );

	texture surface_acquire ( device on, surface which );

	format surface_format ( device on, surface which );

	int32_t surface_width ( device on, surface which );

	int32_t surface_height ( device on, surface which );

	present_mode surface_mode ( device on, surface which );

	void surface_adopt ( device on, surface_record& record );

	void surfaces_present ( device on );

	const char* present_mode_name ( present_mode mode );

}