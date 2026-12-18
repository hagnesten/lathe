#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/store/store.h"
#include "shade/checker/checker.h"

namespace shade {

	enum class intrinsic : int32_t {

		NONE,
		ABS,
		SIGN,
		FLOOR,
		CEIL,
		ROUND,
		TRUNC,
		FRACT,
		MIN,
		MAX,
		CLAMP,
		SATURATE,
		LERP,
		STEP,
		SMOOTHSTEP,
		SQRT,
		RSQRT,
		POW,
		EXP,
		EXP2,
		LOG,
		LOG2,
		SIN,
		COS,
		TAN,
		ASIN,
		ACOS,
		ATAN,
		ATAN2,
		SINH,
		COSH,
		TANH,
		MOD,
		FMOD,
		DOT,
		CROSS,
		LENGTH,
		DISTANCE,
		NORMALIZE,
		REFLECT,
		REFRACT,
		ANY,
		ALL,
		SELECT,
		TRANSPOSE,
		DETERMINANT,
		INVERSE,
		DDX,
		DDY,
		FWIDTH,
		SAMPLE,
		SAMPLE_LEVEL,
		SAMPLE_BIAS,
		SAMPLE_GRAD,
		SAMPLE_COMPARE,
		LOAD,
		STORE,
		SIZE,
		LEVELS,
		GATHER,
		COUNT_BITS,
		FIRST_BIT_LOW,
		FIRST_BIT_HIGH,
		REVERSE_BITS,
		AS_FLOAT,
		AS_INT,
		AS_UINT,
		IS_NAN,
		IS_INF,
		BUFFER_COUNT,
		COUNT

	};

	enum class call_shape : int32_t {

		NUMBER,
		REAL,
		WHOLE,
		VECTOR,
		MATRIX,
		TEXTURE,
		OTHER

	};

	intrinsic intrinsic_named ( slice name );

	const char* intrinsic_name ( intrinsic of );

	call_shape intrinsic_shape ( intrinsic of );

	int32_t intrinsic_arguments ( intrinsic of );

	bool intrinsic_pixel_only ( intrinsic of );

	const type* intrinsic_check ( checker& state, node*& slot, intrinsic which );

	bool intrinsic_real ( checker& state, node*& argument );

	int32_t texture_coordinates ( const type* texture, bool with_layer );

}