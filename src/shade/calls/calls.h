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
		TRACE,
		BLOCKED,
		ATOMIC_ADD,
		ATOMIC_MAX,
		ATOMIC_OR,
		COUNT

	};

	enum class call_shape : int32_t {

		NUMBER,
		REAL,
		WHOLE,
		VECTOR,
		MATRIX,
		TEXTURE,
		RAY,
		ATOMIC,
		OTHER

	};

	struct intrinsic_call {

		checker& state;
		node* made;
		intrinsic which;
		int32_t count;

		bool wants ( int32_t number );

		bool reals ( int32_t number );

		node*& argument ( int32_t index );

	};

	intrinsic intrinsic_named ( slice name );

	const char* intrinsic_name ( intrinsic of );

	call_shape intrinsic_shape ( intrinsic of );

	int32_t intrinsic_arguments ( intrinsic of );

	bool intrinsic_pixel_only ( intrinsic of );

	const type* intrinsic_check ( checker& state, node*& slot, intrinsic which );

	const type* intrinsic_result ( intrinsic_call& call );

	const type* intrinsic_number_result ( intrinsic_call& call );

	const type* intrinsic_real_result ( intrinsic_call& call );

	const type* intrinsic_blend_result ( intrinsic_call& call );

	const type* intrinsic_whole_result ( intrinsic_call& call );

	const type* intrinsic_vector_result ( intrinsic_call& call );

	const type* intrinsic_bounce_result ( intrinsic_call& call );

	const type* intrinsic_truth_result ( intrinsic_call& call );

	const type* intrinsic_matrix_result ( intrinsic_call& call );

	const type* intrinsic_texture_result ( intrinsic_call& call );

	const type* intrinsic_sample_result ( intrinsic_call& call );

	const type* intrinsic_load_result ( intrinsic_call& call );

	const type* intrinsic_store_result ( intrinsic_call& call );

	const type* intrinsic_extent_result ( intrinsic_call& call );

	const type* intrinsic_ray_result ( intrinsic_call& call );

	const type* intrinsic_atomic_result ( intrinsic_call& call );

	const type* intrinsic_other_result ( intrinsic_call& call );

	bool intrinsic_real ( checker& state, node*& argument );

	int32_t texture_coordinates ( const type* texture, bool with_layer );

}