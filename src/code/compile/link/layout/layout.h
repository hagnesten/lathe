#pragma once

#include "code/compile/link/linker/linker.h"

namespace code {

	enum class layout_reach : uint8_t {

		DONE,
		TOO_FAR,
		OUTSIDE,
		UNKNOWN

	};

	bool layout_run ( link_state& s );
	bool layout_find_start ( link_state& s, const stock::text& name, int64_t& rva );

	void layout_live ( link_state& s );

	int32_t layout_output_of ( const coff_section& one );

	int32_t layout_made_piece ( link_state& s, int32_t made, int32_t output, int32_t priority, int64_t size, int32_t align, bool zero );

	void layout_pieces ( link_state& s );

	void layout_import_sizes ( link_state& s );

	void layout_export_sizes ( link_state& s );

	void layout_place ( link_state& s );

	void layout_fill ( link_state& s );

	bool layout_global_address ( const link_state& s, int32_t global, int64_t& rva, bool& absolute, int32_t depth );

	bool layout_address ( const link_state& s, int32_t input, int32_t symbol, int64_t& rva, bool& absolute, int32_t depth );

	int32_t layout_output_at ( const link_state& s, int64_t rva );

	uint8_t* layout_bytes_at ( link_state& s, int64_t rva, int64_t size );

	bool layout_relocate ( link_state& s );

	void layout_write_imports ( link_state& s );

	void layout_write_exports ( link_state& s );

	void layout_write_config ( link_state& s );

	void layout_sort_exceptions ( link_state& s );

	void layout_base_relocations ( link_state& s );

	int64_t layout_page ( const link_state& s );

	int64_t layout_next ( const link_state& s, int64_t rva, int64_t file_at );

	int32_t layout_import ( const link_state& s, int32_t input, int32_t symbol );

	int64_t layout_align ( int64_t value, int64_t align );

}