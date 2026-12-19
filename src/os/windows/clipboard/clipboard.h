#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_CF_TEXT 1u
#define WIN32_CF_OEMTEXT 7u
#define WIN32_CF_HDROP 15u
#define WIN32_CF_LOCALE 16u
#define WIN32_WM_RENDERFORMAT 0x0305u
#define WIN32_WM_RENDERALLFORMATS 0x0306u
#define WIN32_WM_DESTROYCLIPBOARD 0x0307u
#define WIN32_WM_CLIPBOARDUPDATE 0x031Du
#define WIN32_LOCALE_IDEFAULTANSICODEPAGE 0x00001004u
#define WIN32_LOCALE_RETURN_NUMBER 0x20000000u
#define WIN32_CP_ACP 0u
#define WIN32_CP_UTF8 65001u
#define WIN32_MB_ERR_INVALID_CHARS 0x00000008u
#define WIN32_HWND_MESSAGE ( reinterpret_cast < void* > ( static_cast < intptr_t > ( -3 ) ) )

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall AddClipboardFormatListener ( void* window );

	__declspec ( dllimport ) int32_t __stdcall RemoveClipboardFormatListener ( void* window );

	__declspec ( dllimport ) void* __stdcall GetClipboardOwner ( );

	__declspec ( dllimport ) uint32_t __stdcall GetClipboardSequenceNumber ( );

	__declspec ( dllimport ) void* __stdcall GetOpenClipboardWindow ( );

	__declspec ( dllimport ) int32_t __stdcall CountClipboardFormats ( );

	__declspec ( dllimport ) uint32_t __stdcall EnumClipboardFormats ( uint32_t format );

	__declspec ( dllimport ) uint32_t __stdcall GetWindowThreadProcessId ( void* window, uint32_t* process );

	__declspec ( dllimport ) int32_t __stdcall MultiByteToWideChar ( uint32_t code_page, uint32_t flags, const char* bytes, int32_t size, wchar_t* wide, int32_t room );

	__declspec ( dllimport ) int32_t __stdcall WideCharToMultiByte ( uint32_t code_page, uint32_t flags, const wchar_t* wide, int32_t size, char* bytes, int32_t room, const char* fallback, int32_t* fell_back );

	__declspec ( dllimport ) int32_t __stdcall GetLocaleInfoW ( uint32_t locale, uint32_t kind, wchar_t* data, int32_t room );

	__declspec ( dllimport ) uint32_t __stdcall GetACP ( );

}

#endif