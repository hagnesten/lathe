#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace stock {

	struct ini_entry {

		int32_t section = 0;
		text key;
		text value;
		int32_t line = 0;

	};

	struct ini_document {

		list < text > sections;
		list < ini_entry > entries;
		text problem;
		int32_t line = 0;

	};

	bool ini_read ( const char* letters, int32_t size, ini_document& out );

	bool ini_fail ( ini_document& out, int32_t line, const char* why );

	bool ini_value ( const char* letters, int32_t size, text& out );

	int32_t ini_section ( const ini_document& document, const char* name );

	const char* ini_find ( const ini_document& document, const char* section, const char* key );

	bool ini_number ( const ini_document& document, const char* section, const char* key, double& out );

	bool ini_truth ( const ini_document& document, const char* section, const char* key, bool& out );

	void ini_write_section ( writer& out, const char* name );

	void ini_write_entry ( writer& out, const char* key, const char* value );

}