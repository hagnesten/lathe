#pragma once

#include "tests/suite/suite.h"
#include "image/fax/fax.h"
#include "image/picture/picture.h"
#include "stock/containers/list/list.h"

#define FAX_TESTS_FORMS 4
#define FAX_TESTS_PAGES 24
#define FAX_TESTS_DAMAGE 4000

namespace tests {

	struct fax_writer {

		stock::list < uint8_t > out;
		int64_t bits = 0;
		bool turned = false;

		void put ( uint32_t code, int32_t length );

		void run ( bool black, int32_t length );

		void end_line ( );

		void alone ( const stock::list < int32_t >& line, int32_t across );

		void from_above ( const stock::list < int32_t >& line, const stock::list < int32_t >& above, int32_t across );

	};

	void fax_page ( uint64_t seed, int32_t across, int32_t rows, stock::list < uint8_t >& out );

	void fax_changes ( const uint8_t* row, int32_t across, stock::list < int32_t >& out );

	void fax_write ( const stock::list < uint8_t >& page, int32_t across, int32_t rows, image::fax_form form, bool turned, stock::list < uint8_t >& out );

	void fax_reads_what_was_written ( check& report );

	void fax_opens_in_a_tiff ( check& report );

	void fax_survives_damage ( check& report );

	void fax_tests ( suite& into );

}