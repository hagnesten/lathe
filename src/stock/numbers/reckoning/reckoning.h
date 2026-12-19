#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define RECKONING_DEPTH 64
#define RECKONING_ARGUMENTS 3
#define RECKONING_NAME_MOST 16

namespace stock {

	struct reckoning_state {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t depth = 0;
		bool fine = true;
		text why;

	};

	bool reckon ( const char* letters, int32_t size, double current, double& out, text& why );

	double reckon_sum ( reckoning_state& state );

	double reckon_product ( reckoning_state& state );

	double reckon_power ( reckoning_state& state );

	double reckon_unary ( reckoning_state& state );

	double reckon_atom ( reckoning_state& state );

	double reckon_call ( reckoning_state& state, const text& name, const double* given, int32_t count );

	void reckon_space ( reckoning_state& state );

	bool reckon_take ( reckoning_state& state, char letter );

	void reckon_fail ( reckoning_state& state, const char* why );

}