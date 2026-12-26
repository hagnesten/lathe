#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SHADE_SET_COUNT 4
#define SHADE_TARGET_COUNT 8
#define SHADE_DRAW_CONSTANTS_MOST 128

namespace shade {

	enum class target : int32_t {

		NONE,
		SPIRV,
		COUNT

	};

	enum class stage : int32_t {

		VERTEX,
		PIXEL,
		COMPUTE,
		COUNT

	};

	enum class scalar : int32_t {

		NONE,
		BOOL,
		INT,
		UINT,
		FLOAT,
		COUNT

	};

	enum class built_in : int32_t {

		NONE,
		POSITION,
		VERTEX_INDEX,
		INSTANCE_INDEX,
		FRONT_FACING,
		DEPTH,
		THREAD_ID,
		GROUP_ID,
		LOCAL_ID,
		COVERAGE,
		COUNT

	};

	enum class resource_kind : int32_t {

		UNIFORM,
		DRAW_CONSTANTS,
		BUFFER,
		RW_BUFFER,
		TEXTURE,
		DEPTH_TEXTURE,
		IMAGE,
		SAMPLER,
		SAMPLER_COMPARE,
		RAY_SCENE,
		COUNT

	};

	enum class texture_shape : int32_t {

		NONE,
		TWO_D,
		TWO_D_ARRAY,
		THREE_D,
		CUBE,
		CUBE_ARRAY,
		TWO_D_SAMPLES,
		COUNT

	};

	enum class image_format : int32_t {

		NONE,
		RGBA32F,
		RGBA16F,
		R32F,
		RGBA8,
		RGBA8_SNORM,
		RGBA32I,
		RGBA16I,
		RGBA8I,
		R32I,
		RGBA32UI,
		RGBA16UI,
		RGBA8UI,
		R32UI,
		RG32F,
		RG16F,
		RG11B10F,
		R16F,
		RGBA16,
		RGB10A2,
		RG16,
		RG8,
		R16,
		R8,
		RGBA16_SNORM,
		RG16_SNORM,
		RG8_SNORM,
		R16_SNORM,
		R8_SNORM,
		RG32I,
		RG16I,
		RG8I,
		R16I,
		R8I,
		RGB10A2UI,
		RG32UI,
		RG16UI,
		RG8UI,
		R16UI,
		R8UI,
		COUNT

	};

	struct numeric {

		scalar of = scalar::NONE;
		int32_t rows = 1;
		int32_t columns = 1;

	};

	struct stage_value {

		stock::text name;
		numeric type;
		int32_t location = -1;
		built_in built = built_in::NONE;

	};

	struct member {

		stock::text name;
		stock::text type_name;
		numeric type;
		int32_t offset = 0;
		int32_t size = 0;
		int32_t count = 0;
		int32_t stride = 0;
		int32_t matrix_stride = 0;
		bool by_rows = false;
		stock::list < member > members;

	};

	struct resource {

		stock::text name;
		resource_kind kind = resource_kind::UNIFORM;
		int32_t set = -1;
		int32_t binding = -1;
		bool used = false;
		texture_shape shape = texture_shape::NONE;
		scalar sampled = scalar::NONE;
		image_format format = image_format::NONE;
		int32_t count = 1;
		int32_t size = 0;
		stock::text element_name;
		numeric element;
		stock::list < member > members;

	};

	struct option {

		stock::text name;
		scalar type = scalar::INT;
		int32_t value = 0;

	};

	struct reflection {

		stage of = stage::VERTEX;
		stock::text entry;
		stock::list < stage_value > inputs;
		stock::list < stage_value > outputs;
		stock::list < resource > resources;
		stock::list < option > options;
		int32_t group [ 3 ] = { 0, 0, 0 };

	};

	struct error {

		stock::text file;
		int32_t line = 0;
		int32_t column = 0;
		stock::text message;

	};

	typedef bool ( *import_reader ) ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	struct request {

		const char* file = "";
		const char* source = "";
		int32_t source_size = 0;
		const char* entry = "";
		target to = target::SPIRV;
		stock::list < option > options;
		import_reader reader = nullptr;
		void* reader_context = nullptr;
		const stock::list < stage_value >* previous = nullptr;
		bool guarded = false;

	};

	struct result {

		stock::list < error > errors;
		stock::list < uint32_t > words;
		reflection reflect;

	};

	struct compile_key {

		uint64_t first = 0;
		uint64_t second = 0;

	};

	struct compile_keeper {

		bool ( *find ) ( const compile_key& key, result& into ) = nullptr;
		void ( *add ) ( const compile_key& key, const result& from ) = nullptr;

	};

	extern const compile_keeper* keeper_now;

	struct node;

	struct store;

	struct problems;

	struct source;

	void compile_key_add ( compile_key& into, const void* bytes, int64_t size );

	void compile_key_number ( compile_key& into, int64_t value );

	compile_key compile_key_of ( const request& from, const stock::list < source >& files );

	bool compile_kept ( const compile_keeper& keeper, const compile_key& key, result& into );

	bool compile ( const request& from, result& into );

	node* compile_imports ( const request& from, store& memory, stock::list < source >& files, problems& report, node* tree, int32_t depth );

	const char* stage_name ( stage of );

	const char* scalar_name ( scalar of );

	const char* built_in_name ( built_in of );

	const char* resource_kind_name ( resource_kind of );

	const char* texture_shape_name ( texture_shape of );

	const char* image_format_name ( image_format of );

}