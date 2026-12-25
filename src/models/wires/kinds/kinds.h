#pragma once

#include "stock/essentials/integers/integers.h"

#define WIRE_INPUTS 24
#define WIRE_OUTPUTS 8
#define WIRE_ANY 0
#define WIRE_OWN -1
#define WIRE_KINDS 64

namespace models {

	enum class wire_group : int32_t {

		SURFACE,
		VALUES,
		PICTURES,
		PLACES,
		MATH,
		SHAPING,
		VECTORS,
		PATTERNS,
		PARTS,
		FILTER,
		LIVE,
		COUNT

	};

	enum class wire_use : int32_t {

		ANY,
		MATERIAL,
		FILTER,
		LIVE

	};

	enum class wire_setting : int32_t {

		NONE,
		NUMBER,
		NUMBERS,
		COLOR,
		PICTURE,
		DATA,
		FILE,
		SOCKET,
		FORMULA,
		FUNCTION,
		LEVELS

	};

	struct wire_input {

		const char* name = nullptr;
		int32_t width = WIRE_ANY;
		float usual = 0.0f;
		const char* otherwise = nullptr;

	};

	struct wire_output {

		const char* name = nullptr;
		int32_t width = WIRE_ANY;
		const char* form = nullptr;

	};

	struct wire_kind {

		const char* name = nullptr;
		const char* title = nullptr;
		wire_group group = wire_group::MATH;
		const char* tip = nullptr;
		wire_setting setting = wire_setting::NONE;
		wire_input inputs [ WIRE_INPUTS ] = { };
		wire_output outputs [ WIRE_OUTPUTS ] = { };
		const char* body = nullptr;
		const char* needs = nullptr;
		wire_use use = wire_use::ANY;

	};

	extern const wire_kind wire_kinds [ WIRE_KINDS ];

	extern const char* const wire_group_names [ static_cast < int32_t > ( wire_group::COUNT ) ];

	extern const char* const wire_noise_source;

	extern const char* const wire_cells_source;

	const wire_kind* kinds_find ( const char* name );

	bool kinds_ends ( const char* name );

	const char* kinds_end ( wire_use use );

	wire_use kinds_use ( const char* end );

	const wire_input* kinds_input ( const wire_kind& of, const char* name );

	int32_t kinds_inputs ( const wire_kind& of );

	int32_t kinds_outputs ( const wire_kind& of );

}