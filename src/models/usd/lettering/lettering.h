#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "models/usd/layer/layer.h"

#define LETTERING_LISTS 6

namespace models {

	struct lettering {

		const usd_layer* layer = nullptr;
		stock::writer* out = nullptr;
		stock::table < stock::text, stock::list < stock::text > > variants;
		int32_t depth = 0;

	};

	void lettering_line ( lettering& state );

	void lettering_words ( lettering& state, const stock::text& word );

	void lettering_file ( lettering& state, const stock::text& file );

	void lettering_number ( lettering& state, double value, usd_type base );

	void lettering_part ( lettering& state, const usd_value& value, usd_type type, int32_t at );

	void lettering_value ( lettering& state, const usd_value& value );

	void lettering_items ( lettering& state, const char* name, const usd_listing& listing, bool files );

	bool lettering_known ( const stock::text& name );

	void lettering_meta ( lettering& state, const usd_spec& spec );

	void lettering_layers ( lettering& state, const usd_spec& spec );

	void lettering_property ( lettering& state, const stock::text& prim, const stock::text& name );

	void lettering_prim ( lettering& state, const stock::text& path, const stock::text& name );

	void lettering_body ( lettering& state, const stock::text& path );

	void letters_write ( const usd_layer& layer, stock::writer& out );

}