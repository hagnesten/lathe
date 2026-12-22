#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

namespace stock {

	struct memory_remains {

		memory_use held [ static_cast < int32_t > ( memory_tag::COUNT ) ];

	};

	void remains_read ( memory_remains& into );

	int64_t remains_blocks ( const memory_remains& from );

	void remains_write ( const memory_remains& from, writer& into );

}