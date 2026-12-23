#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/mtlx/documents/documents.h"
#include "models/mtlx/networks/networks.h"

#define MTLX_STEPS 106

namespace models {

	struct mtlx_call {

		mtlx_weave& weave;
		int32_t frame = 0;
		const mtlx_node& of;
		const stock::text& output;

	};

	typedef mtlx_value ( *mtlx_step ) ( const mtlx_call& at );

	struct mtlx_step_row {

		const char* kind = nullptr;
		mtlx_step run = nullptr;

	};

	extern const mtlx_step_row mtlx_step_rows [ MTLX_STEPS ];

	mtlx_value mtlx_step_value ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const stock::text& output );

	mtlx_value mtlx_in ( const mtlx_call& at, const char* name, float usual = 0.0f );

	mtlx_value mtlx_in ( const mtlx_call& at, const char* name, const mtlx_value& usual );

	mtlx_value mtlx_missing ( const mtlx_call& at );

	bool mtlx_kind_is ( const mtlx_call& at, const char* kind );

}