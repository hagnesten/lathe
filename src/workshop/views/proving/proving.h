#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "workshop/proving/proving.h"
#include "workshop/shell/shell.h"

#define TRIALS_FIELD_INDEX 500
#define TRIALS_ROWS_EACH 600

namespace workshop {

	void views_proving ( shell& made );

	void views_proving_look ( shell& made, const stock::text& root );

	const play::proof* views_proving_proof ( const proving_sheet& sheet, const stock::text& path );

	stock::writer views_proving_line ( const shell& made, const char* action );

	void views_proving_bar ( shell& made, bool editing, stock::text& wanted );

	void views_proving_rows ( shell& made );

	void views_proving_trial ( shell& made, stock::text& wanted );

	void views_proving_step ( shell& made, stock::text& wanted );

	bool views_proving_number ( shell& made, const char* label, float shown, int32_t index, float& value );

}