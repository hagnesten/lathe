#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace stock {

	enum class character_link : uint8_t {

		UNKNOWN,
		NEVER,
		CAUSES,
		BOTH,
		BEFORE,
		AFTER,
		THROUGH

	};

	enum class letter_form : uint8_t {

		NONE,
		ALONE,
		FIRST,
		MIDDLE,
		LAST

	};

	character_link character_link_of ( uint32_t code );

	uint32_t character_script_of ( uint32_t code );

	bool linking_goes_on ( character_link link );

	bool linking_goes_back ( character_link link );

	void linking_forms ( const uint32_t* codes, int32_t count, list < letter_form >& out );

}