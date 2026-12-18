#pragma once

#include "stock/math/double_double/double_double.h"

namespace stock {

	uint32_t two_over_pi_word ( int32_t offset );

	uint64_t wide_bits ( const uint32_t* limbs, int32_t position );

	int32_t reduce_huge ( double size, double_double& reduced );

	int32_t reduce_quarter_turns ( double size, double_double& reduced );

	double_double sin_kernel ( double_double reduced );

	double_double cos_kernel ( double_double reduced );

	float sin ( float value );

	double sin ( double value );

	float cos ( float value );

	double cos ( double value );

	void sin_cos ( float value, float& sine, float& cosine );

	void sin_cos ( double value, double& sine, double& cosine );

	float tan ( float value );

	double tan ( double value );

}