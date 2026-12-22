#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/known/known.h"

#define RULING_FILE "import.rules"
#define RULING_HEADER "lathe rules 1"
#define RULING_BYTES_MOST 65536
#define RULING_MOST 256
#define RULING_MATCH_MOST 128
#define RULING_STARS_MOST 8

namespace content {

	enum class rule_deed : uint8_t {

		RENAME,
		FOLDER,
		LABEL,
		SKIP,
		SETTING

	};

	struct import_rule {

		stock::text match;
		rule_deed deed = rule_deed::RENAME;
		stock::text word;
		stock::text value;

	};

	struct ruled_file {

		stock::text name;
		stock::text folder;
		stock::list < stock::text > labels;
		bool skipped = false;

	};

	bool ruling_is ( const stock::text& path );

	bool ruling_make ( const stock::text& match, const stock::text& word, const stock::text& value, import_rule& out, stock::text& why );

	const known_setting* ruling_setting_named ( const stock::text& word );

	int32_t ruling_stars ( const stock::text& words );

	bool ruling_label_fits ( const stock::text& label );

	bool ruling_matches ( const stock::text& match, const stock::text& name, stock::list < stock::text >& taken );

	stock::text ruling_rename ( const stock::text& to, const stock::text& name, const stock::list < stock::text >& taken );

	stock::text ruling_text ( const stock::list < import_rule >& from );

	bool ruling_parse ( const char* letters, int32_t size, stock::list < import_rule >& out, stock::text& why );

	bool ruling_load ( const stock::text& folder, stock::list < import_rule >& out, stock::text& why );

	bool ruling_gather ( const stock::text& root, const stock::text& folder, stock::list < import_rule >& out, stock::text& why );

	bool ruling_moves ( const stock::list < import_rule >& rules );

	void ruling_judge ( const stock::list < import_rule >& rules, const stock::text& name, ruled_file& out );

	const char* ruling_setting ( const stock::list < import_rule >& rules, const stock::text& name, const known_setting& rule );

}