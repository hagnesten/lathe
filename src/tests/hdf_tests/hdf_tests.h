#pragma once

#include "tests/suite/suite.h"
#include "models/alembic/archive/archive.h"
#include "models/model/model.h"
#include "stock/formats/hdf/hdf.h"

#define HDF_TESTS_DAMAGED 1500
#define HDF_TESTS_MANY 2000
#define HDF_TESTS_CHUNK 10
#define HDF_TESTS_NODE 512
#define HDF_TESTS_START 512
#define HDF_TESTS_DIRECT 2048
#define HDF_TESTS_WIDTH 4
#define HDF_TESTS_ROWS 8
#define HDF_TESTS_FEW 8
#define HDF_TESTS_NONE 0xFFFFFFFFFFFFFFFFull

namespace tests {

	enum class hdf_style : int32_t {

		OLD,
		NEW,
		DENSE,
		COUNT

	};

	struct hdf_note {

		int32_t kind = 0;
		stock::list < uint8_t > bytes;

	};

	struct hdf_entry {

		stock::text name;
		uint64_t at = 0;

	};

	struct hdf_out {

		stock::list < uint8_t > bytes;
		hdf_style style = hdf_style::OLD;

	};

	struct hdf_pile {

		stock::list < stock::list < uint8_t > > items;
		stock::list < uint64_t > offsets;
		stock::list < int64_t > most;
		stock::list < int64_t > below;
		int32_t next = 0;
		int32_t record = 0;
		bool links = false;

	};

	uint64_t hdf_here ( hdf_out& to );

	void hdf_letters ( stock::list < uint8_t >& to, const char* letters );

	void hdf_type_put ( stock::list < uint8_t >& to, stock::hdf_kind kind, int32_t size );

	void hdf_space_put ( stock::list < uint8_t >& to, int64_t count, bool scalar, bool newer );

	hdf_note hdf_value_note ( const stock::text& name, stock::hdf_kind kind, int32_t size, const void* from, int64_t count, bool scalar, hdf_style style );

	hdf_note hdf_facts_note ( const stock::text& name, const stock::list < uint32_t >& facts, hdf_style style );

	void hdf_link_put ( stock::list < uint8_t >& to, const hdf_entry& link, int64_t order );

	void hdf_notes_put ( stock::list < uint8_t >& to, const stock::list < hdf_note >& notes, int32_t first, int32_t end, bool newer );

	uint64_t hdf_object_put ( hdf_out& to, stock::list < hdf_note >& notes, const stock::list < hdf_entry >& links );

	hdf_note hdf_names_put ( hdf_out& to, const stock::list < hdf_entry >& links );

	hdf_note hdf_pile_put ( hdf_out& to, hdf_pile& pile );

	uint64_t hdf_pile_block ( hdf_out& to, hdf_pile& pile, int64_t size, uint64_t base );

	uint64_t hdf_pile_node ( hdf_out& to, const hdf_pile& pile, int32_t depth, int32_t first, int32_t count );

	uint64_t hdf_data_put ( hdf_out& to, stock::hdf_kind kind, int32_t size, const uint8_t* from, int64_t count );

	hdf_note hdf_chunks_put ( hdf_out& to, int32_t size, const uint8_t* from, int64_t count );

	uint64_t hdf_values_put ( hdf_out& to, models::archive& from, uint64_t group );

	void hdf_sample_put ( hdf_out& to, models::archive& from, const models::archive_property& one, int32_t sample, const stock::text& name, stock::list < hdf_note >& notes, stock::list < hdf_entry >& links );

	uint64_t hdf_object_from ( hdf_out& to, models::archive& from, int32_t object );

	bool hdf_from ( const stock::list < uint8_t >& newer, hdf_out& to );

	void hdf_finish ( hdf_out& to, uint64_t root );

	bool hdf_same ( const models::model& a, const models::model& b );

	void hdf_reads_long_lists ( check& report );

	void hdf_reads_packed_numbers ( check& report );

	void hdf_alembic_is_the_same ( check& report );

	void hdf_alembic_says_why_not ( check& report );

	void hdf_alembic_survives_damage ( check& report );

	void hdf_tests ( suite& into );

}