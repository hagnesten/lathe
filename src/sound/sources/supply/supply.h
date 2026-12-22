#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

namespace sound {

	struct supply {

		os::file file;
		void* owner = nullptr;
		os::file_error ( *reads ) ( void* owner, int64_t offset, void* into, int64_t size, int64_t& got ) = nullptr;
		void ( *drops ) ( void* owner ) = nullptr;
		int64_t length = 0;

		supply ( ) = default;

		supply ( const supply& ) = delete;

		supply& operator = ( const supply& ) = delete;

		~supply ( );

		void close ( );

		os::file_error size ( int64_t& out ) const;

		os::file_error read_at ( int64_t offset, void* into, int64_t size, int64_t& got ) const;

	};

}