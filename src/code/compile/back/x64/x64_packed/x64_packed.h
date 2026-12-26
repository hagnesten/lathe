#pragma once

#include "code/compile/back/x64/x64_encode/x64_encode.h"

#define X64_PACKED_FORM_COUNT 493
#define X64_PACKED_ORDER_COUNT 32
#define X64_PACKED_OLD_ORDERS 8
#define X64_PACKED_66 1
#define X64_PACKED_F3 2
#define X64_PACKED_F2 3
#define X64_PACKED_38 0x10
#define X64_PACKED_3A 0x20
#define X64_PACKED_SHORT 0x30
#define X64_PACKED_MAP 0x30
#define X64_PACKED_DOUBLE 0x40
#define X64_PACKED_VEX 0x80
#define X64_PACKED_OLD 0x100
#define X64_PACKED_WIDE 0x200
#define X64_PACKED_LONG 0x400
#define X64_PACKED_SIZED 0x800
#define X64_PACKED_FIXED 0x1000
#define X64_PACKED_NARROW 0x2000

namespace code {

	struct x64_packed_form {

		const char* name = "";
		const char* pattern = "";
		uint16_t flags = 0;
		uint8_t opcode = 0;
		uint8_t field = 0;

	};

	struct x64_packed_word {

		stock::text name;
		uint8_t size = 0;
		int32_t order = -1;
		bool vex = false;

	};

	struct x64_packed_parts {

		const machine_operand* rm = nullptr;
		int32_t reg = -1;
		int32_t other = 0;
		int32_t low = 0;
		int64_t number = 0;
		uint8_t size = 0;
		bool numbered = false;
		bool long_lanes = false;

	};

	extern const x64_packed_form x64_packed_forms [ X64_PACKED_FORM_COUNT ];

	extern const char* const x64_packed_orders [ X64_PACKED_ORDER_COUNT ];

	bool x64_packed_matches ( const x64_packed_form& form, const stock::text& word, x64_packed_word& out );

	bool x64_packed_known ( const stock::text& word );

	bool x64_packed_take ( const x64_packed_form& form, char letter, const machine_operand& given, x64_packed_parts& out );

	bool x64_packed_arrange ( const x64_packed_form& form, const x64_packed_word& word, const stock::list < machine_operand >& given, x64_packed_parts& out );

	bool x64_packed_write ( const x64_packed_form& form, const x64_packed_word& word, const x64_packed_parts& parts, encode_output& out );

	bool x64_packed_encode ( const stock::text& word, const stock::list < machine_operand >& given, encode_output& out );

}