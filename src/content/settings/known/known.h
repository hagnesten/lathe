#pragma once

#include "stock/essentials/integers/integers.h"
#include "content/kinds/kinds.h"

#define KNOWN_SETTINGS 27
#define KNOWN_OPTIONS_MOST 10
#define KNOWN_TYPED_MOST 4096

namespace content {

	struct known_setting {

		asset_kind kind = asset_kind::NONE;
		const char* name = nullptr;
		const char* title = nullptr;
		const char* tip = nullptr;
		const char* options [ KNOWN_OPTIONS_MOST ] = { };

	};

	extern const known_setting known_settings [ KNOWN_SETTINGS ];

	const known_setting* known_find ( asset_kind kind, const char* name );

	bool known_has ( asset_kind kind );

	bool known_typed ( const known_setting& one );

	bool known_truth ( const known_setting& one );

	bool known_fits ( const known_setting& one, const char* value );

	int32_t known_option ( const known_setting& one, const char* value );

}