#pragma once

#include "code/compile/back/arm64/arm_encode/arm_encode.h"
#include "code/compile/back/listing/listing.h"
#include "code/compile/front/unit/unit.h"

#define ASSEMBLY_POOL_COUNT 12
#define ASSEMBLY_LANE_COUNT 32
#define ASSEMBLY_WIDE_SIZE 32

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
		int32_t room = -1;
		bool wide = false;
		bool lanes = false;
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

	bool assembly_arm_constraint ( const stock::text& letters, bool constant, int64_t number, assembly_operand& out );

	bool assembly_check ( translation& t, const assembly_parts& parts, assembly_operand& one );

	bool assembly_assign ( os::processor_kind processor, assembly_parts& parts );

	int32_t assembly_pick ( os::processor_kind processor, bool lanes, uint64_t taken );

	void assembly_move_wide ( const assembly_operand& one, bool stores, encode_output& out );

	void assembly_lower ( translation& t, const assembly_parts& parts, const encode_output& made );

}