#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/store/store.h"
#include "shade/problems/problems.h"

namespace shade {

	enum class token_kind : int32_t {

		END,
		BROKEN,
		NAME,
		WHOLE,
		REAL,
		TEXT,
		LEFT_PAREN,
		RIGHT_PAREN,
		LEFT_BRACE,
		RIGHT_BRACE,
		LEFT_BRACKET,
		RIGHT_BRACKET,
		SEMICOLON,
		COMMA,
		DOT,
		COLON,
		QUESTION,
		PLUS,
		MINUS,
		STAR,
		SLASH,
		PERCENT,
		AMPERSAND,
		BAR,
		CARET,
		TILDE,
		BANG,
		LESS,
		GREATER,
		LESS_EQUAL,
		GREATER_EQUAL,
		EQUAL_EQUAL,
		BANG_EQUAL,
		AND_AND,
		BAR_BAR,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		PLUS_PLUS,
		MINUS_MINUS,
		ASSIGN,
		PLUS_ASSIGN,
		MINUS_ASSIGN,
		STAR_ASSIGN,
		SLASH_ASSIGN,
		PERCENT_ASSIGN,
		AND_ASSIGN,
		OR_ASSIGN,
		XOR_ASSIGN,
		SHIFT_LEFT_ASSIGN,
		SHIFT_RIGHT_ASSIGN,
		STRUCTURE,
		UNIFORM,
		CONST,
		OPTION,
		IMPORT,
		IF,
		ELSE,
		FOR,
		WHILE,
		DO,
		BREAK,
		CONTINUE,
		RETURN,
		DISCARD,
		TRUE,
		FALSE,
		VERTEX,
		PIXEL,
		COMPUTE,
		OUT,
		INOUT,
		COUNT

	};

	struct token {

		token_kind kind = token_kind::END;
		int32_t at = 0;
		int32_t size = 0;
		uint32_t bits = 0;
		bool whole_unsigned = false;

	};

	struct lexer {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t file = 0;
		problems* report = nullptr;

	};

	void lex ( const char* letters, int32_t size, int32_t file, problems& report, stock::list < token >& into );

	token lex_next ( lexer& from );

	bool lex_space ( lexer& from );

	void lex_number ( lexer& from, token& made );

	void lex_word ( lexer& from, token& made );

	void lex_mark ( lexer& from, token& made );

	const char* token_kind_text ( token_kind of );

}