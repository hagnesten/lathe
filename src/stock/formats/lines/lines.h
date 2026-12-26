#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define LINES_REFERENCE_DIGITS 20

namespace stock {

	enum class lines_kind : uint8_t {

		WORD,
		NUMBER,
		TEXT,
		REFERENCE

	};

	struct lines_token {

		lines_kind kind = lines_kind::WORD;
		bool whole = false;
		double number = 0.0;
		int64_t integer = 0;
		uint64_t reference = 0;
		int32_t text_from = 0;
		int32_t text_size = 0;

	};

	struct lines_line {

		int32_t first = 0;
		int32_t count = 0;
		int32_t number = 0;

	};

	struct lines_document {

		list < lines_token > tokens;
		list < lines_line > lines;
		list < char > letters;
		text problem;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct lines_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line = 1;
		int32_t line_start = 0;
		lines_document* into = nullptr;

	};

	struct lines_writer {

		writer out;
		bool started = false;

	};

	bool lines_read ( const char* letters, int32_t size, lines_document& out );

	bool lines_fail ( lines_reader& reader, const char* why );

	bool lines_word_letter ( char letter, bool first );

	bool lines_ends_token ( const lines_reader& reader, int32_t at );

	bool lines_token_read ( lines_reader& reader, lines_token& token );

	bool lines_number_read ( lines_reader& reader, lines_token& token );

	bool lines_plain ( uint8_t letter );

	bool lines_text_read ( lines_reader& reader, lines_token& token );

	int32_t lines_count ( const lines_document& document );

	int32_t lines_tokens ( const lines_document& document, int32_t line );

	const lines_token* lines_token_at ( const lines_document& document, int32_t line, int32_t index );

	const char* lines_letters ( const lines_document& document, const lines_token* token );

	bool lines_word_is ( const lines_document& document, int32_t line, int32_t index, const char* word );

	bool lines_whole ( const lines_document& document, int32_t line, int32_t index, int64_t least, int64_t most, int64_t& out );

	bool lines_real ( const lines_document& document, int32_t line, int32_t index, double least, double most, float& out );

	bool lines_words ( const lines_document& document, int32_t line, int32_t index, text& out );

	bool lines_heads ( const lines_document& document, const char* kind );

	int64_t lines_version ( const lines_document& document );

	void lines_space ( lines_writer& to );

	void lines_word ( lines_writer& to, const char* word );

	void lines_number ( lines_writer& to, double value );

	void lines_number ( lines_writer& to, float value );

	void lines_integer ( lines_writer& to, int64_t value );

	void lines_text ( lines_writer& to, const char* value, int32_t size = -1 );

	void lines_reference ( lines_writer& to, uint64_t id );

	void lines_end ( lines_writer& to );

}