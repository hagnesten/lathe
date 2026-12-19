#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"
#include "os/window/monitor_hdr/monitor_hdr.h"

#define GPU_SURFACE_IMAGES_MOST 8
#define GPU_HDR_PEAK_GUESS 1000.0f
#define GPU_HDR_LEAST_GUESS 0.001f
#define GPU_HDR_FRAME_GUESS 400.0f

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

	enum class color_range : int32_t {

		STANDARD,
		HDR10,
		EXTENDED,
		COUNT

	};

	enum class color_space : int32_t {

		SRGB,
		HDR10,
		EXTENDED_LINEAR,
		OTHER

	};

	struct surface_offer {

		format pixels = format::UNDEFINED;
		color_space space = color_space::SRGB;

	};

	struct hdr_metadata {

		float red [ 2 ] = { 0.708f, 0.292f };
		float green [ 2 ] = { 0.170f, 0.797f };
		float blue [ 2 ] = { 0.131f, 0.046f };
		float white [ 2 ] = { 0.3127f, 0.3290f };
		float luminance_most = GPU_HDR_PEAK_GUESS;
		float luminance_least = GPU_HDR_LEAST_GUESS;
		float content_light_most = GPU_HDR_PEAK_GUESS;
		float frame_light_most = GPU_HDR_FRAME_GUESS;

	};

	struct surface_desc {

		void* module = nullptr;
		void* window = nullptr;
		present_mode mode = present_mode::SYNC;
		color_range range = color_range::STANDARD;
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
		color_range range = color_range::STANDARD;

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

	color_range surface_range ( device on, surface which );

	bool surface_metadata ( device on, surface which, const hdr_metadata& given );

	int32_t surface_score ( const surface_offer& offer, color_range wanted );

	int32_t surface_pick ( const surface_offer* offers, int32_t count, color_range wanted, color_range& got );

	color_range surface_offer_range ( const surface_offer& offer );

	const char* color_range_name ( color_range range );

	bool color_range_parse ( const char* name, color_range& out );

	hdr_metadata hdr_metadata_for ( const os::monitor_hdr& display );

}