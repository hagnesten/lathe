#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

namespace os {

	enum class map_mode : int32_t {

		READ,
		WRITE

	};

	struct file_map {

		void* file = nullptr;
		void* mapping = nullptr;
		uint8_t* data = nullptr;
		int64_t size = 0;
		bool writable = false;

		file_map ( ) = default;

		file_map ( const file_map& ) = delete;

		file_map ( file_map&& other );

		~file_map ( );

		file_map& operator = ( const file_map& ) = delete;

		file_map& operator = ( file_map&& other );

		file_error open ( const stock::text& path, map_mode mode, int64_t least = 0 );

		file_error flush ( );

		void close ( );

		bool is_open ( ) const;

	};

}