#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"

#define SIDECARS_ENDING ".asset"
#define SIDECARS_HEADER "lathe asset 1"
#define SIDECARS_BYTES_MOST 65536
#define SIDECARS_TEMPORARY "~lathe-"
#define SIDECARS_TEMPORARY_ENDING ".tmp"
#define SIDECARS_NOTES_MOST 32
#define SIDECARS_NOTE_NAME_MOST 64
#define SIDECARS_NOTE_MOST 512
#define SIDECARS_SUM 64

namespace content {

	struct asset_setting {

		stock::text name;
		stock::text value;

	};

	struct sidecar {

		asset_id id;
		asset_kind kind = asset_kind::NONE;
		stock::list < asset_setting > settings;
		stock::list < asset_setting > notes;
		stock::text apart;
		int64_t apart_size = 0;

	};

	stock::text sidecars_path ( const stock::text& source );

	bool sidecars_sum ( const stock::text& sum );

	bool sidecars_is ( const stock::text& path );

	bool sidecars_unfinished ( const stock::text& name );

	stock::text sidecars_source ( const stock::text& path );

	stock::text sidecars_text ( const sidecar& from );

	bool sidecars_parse ( const char* letters, int32_t size, sidecar& out, stock::text& why );

	bool sidecars_load ( const stock::text& source, sidecar& out, stock::text& why );

	bool sidecars_save ( const stock::text& source, const sidecar& from, stock::text& why, bool flushed = true );

	bool sidecars_start ( const stock::text& source, sidecar& side, stock::text& why );

	const char* sidecars_setting ( const sidecar& from, const char* name, const char* fallback );

	void sidecars_set ( sidecar& into, const char* name, const char* value );

	void sidecars_put ( stock::list < asset_setting >& into, const char* name, const char* value );

	bool sidecars_note_fits ( const stock::text& name, const stock::text& value );

}