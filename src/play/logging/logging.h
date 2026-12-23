#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"
#include "play/telling/telling.h"

#define LOGGING_RECORDS "jsonl"

namespace play {

	struct log_file {

		os::file out;
		bool records = false;
		const telling_state* from = nullptr;
		int64_t written = 0;

	};

	bool logging_open ( log_file& into, const stock::text& path, stock::text& why );

	bool logging_put ( log_file& into, telling_state& from );

	void logging_line ( const telling_line& one, stock::writer& out );

	void logging_record ( const telling_line& one, stock::writer& out );

	void logging_since ( const telling_state& from, int64_t serial, lathe::report_level least, bool records, stock::writer& out );

}