#pragma once

#include "gui/languages/strings/strings.h"
#include "gui/languages/trading/po/po.h"
#include "stock/essentials/integers/integers.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace gui {

	void xliff_write ( const language_table& from, const language_table& to, stock::writer& out );

	void xliff_unit ( stock::xml_writer& to, const stock::text& id, const stock::text& source, const stock::text& said );

	bool xliff_read ( const char* letters, int32_t size, trade_file& out, stock::text& why );

	void xliff_walk ( const stock::xml_document& document, int32_t node, trade_file& out );

	void xliff_keep ( const stock::xml_document& document, int32_t node, trade_file& out );

	int32_t xliff_part ( const stock::xml_document& document, int32_t node, const char* name );

	stock::text xliff_id ( const stock::text& key, int32_t form );

	int32_t xliff_form ( const stock::text& id, stock::text& key );

}