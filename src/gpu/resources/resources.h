#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"
#include "gpu/formats/formats.h"

#define GPU_BUFFER_VERTEX 0x01u
#define GPU_BUFFER_INDEX 0x02u
#define GPU_BUFFER_UNIFORM 0x04u
#define GPU_BUFFER_STORAGE 0x08u
#define GPU_BUFFER_INDIRECT 0x10u
#define GPU_BUFFER_COPY_SOURCE 0x20u
#define GPU_BUFFER_COPY_TARGET 0x40u
#define GPU_BUFFER_RAYS 0x80u
#define GPU_BUFFER_RAY_STORAGE 0x100u
#define GPU_TEXTURE_SAMPLED 0x01u
#define GPU_TEXTURE_STORAGE 0x02u
#define GPU_TEXTURE_COLOR_TARGET 0x04u
#define GPU_TEXTURE_DEPTH_TARGET 0x08u
#define GPU_TEXTURE_COPY_SOURCE 0x10u
#define GPU_TEXTURE_COPY_TARGET 0x20u
#define GPU_ALL_MIPS ( -1 )
#define GPU_ALL_LAYERS ( -1 )

namespace gpu {

	enum class memory_kind : int32_t {

		GPU,
		UPLOAD,
		READBACK,
		COUNT

	};

	enum class texture_kind : int32_t {

		FLAT,
		FLAT_ARRAY,
		VOLUME,
		CUBE,
		CUBE_ARRAY

	};

	enum class texture_part : int32_t {

		COLOR,
		DEPTH,
		STENCIL

	};

	enum class filter : int32_t {

		NEAREST,
		LINEAR

	};

	enum class address : int32_t {

		REPEAT,
		MIRROR,
		CLAMP,
		BORDER_CLEAR,
		BORDER_BLACK,
		BORDER_WHITE

	};

	enum class compare : int32_t {

		NEVER,
		LESS,
		EQUAL,
		LESS_EQUAL,
		GREATER,
		NOT_EQUAL,
		GREATER_EQUAL,
		ALWAYS

	};

	struct buffer_desc {

		int64_t size = 0;
		uint32_t uses = 0;
		memory_kind memory = memory_kind::GPU;
		const char* name = "";

	};

	struct texture_desc {

		texture_kind kind = texture_kind::FLAT;
		format pixels = format::RGBA8_UNORM;
		int32_t width = 1;
		int32_t height = 1;
		int32_t depth = 1;
		int32_t mips = 1;
		int32_t layers = 1;
		int32_t samples = 1;
		uint32_t uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
		const char* name = "";

	};

	struct view_desc {

		texture of;
		texture_kind kind = texture_kind::FLAT;
		format pixels = format::UNDEFINED;
		int32_t first_mip = 0;
		int32_t mips = GPU_ALL_MIPS;
		int32_t first_layer = 0;
		int32_t layers = GPU_ALL_LAYERS;
		texture_part part = texture_part::COLOR;

	};

	struct sampler_desc {

		filter larger = filter::LINEAR;
		filter smaller = filter::LINEAR;
		filter between_mips = filter::LINEAR;
		address u = address::REPEAT;
		address v = address::REPEAT;
		address w = address::REPEAT;
		float anisotropy = 1.0f;
		bool comparing = false;
		compare compare_with = compare::GREATER_EQUAL;
		float lod_least = 0.0f;
		float lod_most = 1000.0f;
		float lod_bias = 0.0f;
		const char* name = "";

	};

	struct texture_copy {

		int64_t buffer_offset = 0;
		int32_t row_pixels = 0;
		int32_t rows = 0;
		int32_t mip = 0;
		int32_t first_layer = 0;
		int32_t layers = 1;
		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 1;
		texture_part part = texture_part::COLOR;

	};

	struct buffer_record {

		buffer_desc desc;
		stock::text name;
		void* native = nullptr;
		uint8_t* mapped = nullptr;
		uint64_t read_frame = 0;
		bool internal = false;

	};

	struct texture_record {

		texture_desc desc;
		stock::text name;
		void* native = nullptr;
		view whole;
		bool borrowed = false;

	};

	struct view_record {

		view_desc desc;
		void* native = nullptr;
		bool internal = false;

	};

	struct sampler_record {

		sampler_desc desc;
		stock::text name;
		void* native = nullptr;

	};

	struct memory_totals {

		int64_t bytes [ static_cast < int32_t > ( memory_kind::COUNT ) ] = { 0, 0, 0 };
		int64_t reserved [ static_cast < int32_t > ( memory_kind::COUNT ) ] = { 0, 0, 0 };
		int32_t blocks = 0;
		int64_t elsewhere = 0;
		int32_t refused = 0;

	};

	buffer buffer_make ( device on, const buffer_desc& desc );

	void buffer_destroy ( device on, buffer which );

	const buffer_desc* buffer_about ( device on, buffer which );

	uint8_t* buffer_mapped ( device on, buffer which );

	bool buffer_in_flight ( device on, buffer which );

	texture texture_make ( device on, const texture_desc& desc );

	void texture_destroy ( device on, texture which );

	const texture_desc* texture_about ( device on, texture which );

	view texture_view ( device on, texture which );

	view view_make ( device on, const view_desc& desc );

	void view_destroy ( device on, view which );

	sampler sampler_make ( device on, const sampler_desc& desc );

	void sampler_destroy ( device on, sampler which );

	bool format_usable ( device on, format which, uint32_t texture_uses );

	memory_totals memory_used ( device on );

	int32_t objects_alive ( device on );

	int32_t texture_mip_size ( int32_t size, int32_t mip );

	bool texture_desc_valid ( const texture_desc& desc, stock::text& why );

	const char* memory_kind_name ( memory_kind kind );

}