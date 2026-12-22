#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define REFLECT_PROBLEMS_MOST 1000

namespace code {

	enum class problem_level : uint8_t {

		ERROR,
		WARNING,
		NOTE

	};

	struct problem {

		problem_level level = problem_level::ERROR;
		stock::text file;
		int32_t line = 0;
		int32_t column = 0;
		stock::text message;

	};

	struct problems {

		stock::list < problem > items;
		int32_t errors = 0;
		int32_t warnings = 0;
		int32_t notes = 0;
		int32_t dropped = 0;

		void add ( problem_level level, const char* file, int32_t line, int32_t column, const char* message );

		void add ( problem_level level, const char* file, int32_t line, int32_t column, const stock::writer& message );

		void join ( const problems& from );

		int32_t count ( ) const;

		bool has ( const char* part ) const;

		void clear ( );

	};

	const char* problem_level_name ( problem_level level );

	void problems_write ( const problems& from, stock::writer& out );

}