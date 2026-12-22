#pragma once

#include "code/compile/front/unit/unit.h"

#define THROWN_INFO_SIZE 16
#define THROWN_INFO_DESTROY 4
#define THROWN_INFO_KINDS 12
#define THROWN_KIND_SIZE 28
#define THROWN_KIND_TYPE 4
#define THROWN_KIND_MOVE 8
#define THROWN_KIND_BYTES 20
#define THROWN_KIND_COPY 24
#define THROWN_SIMPLE 1
#define THROWN_REFERENCE_ONLY 2
#define THROWN_VIRTUAL_BASE 4

namespace code {

	struct thrown_kind {

		int32_t type = 0;
		int64_t member = 0;
		int64_t table = -1;
		int64_t entry = 0;

	};

	bool thrown_asked ( const translation& t, int32_t function_index );

	int32_t thrown_info ( translation& t, int32_t type, int32_t place );

	void thrown_kinds ( translation& t, int32_t type, stock::list < thrown_kind >& out );

	void thrown_classes ( translation& t, int32_t type, bool pointer, stock::list < thrown_kind >& out );

	int32_t thrown_describe ( translation& t, const thrown_kind& one, int32_t place );

	int32_t thrown_function ( translation& t, int32_t type, function_made made, int32_t place );

	bool thrown_copyable ( translation& t, int32_t type, int32_t place );

	void thrown_emit ( translation& t, int32_t function_index );

}