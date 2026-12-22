#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"
#include "stock/containers/list/list.h"

namespace tests {

	void dds_put_head ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t flags, uint32_t code, uint32_t bits, uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha );

	void dds_put_numbered ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t number );

	void ktx_put ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t number, uint32_t packing, const void* level, int32_t size, int32_t unpacked, const char* orientation );

	void dds_reads_masks_and_letters ( check& report );

	void dds_reads_numbered_formats ( check& report );

	void dds_cuts_blocks_at_the_edge ( check& report );

	void ktx_reads_plain_and_packed_levels ( check& report );

	void ktx_follows_its_direction ( check& report );

	void texture_files_survive_damage ( check& report );

	void texture_files_tests ( suite& into );

}