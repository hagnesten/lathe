#pragma once

#include "gui/languages/strings/strings.h"
#include "gui/languages/trading/po/po.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/formats/csv/csv.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define SHEETS_KEY "key"
#define SHEETS_FORM "form"

namespace gui {

	void sheets_write ( const stock::list < const language_table* >& tables, const stock::list < stock::text >& keys, stock::writer& out );

	void sheets_line ( const stock::list < const language_table* >& tables, const stock::text& key, int32_t form, bool counted, stock::writer& out );

	bool sheets_read ( const char* letters, int32_t size, stock::list < trade_file >& out, stock::text& why );

	void sheets_keep ( trade_file& to, const stock::text& key, int32_t form, const stock::text& words );

}