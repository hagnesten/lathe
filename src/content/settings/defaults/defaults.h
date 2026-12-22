#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/known/known.h"

#define DEFAULTS_FILE "import.defaults"
#define DEFAULTS_HEADER "lathe defaults 1"
#define DEFAULTS_BYTES_MOST 65536
#define DEFAULTS_DEEPEST 64

namespace content {

	struct folder_default {

		asset_kind kind = asset_kind::NONE;
		stock::text name;
		stock::text value;

	};

	struct settled_setting {

		const known_setting* rule = nullptr;
		stock::text value;
		stock::text from;

	};

	stock::text defaults_text ( const stock::list < folder_default >& from );

	bool defaults_parse ( const char* letters, int32_t size, stock::list < folder_default >& out );

	bool defaults_load ( const stock::text& folder, stock::list < folder_default >& out, stock::text& why );

	bool defaults_save ( const stock::text& folder, const stock::list < folder_default >& from, stock::text& why );

	const char* defaults_value ( const stock::list < folder_default >& in, asset_kind kind, const char* name );

	void defaults_set ( stock::list < folder_default >& into, asset_kind kind, const char* name, const char* value );

	void defaults_settle ( const stock::text& root, const stock::text& path, asset_kind kind, stock::list < settled_setting >& out );

	stock::text defaults_words ( const stock::list < settled_setting >& settled );

}