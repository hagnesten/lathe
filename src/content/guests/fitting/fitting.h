#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define FITTING_WALKER 143
#define FITTING_TRAIL 96
#define FITTING_LINE 120
#define FITTING_AGENT 195
#define FITTING_DETAIL 205
#define FITTING_SETTINGS 104
#define FITTING_LEVELS_MOST 8
#define FITTING_POINTS_MOST 4096
#define FITTING_SKY 10304
#define FITTING_LATE 1000000

namespace content {

	bool fitting_known ( const guest_part& part );

	bool fitting_put ( guest_turn& turn, const guest_part& part, uint64_t key, const stock::text& name );

	void fitting_walker ( guest_turn& turn, const guest_part& part, uint64_t key );

	void fitting_trail ( guest_turn& turn, const guest_part& part, uint64_t key );

	void fitting_line ( guest_turn& turn, const guest_part& part, uint64_t key, const stock::text& name );

	void fitting_agent ( guest_turn& turn, const guest_part& part, uint64_t key );

	void fitting_colors ( const guest_part& part, double* first, double* last );

	double fitting_width ( const guest_part& part, bool last );

	void fitting_hide ( guest_turn& turn );

	void fitting_scene ( guest_turn& turn, int32_t order );

	void fitting_fog ( guest_turn& turn, const guest_part& part, int32_t order );

	void fitting_sky ( guest_turn& turn, const guest_part& part, int32_t order );

}