#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/importing/importing.h"
#include "content/parcels/parcels.h"

#define JOINING_FOLDER ".lathe/brought"
#define JOINING_SUM ".sum"
#define JOINING_BYTES_MOST 67108864ll
#define JOINING_SCENE "lathe scene "
#define JOINING_LINES "lathe "

namespace content {

	struct joint_field {

		stock::text key;
		stock::text line;

	};

	struct joint_part {

		stock::text name;
		stock::list < joint_field > fields;

	};

	struct joint_entity {

		stock::text name;
		stock::text parent;
		stock::list < joint_part > parts;

	};

	struct joint_text {

		stock::list < joint_entity > entities;
		stock::table < stock::text, int32_t > places;
		stock::list < stock::text > loose;

	};

	stock::text joining_place ( const stock::text& root, const stock::text& path );

	bool joining_reads ( const stock::text& path );

	bool joining_scene ( const stock::list < uint8_t >& bytes );

	stock::text joining_sum ( const stock::list < uint8_t >& bytes );

	parcel_state joining_judge ( const import_site& site, const stock::text& path, const stock::list < uint8_t >& mine, const stock::list < uint8_t >& theirs, joined_outcome& out );

	void joining_keep ( const import_site& site, const stock::text& path, const stock::list < uint8_t >& theirs );

	bool joining_plain ( const import_site& site, const stock::list < uint8_t >& from, stock::text& out );

	void joining_split ( const stock::text& from, bool scene, joint_text& out );

	void joining_line ( const stock::text& line, bool scene, joint_text& out );

	const joint_entity* joining_find ( const joint_text& in, const stock::text& name );

	const joint_part* joining_part ( const joint_entity* in, const stock::text& name );

	const joint_field* joining_field ( const joint_part* in, const stock::text& key );

	bool joining_equal ( const joint_part& one, const joint_part& two );

	void joining_leaving ( const joint_text& base, const joint_text& mine, const joint_text& theirs, stock::list < uint8_t >& out );

	int32_t joining_fields ( const joint_part* base, const joint_part& mine, const joint_part& theirs, bool take, stock::list < stock::text >& out );

	int32_t joining_entity ( const joint_entity* base, const joint_entity& mine, const joint_entity& theirs, bool take, stock::list < stock::text >& out );

	void joining_whole ( const joint_entity& from, stock::list < stock::text >& out );

	int32_t joining_texts ( const stock::text& base, const stock::text& mine, const stock::text& theirs, bool take, stock::text& out );

}