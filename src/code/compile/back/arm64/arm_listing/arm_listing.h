#pragma once

#include "code/compile/back/arm64/arm_words/arm_words.h"
#include "code/compile/back/listing/listing.h"

#define ARM_LISTING_SKIPPED_COUNT 14

namespace code {

	struct arm_listing_label {

		stock::text name;
		int32_t offset = 0;

	};

	struct arm_listing_aim {

		stock::text name;
		int32_t offset = 0;
		int64_t addend = 0;
		uint8_t kind = 0;

	};

	struct arm_listing_state {

		ir_module* module = nullptr;
		const char* at = nullptr;
		const char* end = nullptr;
		encode_output* out = nullptr;
		stock::list < arm_listing_label > labels;
		stock::list < arm_listing_aim > aims;

	};

	extern const char* const arm_listing_skipped [ ARM_LISTING_SKIPPED_COUNT ];

	bool arm_listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why );

	int32_t arm_listing_register ( const stock::text& name, uint8_t& width );

	void arm_listing_write_operand ( const machine_operand& given, char modifier, stock::writer& out );

	bool arm_listing_fill ( const stock::text& letters, const stock::list < listing_binding >& bindings, stock::writer& out );

	bool arm_listing_is_name ( char one );

	void arm_listing_spaces ( arm_listing_state& s );

	bool arm_listing_take ( arm_listing_state& s, char one );

	stock::text arm_listing_word ( arm_listing_state& s );

	bool arm_listing_number ( arm_listing_state& s, arm_words_operand& out );

	bool arm_listing_name ( arm_listing_state& s, arm_words_operand& out );

	bool arm_listing_lanes ( const stock::text& word, arm_words_operand& out );

	bool arm_listing_memory ( arm_listing_state& s, arm_words_operand& out );

	bool arm_listing_block ( arm_listing_state& s, arm_words_operand& out );

	bool arm_listing_operand ( arm_listing_state& s, arm_words_operand& out );

	bool arm_listing_after ( arm_listing_state& s, arm_words_operand& at );

	bool arm_listing_data ( arm_listing_state& s, const stock::text& word, bool& known );

	bool arm_listing_statement ( arm_listing_state& s );

	int32_t arm_listing_find ( const arm_listing_state& s, const stock::text& name, int32_t from );

	bool arm_listing_aims ( arm_listing_state& s, stock::writer& why );

}