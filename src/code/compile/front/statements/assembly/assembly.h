#pragma once

#include "code/compile/back/listing/listing.h"
#include "code/compile/front/unit/unit.h"

#define ASSEMBLY_POOL_COUNT 12

namespace code {

	enum class assembly_kind : uint8_t {

		REGISTER,
		MEMORY,
		VALUE

	};

	struct assembly_operand {

		assembly_kind kind = assembly_kind::REGISTER;
		stock::text name;
		operand value;
		int32_t place = 0;
		int32_t size = 0;
		int32_t reg = -1;
		int32_t same = -1;
		bool stores = false;
		bool loads = false;

	};

	struct assembly_parts {

		stock::text letters;
		stock::list < assembly_operand > operands;
		uint64_t clobbers = 0;
		bool bound = false;

	};

	void assembly_statement ( translation& t );

	bool assembly_naked ( const translation& t );

	bool assembly_text ( translation& t, stock::text& out );

	bool assembly_read ( translation& t, assembly_parts& out );

	bool assembly_clobber ( translation& t, assembly_parts& out );

	bool assembly_read_operand ( translation& t, assembly_parts& out, bool stores );

	bool assembly_constraint ( const stock::text& letters, bool constant, assembly_operand& out );

	bool assembly_check ( translation& t, const assembly_parts& parts, assembly_operand& one );

	bool assembly_assign ( assembly_parts& parts );

	void assembly_lower ( translation& t, const assembly_parts& parts, const encode_output& made );

}