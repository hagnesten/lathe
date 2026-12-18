#pragma once

#include "stock/math/double_double/double_double.h"

#define TABLES_EXP_STEPS 128
#define TABLES_LOG_FIRST 90
#define TABLES_LOG_COUNT 92
#define TABLES_ATAN_STEPS 64
#define TABLES_TWO_OVER_PI_WORDS 40

namespace stock {

	constexpr double_double pi_parts = { 0x1.921fb54442d18p+1, 0x1.1a62633145c07p-53 };
	constexpr double_double half_pi_parts = { 0x1.921fb54442d18p+0, 0x1.1a62633145c07p-54 };
	constexpr double_double ln_two_parts = { 0x1.62e42fefa39efp-1, 0x1.abc9e3b39803fp-56 };
	constexpr double_double inverse_ln_two_parts = { 0x1.71547652b82fep+0, 0x1.777d0ffda0d24p-56 };
	constexpr double_double inverse_ln_ten_parts = { 0x1.bcb7b1526e50ep-2, 0x1.95355baaafad3p-57 };
	constexpr double_double log10_two_parts = { 0x1.34413509f79ffp-2, -0x1.9dc1da994fd21p-59 };

	constexpr double half_pi_first = 0x1.921fb544p+0;
	constexpr double half_pi_second = 0x1.0b4611a6p-34;
	constexpr double half_pi_third = 0x1.3198a2ep-69;
	constexpr double half_pi_fourth = 0x1.b839a252049c1p-104;
	constexpr double two_over_pi = 0x1.45f306dc9c883p-1;

	constexpr double exp_step_high = 0x1.62e42fefcp-8;
	constexpr double exp_step_low = -0x1.c610ca86c3899p-44;
	constexpr double exp_inverse_step = 0x1.71547652b82fep+7;

	constexpr double cube_root_two = 0x1.428a2f98d728bp+0;
	constexpr double cube_root_four = 0x1.965fea53d6e3dp+0;

	extern const double exp_table [ TABLES_EXP_STEPS * 2 ];

	extern const double log_table [ TABLES_LOG_COUNT * 2 ];

	extern const double atan_table [ ( TABLES_ATAN_STEPS + 1 ) * 2 ];

	extern const uint32_t two_over_pi_bits [ TABLES_TWO_OVER_PI_WORDS ];

}