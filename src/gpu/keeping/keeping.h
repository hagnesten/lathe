#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"

#define GPU_KEEPING_MARK 0x5045454b
#define GPU_KEEPING_VERSION 1
#define GPU_KEEPING_FILE "pipelines.kept"

namespace gpu {

	struct keeping_head {

		uint32_t mark = GPU_KEEPING_MARK;
		uint32_t version = GPU_KEEPING_VERSION;
		uint32_t sum = 0;
		int32_t bytes = 0;

	};

	bool keeping_path ( const char* program, stock::text& out );

	bool keeping_read ( const stock::text& path, stock::list < uint8_t >& out );

	bool keeping_write ( device on, const stock::text& path );

}