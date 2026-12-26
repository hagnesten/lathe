#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#if defined ( _WIN32 )

#define WIN32_OFN_NOCHANGEDIR 0x00000008u
#define WIN32_OFN_ALLOWMULTISELECT 0x00000200u
#define WIN32_OFN_PATHMUSTEXIST 0x00000800u
#define WIN32_OFN_FILEMUSTEXIST 0x00001000u
#define WIN32_OFN_EXPLORER 0x00080000u
#define WIN32_OFN_DONTADDTORECENT 0x02000000u
#define WIN32_DIALOG_LETTERS 65536
#define WIN32_FOLDER_OPTIONS 0x00000068u
#define WIN32_ITEM_FILE_PATH 0x80058000u
#define WIN32_APARTMENT 0x00000002u
#define WIN32_IN_PROCESS 0x00000001u
#define WIN32_MESSAGE_ERROR 0x00000010u
#define WIN32_MESSAGE_IN_FRONT 0x00010000u

namespace os {

	struct win32_shell_name {

		uint32_t first = 0;
		uint16_t second = 0;
		uint16_t third = 0;
		uint8_t rest [ 8 ] = { };

	};

	struct win32_shell_item;

	struct win32_shell_item_calls {

		void* ask = nullptr;
		void* hold = nullptr;
		uint32_t ( __stdcall* release ) ( win32_shell_item* self ) = nullptr;
		void* unused [ 2 ] = { };
		int32_t ( __stdcall* name ) ( win32_shell_item* self, uint32_t form, wchar_t** out ) = nullptr;

	};

	struct win32_shell_item {

		const win32_shell_item_calls* calls = nullptr;

	};

	struct win32_folder_dialog;

	struct win32_folder_dialog_calls {

		void* ask = nullptr;
		void* hold = nullptr;
		uint32_t ( __stdcall* release ) ( win32_folder_dialog* self ) = nullptr;
		int32_t ( __stdcall* show ) ( win32_folder_dialog* self, void* owner ) = nullptr;
		void* unused_types [ 5 ] = { };
		int32_t ( __stdcall* set_options ) ( win32_folder_dialog* self, uint32_t options ) = nullptr;
		void* unused_options [ 2 ] = { };
		int32_t ( __stdcall* set_folder ) ( win32_folder_dialog* self, win32_shell_item* item ) = nullptr;
		void* unused_names [ 4 ] = { };
		int32_t ( __stdcall* set_title ) ( win32_folder_dialog* self, const wchar_t* title ) = nullptr;
		void* unused_labels [ 2 ] = { };
		int32_t ( __stdcall* result ) ( win32_folder_dialog* self, win32_shell_item** out ) = nullptr;

	};

	struct win32_folder_dialog {

		const win32_folder_dialog_calls* calls = nullptr;

	};

	struct win32_shell_calls {

		int32_t ( __stdcall* begin ) ( void* reserved, uint32_t mode ) = nullptr;
		void ( __stdcall* end ) ( ) = nullptr;
		int32_t ( __stdcall* make ) ( const win32_shell_name* type, void* outer, uint32_t where, const win32_shell_name* wanted, void** out ) = nullptr;
		void ( __stdcall* free ) ( void* memory ) = nullptr;
		int32_t ( __stdcall* item ) ( const wchar_t* path, void* context, const win32_shell_name* wanted, void** out ) = nullptr;

	};

	bool dialog_shell ( win32_shell_calls& out );

	win32_folder_dialog* dialog_folder_make ( const win32_shell_calls& shell, const char* title, const stock::text& folder );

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