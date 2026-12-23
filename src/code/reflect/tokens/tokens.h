#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"

#define TOKENS_LINE_START 0x01
#define TOKENS_SPACE_BEFORE 0x02
#define TOKENS_FLOATING 0x04
#define TOKENS_BROKEN 0x08
#define TOKENS_RAW 0x10
#define TOKENS_MOST_PROBLEMS 50
#define TOKENS_RAW_DELIMITER_MOST 16

namespace code {

	enum class token_kind : uint8_t {

		END,
		NAME,
		NUMBER,
		CHARACTER,
		STRING,
		MARK,
		OTHER

	};

	struct token {

		int32_t at = 0;
		int32_t size = 0;
		int32_t line = 0;
		int32_t column = 0;
		uint32_t mark = 0;
		token_kind kind = token_kind::END;
		uint8_t flags = 0;

	};

	struct number_form {

		bool floating = false;
		bool valid = false;
		bool overflow = false;
		bool is_unsigned = false;
		bool named = false;
		int32_t base = 10;
		int32_t suffix_at = 0;
		uint64_t value = 0;
		const char* why = "";

	};

	struct lexer {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line = 1;
		int32_t line_start = 0;
		const int32_t* splices = nullptr;
		int32_t splice_count = 0;
		int32_t splice_next = 0;
		bool quiet = false;
		bool loose = false;
		bool begun = false;
		uint8_t pending = 0;
		int32_t reported = 0;
		const char* file = "";
		problems* report = nullptr;

	};

	constexpr uint32_t mark_of ( const char* letters ) {

		uint32_t packed = 0;

		for ( int32_t i = 0; i < 4 && letters [ i ]; i++ )
			packed |= static_cast < uint32_t > ( static_cast < uint8_t > ( letters [ i ] ) ) << ( i * 8 );

		return packed;

	}

	bool name_first ( char letter );

	bool name_letter ( char letter );

	bool digit_letter ( char letter );

	int32_t digit_value ( char letter );

	void lex_start ( lexer& state, const char* letters, int32_t size, const char* file, problems* report );

	void lex_problem ( lexer& state, int32_t line, int32_t column, const char* message );

	void lex_sync ( lexer& state );

	uint8_t lex_space ( lexer& state );

	bool lex ( lexer& state, token& out );

	void lex_name ( lexer& state );

	bool lex_literal_prefix ( lexer& state, token& out, int32_t name_end );

	void lex_number ( lexer& state, token& out );

	void lex_quoted ( lexer& state, token& out );

	bool lex_raw ( lexer& state, token& out );

	void lex_suffix ( lexer& state );

	bool lex_mark ( lexer& state, token& out );

	bool number_read ( const char* letters, int32_t size, number_form& form );

	int32_t number_suffix_width ( const char* digits, int32_t size );

	bool suffix_is_named ( const char* suffix, int32_t size );

	bool number_suffix_valid ( const char* suffix, int32_t size, bool floating );

	bool character_value ( const char* letters, int32_t size, int64_t& value );

	bool escape_digits ( const char* letters, int32_t size, int32_t& at, uint32_t base, uint32_t& value );

	bool escape_read ( const char* letters, int32_t size, int32_t& at, uint32_t& value );

	bool string_value ( const char* letters, int32_t size, stock::text& out );

	bool token_is ( const char* letters, const token& one, const char* name );

	bool token_mark ( const token& one, const char* mark );

	stock::text token_text ( const char* letters, const token& one );

	const char* token_kind_name ( token_kind kind );

}