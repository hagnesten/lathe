#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_HKEY_CURRENT_USER 0x80000001u
#define WIN32_REG_SZ 1
#define WIN32_RRF_RT_REG_DWORD 0x00000010u
#define WIN32_WM_NCCALCSIZE 0x0083u
#define WIN32_WM_NCHITTEST 0x0084u
#define WIN32_WM_NCACTIVATE 0x0086u
#define WIN32_WM_SETTINGCHANGE 0x001Au
#define WIN32_WM_SETICON 0x0080u
#define WIN32_WM_NCRBUTTONUP 0x00A5u
#define WIN32_ICON_SMALL 0u
#define WIN32_ICON_BIG 1u
#define WIN32_HTNOWHERE 0
#define WIN32_HTCLIENT_AREA 1
#define WIN32_HTCAPTION 2
#define WIN32_HTLEFT 10
#define WIN32_HTRIGHT 11
#define WIN32_HTTOP 12
#define WIN32_HTTOPLEFT 13
#define WIN32_HTTOPRIGHT 14
#define WIN32_HTBOTTOM 15
#define WIN32_HTBOTTOMLEFT 16
#define WIN32_HTBOTTOMRIGHT 17
#define WIN32_SM_CXSIZEFRAME 32
#define WIN32_SM_CXPADDEDBORDER 92
#define WIN32_DWMWA_USE_IMMERSIVE_DARK_MODE 20u
#define WIN32_DWMWA_WINDOW_CORNER_PREFERENCE 33u
#define WIN32_DWMWA_BORDER_COLOR 34u
#define WIN32_DWMWA_CAPTION_COLOR 35u
#define WIN32_DWMWCP_ROUND 2u
#define WIN32_TPM_RETURNCMD 0x0100u
#define WIN32_TPM_RIGHTBUTTON 0x0002u
#define WIN32_WM_SYSCOMMAND_MESSAGE 0x0112u

namespace os {

	struct win32_margins {

		int32_t left;
		int32_t right;
		int32_t top;
		int32_t bottom;

	};

	struct win32_calc_size {

		int32_t rects [ 3 ] [ 4 ];
		void* position;

	};

}

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall RegGetValueW ( uintptr_t key, const wchar_t* folder, const wchar_t* value, uint32_t flags, uint32_t* kind, void* data, uint32_t* size );

	__declspec ( dllimport ) int32_t __stdcall RegSetKeyValueW ( uintptr_t key, const wchar_t* folder, const wchar_t* value, uint32_t kind, const void* data, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall DwmSetWindowAttribute ( void* window, uint32_t attribute, const void* value, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall DwmExtendFrameIntoClientArea ( void* window, const os::win32_margins* margins );

	__declspec ( dllimport ) int32_t __stdcall GetSystemMetricsForDpi ( int32_t which, uint32_t dpi );

	__declspec ( dllimport ) void* __stdcall GetSystemMenu ( void* window, int32_t revert );

	__declspec ( dllimport ) int32_t __stdcall TrackPopupMenu ( void* menu, uint32_t flags, int32_t x, int32_t y, int32_t reserved, void* window, const void* rectangle );

	__declspec ( dllimport ) int32_t __stdcall DestroyIcon ( void* icon );

}

#endif