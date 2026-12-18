#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "shade/program/program.h"
#include "shade/store/store.h"

#define SHADE_PROBLEMS_MOST 64

namespace shade {

	struct type;

	struct spot {

		int32_t file = 0;
		int32_t at = 0;

	};

	struct source {

		slice path;
		const char* letters = nullptr;
		int32_t size = 0;

	};

	enum class piece_kind : int32_t {

		LETTERS,
		NUMBER,
		TYPE

	};

	struct piece {

		piece_kind kind = piece_kind::LETTERS;
		const char* letters = "";
		int32_t size = -1;
		int64_t number = 0;
		const type* of = nullptr;

		piece ( ) = default;

		piece ( const char* from ) : letters ( from ) {

		}

		piece ( slice from ) : letters ( from.letters ), size ( from.size ) {

		}

		piece ( int32_t from ) : kind ( piece_kind::NUMBER ), number ( from ) {

		}

		piece ( uint32_t from ) : kind ( piece_kind::NUMBER ), number ( from ) {

		}

		piece ( int64_t from ) : kind ( piece_kind::NUMBER ), number ( from ) {

		}

		piece ( const type* from ) : kind ( piece_kind::TYPE ), of ( from ) {

		}

	};

	struct problems {

		stock::list < error >* into = nullptr;
		stock::list < spot > spots;
		const stock::list < source >* files = nullptr;
		bool full = false;

	};

	void problem_place ( const source& file, int32_t at, int32_t& line, int32_t& column );

	void problem_add ( problems& to, spot where, const char* format, const piece* parts, int32_t count );

	void problems_sort ( problems& all );

	template < typename... kinds >
	void fail ( problems& to, spot where, const char* format, const kinds&... given ) {

		piece parts [ sizeof... ( kinds ) + 1 ] = { piece ( given )... };

		problem_add ( to, where, format, parts, static_cast < int32_t > ( sizeof... ( kinds ) ) );

	}

}