#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define FILING_ROWS 14
#define FILING_WIDTH 220.0f
#define FILING_KIND_WIDTH 130.0f
#define FILING_BAR 36.0f

namespace workshop {

	enum class filing_act : int32_t {

		OPEN,
		BESIDE,
		PLACE,
		NEW_CODE,
		NEW_OBJECT,
		NEW_FILE,
		NEW_FOLDER,
		RENAME,
		DUPLICATE,
		AGAIN,
		REMOVE,
		RESTORE,
		SHOW,
		LINK

	};

	struct filing_row {

		filing_act act = filing_act::OPEN;
		const char* words = "";
		const char* keys = "";
		gui::glyph shape = gui::glyph::BLANK;
		bool first = false;

	};

	void views_filing_ask ( shell& made, const stock::text& path, bool folder );

	bool views_filing_over ( const shell& made, int32_t at );

	void views_filing_menu ( shell& made );

	bool views_filing_ready ( const shell& made, filing_act act );

	stock::text views_filing_object ( const shell& made );

	void views_filing_run ( shell& made, filing_act act );

	bool views_filing_shortcut ( shell& made, const char* chord );

	const char* views_filing_label ( filing_act act );

	void views_filing_name ( shell& made );

	void views_filing_done ( shell& made, const stock::text& typed );

}