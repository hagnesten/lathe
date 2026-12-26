#pragma once

#define NEON_ROWS_COUNT 397

namespace code {

	struct neon_row {

		const char* name = nullptr;
		const char* kinds = nullptr;
		const char* shape = nullptr;
		const char* text = nullptr;

	};

	extern const neon_row neon_rows [ NEON_ROWS_COUNT ];

}