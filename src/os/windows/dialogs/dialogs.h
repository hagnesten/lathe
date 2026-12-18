#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_OFN_NOCHANGEDIR 0x00000008u
#define WIN32_OFN_ALLOWMULTISELECT 0x00000200u
#define WIN32_OFN_PATHMUSTEXIST 0x00000800u
#define WIN32_OFN_FILEMUSTEXIST 0x00001000u
#define WIN32_OFN_EXPLORER 0x00080000u
#define WIN32_OFN_DONTADDTORECENT 0x02000000u
#define WIN32_DIALOG_LETTERS 65536

namespace os {

	struct win32_open_file {

		uint32_t size = 0;
		void* owner = nullptr;
		void* instance = nullptr;
		const wchar_t* filter = nullptr;
		wchar_t* custom_filter = nullptr;
		uint32_t custom_most = 0;
		uint32_t filter_index = 0;
		wchar_t* file = nullptr;
		uint32_t file_most = 0;
		wchar_t* file_title = nullptr;
		uint32_t file_title_most = 0;
		const wchar_t* folder = nullptr;
		const wchar_t* title = nullptr;
		uint32_t flags = 0;
		uint16_t file_offset = 0;
		uint16_t file_extension = 0;
		const wchar_t* default_extension = nullptr;
		intptr_t custom_data = 0;
		void* hook = nullptr;
		const wchar_t* template_name = nullptr;
		void* reserved = nullptr;
		uint32_t reserved_word = 0;
		uint32_t flags_more = 0;

	};

}

#endif