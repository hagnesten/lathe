#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/coloring/coloring.h"

#define WRITING_UNDO_MOST 4096
#define WRITING_TAB_WIDTH 4
#define WRITING_SIZE_MOST 16777216

namespace workshop {

	struct text_spot {

		int32_t line = 0;
		int32_t column = 0;

	};

	struct text_change {

		text_spot from;
		stock::text removed;
		stock::text added;
		text_spot caret_before;
		text_spot anchor_before;
		text_spot caret_after;
		int32_t group = 0;

	};

	struct text_document {

		stock::text path;
		stock::text name;
		stock::list < stock::text > lines;
		text_spot caret;
		text_spot anchor;
		int32_t want_visual = -1;
		stock::list < text_change > undo;
		stock::list < text_change > redo;
		int32_t saved_depth = 0;
		bool crlf = false;
		float scroll_x = 0.0f;
		float scroll_y = 0.0f;
		int32_t version = 0;
		int32_t group = 1;
		bool typing = false;

	};

	bool writing_load ( text_document& doc, const stock::text& path, stock::text& why );

	bool writing_save ( text_document& doc, stock::text& why );

	void writing_set ( text_document& doc, const char* letters, int32_t size );

	stock::text writing_text ( const text_document& doc );

	bool writing_dirty ( const text_document& doc );

	text_spot writing_clamp ( const text_document& doc, text_spot spot );

	bool writing_before ( text_spot a, text_spot b );

	bool writing_same ( text_spot a, text_spot b );

	bool writing_selected ( const text_document& doc );

	void writing_range ( const text_document& doc, text_spot& from, text_spot& to );

	stock::text writing_between ( const text_document& doc, text_spot from, text_spot to );

	stock::text writing_selection ( const text_document& doc );

	text_spot writing_after ( text_spot from, const stock::text& added );

	void writing_raw_insert ( text_document& doc, text_spot at, const stock::text& added );

	void writing_raw_erase ( text_document& doc, text_spot from, text_spot to );

	void writing_apply ( text_document& doc, text_spot from, text_spot to, const stock::text& added, bool typed );

	void writing_push ( text_document& doc, const text_change& made );

	void writing_insert ( text_document& doc, const stock::text& added, bool typed );

	void writing_erase ( text_document& doc, bool forward, bool word );

	void writing_newline ( text_document& doc );

	int32_t writing_tabs ( const stock::text& line );

	int32_t writing_depth ( const text_document& doc, text_spot at, bool statement, int32_t& opener );

	int32_t writing_statement_head ( const text_document& doc, const stock::list < code_token >& tokens, int32_t last );

	void writing_reindent ( text_document& doc, int32_t row, int32_t tabs );

	void writing_indent ( text_document& doc, bool outdent );

	void writing_comment ( text_document& doc );

	void writing_duplicate ( text_document& doc );

	bool writing_undo ( text_document& doc );

	bool writing_redo ( text_document& doc );

	void writing_move ( text_document& doc, text_spot to, bool extend );

	text_spot writing_step ( const text_document& doc, text_spot from, int32_t way, bool word );

	text_spot writing_vertical ( text_document& doc, int32_t lines );

	int32_t writing_visual ( const stock::text& line, int32_t column );

	int32_t writing_column_at ( const stock::text& line, int32_t visual );

	void writing_word ( const text_document& doc, text_spot at, text_spot& from, text_spot& to );

	bool writing_word_letter ( char letter );

	void writing_select_all ( text_document& doc );

	bool writing_find ( text_document& doc, const stock::text& words, bool forward );

	void writing_end_typing ( text_document& doc );

	int32_t writing_indent_of ( const stock::text& line );

}