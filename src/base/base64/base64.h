#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace base {

	enum class base64_form : int32_t {

		STANDARD,
		STANDARD_BARE,
		URL,
		URL_BARE

	};

	bool base64_url ( base64_form form );

	bool base64_padded ( base64_form form );

	int32_t base64_value ( char letter, bool url );

	text base64_write ( const void* data, int64_t size, base64_form form = base64_form::STANDARD );

	bool base64_read ( const char* letters, int32_t amount, list < uint8_t >& out, base64_form form = base64_form::STANDARD );

}