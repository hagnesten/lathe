#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_WM_DESTROY 0x0002u
#define WIN32_WM_MOVE 0x0003u
#define WIN32_WM_SIZE 0x0005u
#define WIN32_WM_SETFOCUS 0x0007u
#define WIN32_WM_KILLFOCUS 0x0008u
#define WIN32_WM_PAINT 0x000Fu
#define WIN32_WM_CLOSE 0x0010u
#define WIN32_WM_ERASEBKGND 0x0014u
#define WIN32_WM_CANCELMODE 0x001Fu
#define WIN32_WM_SETCURSOR 0x0020u
#define WIN32_WM_DISPLAYCHANGE 0x007Eu
#define WIN32_WM_GETMINMAXINFO 0x0024u
#define WIN32_WM_NCCREATE 0x0081u
#define WIN32_WM_NCDESTROY 0x0082u
#define WIN32_WM_INPUT 0x00FFu
#define WIN32_WM_KEYDOWN 0x0100u
#define WIN32_WM_KEYUP 0x0101u
#define WIN32_WM_CHAR 0x0102u
#define WIN32_WM_DEADCHAR 0x0103u
#define WIN32_WM_SYSKEYDOWN 0x0104u
#define WIN32_WM_SYSKEYUP 0x0105u
#define WIN32_WM_SYSCHAR 0x0106u
#define WIN32_WM_SYSDEADCHAR 0x0107u
#define WIN32_WM_UNICHAR 0x0109u
#define WIN32_WM_IME_STARTCOMPOSITION 0x010Du
#define WIN32_WM_IME_ENDCOMPOSITION 0x010Eu
#define WIN32_WM_IME_COMPOSITION 0x010Fu
#define WIN32_WM_SYSCOMMAND 0x0112u
#define WIN32_WM_TIMER 0x0113u
#define WIN32_WM_MOUSEMOVE 0x0200u
#define WIN32_WM_LBUTTONDOWN 0x0201u
#define WIN32_WM_LBUTTONUP 0x0202u
#define WIN32_WM_RBUTTONDOWN 0x0204u
#define WIN32_WM_RBUTTONUP 0x0205u
#define WIN32_WM_MBUTTONDOWN 0x0207u
#define WIN32_WM_MBUTTONUP 0x0208u
#define WIN32_WM_MOUSEWHEEL 0x020Au
#define WIN32_WM_XBUTTONDOWN 0x020Bu
#define WIN32_WM_XBUTTONUP 0x020Cu
#define WIN32_WM_MOUSEHWHEEL 0x020Eu
#define WIN32_WM_ENTERMENULOOP 0x0211u
#define WIN32_WM_EXITMENULOOP 0x0212u
#define WIN32_WM_ENTERSIZEMOVE 0x0231u
#define WIN32_WM_EXITSIZEMOVE 0x0232u
#define WIN32_WM_DROPFILES 0x0233u
#define WIN32_WM_IME_SETCONTEXT 0x0281u
#define WIN32_WM_IME_CHAR 0x0286u
#define WIN32_WM_MOUSELEAVE 0x02A3u
#define WIN32_WM_DPICHANGED 0x02E0u
#define WIN32_WM_GETDPISCALEDSIZE 0x02E4u
#define WIN32_WS_POPUP 0x80000000u
#define WIN32_WS_MINIMIZE 0x20000000u
#define WIN32_WS_VISIBLE 0x10000000u
#define WIN32_WS_MAXIMIZE 0x01000000u
#define WIN32_WS_CAPTION 0x00C00000u
#define WIN32_WS_SYSMENU 0x00080000u
#define WIN32_WS_THICKFRAME 0x00040000u
#define WIN32_WS_MINIMIZEBOX 0x00020000u
#define WIN32_WS_MAXIMIZEBOX 0x00010000u
#define WIN32_WS_EX_NOACTIVATE 0x08000000u
#define WIN32_CS_OWNDC 0x0020u
#define WIN32_CW_USEDEFAULT ( -2147483647 - 1 )
#define WIN32_SW_HIDE 0
#define WIN32_SW_SHOWMINIMIZED 2
#define WIN32_SW_MAXIMIZE 3
#define WIN32_SW_SHOWNOACTIVATE 4
#define WIN32_SW_SHOW 5
#define WIN32_SW_MINIMIZE 6
#define WIN32_SW_SHOWMINNOACTIVE 7
#define WIN32_SW_RESTORE 9
#define WIN32_SWP_NOSIZE 0x0001u
#define WIN32_SWP_NOMOVE 0x0002u
#define WIN32_SWP_NOZORDER 0x0004u
#define WIN32_SWP_NOACTIVATE 0x0010u
#define WIN32_SWP_FRAMECHANGED 0x0020u
#define WIN32_SWP_SHOWWINDOW 0x0040u
#define WIN32_SWP_HIDEWINDOW 0x0080u
#define WIN32_SWP_NOOWNERZORDER 0x0200u
#define WIN32_HWND_TOP ( reinterpret_cast < void* > ( static_cast < intptr_t > ( 0 ) ) )
#define WIN32_HWND_BOTTOM ( reinterpret_cast < void* > ( static_cast < intptr_t > ( 1 ) ) )
#define WIN32_SW_SHOWNA 8
#define WIN32_SW_SHOWMAXIMIZED 3
#define WIN32_WS_EX_TOOLWINDOW 0x00000080u
#define WIN32_WS_EX_APPWINDOW 0x00040000u
#define WIN32_CS_HREDRAW 0x0002u
#define WIN32_CS_VREDRAW 0x0001u
#define WIN32_TEB_FIBER 0x20u
#define WIN32_GWL_STYLE ( -16 )
#define WIN32_GWL_EXSTYLE ( -20 )
#define WIN32_GWLP_USERDATA ( -21 )
#define WIN32_PM_NOREMOVE 0u
#define WIN32_PM_REMOVE 1u
#define WIN32_QS_ALLINPUT 0x04FFu
#define WIN32_MWMO_INPUTAVAILABLE 0x0004u
#define WIN32_SIZE_RESTORED 0u
#define WIN32_SIZE_MINIMIZED 1u
#define WIN32_SIZE_MAXIMIZED 2u
#define WIN32_HTCLIENT 1u
#define WIN32_SC_KEYMENU 0xF100u
#define WIN32_MONITOR_PRIMARY 1u
#define WIN32_MONITOR_NEAREST 2u
#define WIN32_MONITOR_INFO_PRIMARY 1u
#define WIN32_ENUM_CURRENT_SETTINGS 0xFFFFFFFFu
#define WIN32_QDC_ONLY_ACTIVE_PATHS 2u
#define WIN32_DISPLAY_SOURCE_NAME 1u
#define WIN32_DPI_PER_MONITOR_V2 ( reinterpret_cast < void* > ( static_cast < intptr_t > ( -4 ) ) )
#define WIN32_DPI_PROCESS_PER_MONITOR 2
#define WIN32_DPI_EFFECTIVE 0
#define WIN32_DWM_FRAME_BOUNDS 9u
#define WIN32_SRCCOPY 0x00CC0020u
#define WIN32_BLACKNESS 0x00000042u
#define WIN32_COLORONCOLOR 3
#define WIN32_BI_RGB 0u
#define WIN32_BI_BITFIELDS 3u
#define WIN32_IDC_ARROW 32512u
#define WIN32_IDC_IBEAM 32513u
#define WIN32_IDC_WAIT 32514u
#define WIN32_IDC_CROSS 32515u
#define WIN32_IDC_SIZENWSE 32642u
#define WIN32_IDC_SIZENESW 32643u
#define WIN32_IDC_SIZEWE 32644u
#define WIN32_IDC_SIZENS 32645u
#define WIN32_IDC_SIZEALL 32646u
#define WIN32_IDC_NO 32648u
#define WIN32_IDC_HAND 32649u
#define WIN32_IDC_APPSTARTING 32650u
#define WIN32_TME_LEAVE 2u
#define WIN32_RIDEV_REMOVE 1u
#define WIN32_RID_INPUT 0x10000003u
#define WIN32_RIM_MOUSE 0u
#define WIN32_RIM_KEYBOARD 1u
#define WIN32_RAW_KEY_UP 1u
#define WIN32_RAW_KEY_E0 2u
#define WIN32_RAW_LEFT 0x0001u
#define WIN32_RAW_RIGHT 0x0004u
#define WIN32_RAW_MIDDLE 0x0010u
#define WIN32_RAW_BACK 0x0040u
#define WIN32_RAW_FORWARD 0x0100u
#define WIN32_SM_SWAPBUTTON 23
#define WIN32_MOUSE_MOVE_ABSOLUTE 1u
#define WIN32_MOUSE_VIRTUAL_DESKTOP 2u
#define WIN32_WHEEL_DELTA 120
#define WIN32_SM_XVIRTUALSCREEN 76
#define WIN32_SM_YVIRTUALSCREEN 77
#define WIN32_SM_CXVIRTUALSCREEN 78
#define WIN32_SM_CYVIRTUALSCREEN 79
#define WIN32_SM_CXSCREEN 0
#define WIN32_SM_CYSCREEN 1
#define WIN32_CF_UNICODETEXT 13u
#define WIN32_GMEM_MOVEABLE 0x0002u
#define WIN32_GMEM_ZEROINIT 0x0040u
#define WIN32_GCS_COMPSTR 0x0008u
#define WIN32_GCS_CURSORPOS 0x0080u
#define WIN32_GCS_RESULTSTR 0x0800u
#define WIN32_ISC_SHOW_COMPOSITION 0x80000000u
#define WIN32_CFS_FORCE_POSITION 0x0020u
#define WIN32_CFS_EXCLUDE 0x0080u
#define WIN32_IACE_DEFAULT 0x0010u
#define WIN32_VK_SHIFT 0x10u
#define WIN32_VK_CONTROL 0x11u
#define WIN32_VK_MENU 0x12u
#define WIN32_VK_CAPITAL 0x14u
#define WIN32_VK_NUMLOCK 0x90u
#define WIN32_VK_LSHIFT 0xA0u
#define WIN32_VK_RSHIFT 0xA1u
#define WIN32_VK_ESCAPE 0x1Bu
#define WIN32_WS_EX_ACCEPTFILES 0x00000010u
#define WIN32_VK_RMENU 0xA5u
#define WIN32_VK_PROCESSKEY 0xE5u
#define WIN32_MAPVK_VK_TO_CHAR 2u
#define WIN32_MAPVK_VSC_TO_VK_EX 3u
#define WIN32_MAPVK_VK_TO_VSC_EX 4u
#define WIN32_UNICODE_NOCHAR 0xFFFFu
#define WIN32_FIBER_FLOAT_SWITCH 1u

namespace os {

	struct win32_point {

		int32_t x;
		int32_t y;

	};

	struct win32_rect {

		int32_t left;
		int32_t top;
		int32_t right;
		int32_t bottom;

	};

	struct win32_size {

		int32_t width;
		int32_t height;

	};

	struct win32_message {

		void* window;
		uint32_t message;
		uintptr_t wparam;
		intptr_t lparam;
		uint32_t time;
		win32_point point;
		uint32_t extra;

	};

	typedef intptr_t ( __stdcall *win32_window_entry ) ( void* window, uint32_t message, uintptr_t wparam, intptr_t lparam );

	typedef void ( __stdcall *win32_fiber_entry ) ( void* given );

	typedef void ( __stdcall *win32_timer_entry ) ( void* window, uint32_t message, uintptr_t id, uint32_t time );

	typedef int32_t ( __stdcall *win32_monitor_entry ) ( void* monitor, void* context, void* area, intptr_t given );

	struct win32_window_class {

		uint32_t size;
		uint32_t style;
		win32_window_entry procedure;
		int32_t class_extra;
		int32_t window_extra;
		void* instance;
		void* icon;
		void* cursor;
		void* background;
		const wchar_t* menu_name;
		const wchar_t* class_name;
		void* small_icon;

	};

	struct win32_create {

		void* given;
		void* instance;
		void* menu;
		void* parent;
		int32_t height;
		int32_t width;
		int32_t y;
		int32_t x;
		int32_t style;
		const wchar_t* name;
		const wchar_t* class_name;
		uint32_t extended_style;

	};

	struct win32_monitor_info {

		uint32_t size;
		win32_rect area;
		win32_rect work;
		uint32_t flags;
		wchar_t device [ 32 ];

	};

	struct win32_device_mode {

		wchar_t device [ 32 ];
		uint16_t spec_version;
		uint16_t driver_version;
		uint16_t size;
		uint16_t driver_extra;
		uint32_t fields;
		int32_t position_x;
		int32_t position_y;
		uint32_t orientation;
		uint32_t fixed_output;
		int16_t color;
		int16_t duplex;
		int16_t y_resolution;
		int16_t true_type;
		int16_t collate;
		wchar_t form [ 32 ];
		uint16_t log_pixels;
		uint32_t bits_per_pixel;
		uint32_t width;
		uint32_t height;
		uint32_t display_flags;
		uint32_t frequency;
		uint32_t color_method;
		uint32_t color_intent;
		uint32_t media_type;
		uint32_t dither_type;
		uint32_t reserved_one;
		uint32_t reserved_two;
		uint32_t panning_width;
		uint32_t panning_height;

	};

	struct win32_display_path {

		uint32_t source_adapter_low;
		int32_t source_adapter_high;
		uint32_t source_id;
		uint32_t source_mode;
		uint32_t source_status;
		uint32_t target_adapter_low;
		int32_t target_adapter_high;
		uint32_t target_id;
		uint32_t target_mode;
		uint32_t technology;
		uint32_t rotation;
		uint32_t scaling;
		uint32_t refresh_numerator;
		uint32_t refresh_denominator;
		uint32_t scan_order;
		int32_t target_available;
		uint32_t target_status;
		uint32_t flags;

	};

	struct win32_display_mode {

		uint64_t parts [ 8 ];

	};

	struct win32_display_source {

		uint32_t type;
		uint32_t size;
		uint32_t adapter_low;
		int32_t adapter_high;
		uint32_t id;
		wchar_t device [ 32 ];

	};

	struct win32_track_mouse {

		uint32_t size;
		uint32_t flags;
		void* window;
		uint32_t hover_time;

	};

	struct win32_raw_device {

		uint16_t usage_page;
		uint16_t usage;
		uint32_t flags;
		void* target;

	};

	struct win32_raw_header {

		uint32_t type;
		uint32_t size;
		void* device;
		uintptr_t wparam;

	};

	struct win32_raw_mouse {

		uint16_t flags;
		uint16_t reserved;
		uint16_t button_flags;
		uint16_t button_data;
		uint32_t raw_buttons;
		int32_t last_x;
		int32_t last_y;
		uint32_t extra;

	};

	struct win32_raw_keyboard {

		uint16_t code;
		uint16_t flags;
		uint16_t reserved;
		uint16_t key;
		uint32_t message;
		uint32_t extra;

	};

	struct win32_raw_input {

		win32_raw_header header;

		union {

			win32_raw_mouse mouse;
			win32_raw_keyboard keyboard;

		};

		uint8_t rest [ 16 ];

	};

	struct win32_icon_info {

		int32_t icon;
		uint32_t hot_x;
		uint32_t hot_y;
		void* mask;
		void* color;

	};

	struct win32_bitmap {

		int32_t type;
		int32_t width;
		int32_t height;
		int32_t width_bytes;
		uint16_t planes;
		uint16_t bits_per_pixel;
		void* bits;

	};

	struct win32_bitmap_header {

		uint32_t size;
		int32_t width;
		int32_t height;
		uint16_t planes;
		uint16_t bits_per_pixel;
		uint32_t compression;
		uint32_t image_size;
		int32_t x_per_meter;
		int32_t y_per_meter;
		uint32_t colors_used;
		uint32_t colors_important;
		uint32_t red_mask;
		uint32_t green_mask;
		uint32_t blue_mask;
		uint32_t alpha_mask;
		uint32_t color_space;
		int32_t endpoints [ 9 ];
		uint32_t gamma_red;
		uint32_t gamma_green;
		uint32_t gamma_blue;
		uint32_t intent;
		uint32_t profile_data;
		uint32_t profile_size;
		uint32_t reserved;

	};

	struct win32_drop_files {

		uint32_t files_offset;
		win32_point point;
		int32_t non_client;
		int32_t wide;

	};

	struct win32_candidate_form {

		uint32_t index;
		uint32_t style;
		win32_point current;
		win32_rect area;

	};

	struct win32_composition_form {

		uint32_t style;
		win32_point current;
		win32_rect area;

	};

}

extern "C" {

	__declspec ( dllimport ) void* __stdcall GetModuleHandleW ( const wchar_t* name );

	__declspec ( dllimport ) void* __stdcall ConvertThreadToFiber ( void* given );

	__declspec ( dllimport ) void* __stdcall CreateFiberEx ( size_t commit, size_t reserve, uint32_t flags, os::win32_fiber_entry entry, void* given );

	__declspec ( dllimport ) void __stdcall SwitchToFiber ( void* fiber );

	__declspec ( dllimport ) int32_t __stdcall IsThreadAFiber ( );

	__declspec ( dllimport ) void __stdcall DeleteFiber ( void* fiber );

	__declspec ( dllimport ) int32_t __stdcall ConvertFiberToThread ( );

	unsigned __int64 __readgsqword ( unsigned long offset );

	__declspec ( dllimport ) int32_t __stdcall ReleaseDC ( void* window, void* context );

	__declspec ( dllimport ) int32_t __stdcall IsZoomed ( void* window );

	__declspec ( dllimport ) int32_t __stdcall UnregisterClassW ( const wchar_t* class_name, void* instance );

	__declspec ( dllimport ) void* __stdcall GetFocus ( );

	__declspec ( dllimport ) void* __stdcall GetActiveWindow ( );

	__declspec ( dllimport ) void* __stdcall GlobalAlloc ( uint32_t flags, size_t size );

	__declspec ( dllimport ) void* __stdcall GlobalLock ( void* block );

	__declspec ( dllimport ) int32_t __stdcall GlobalUnlock ( void* block );

	__declspec ( dllimport ) void* __stdcall GlobalFree ( void* block );

	__declspec ( dllimport ) size_t __stdcall GlobalSize ( void* block );

	__declspec ( dllimport ) uint16_t __stdcall RegisterClassExW ( const os::win32_window_class* made );

	__declspec ( dllimport ) void* __stdcall CreateWindowExW ( uint32_t extended_style, const wchar_t* class_name, const wchar_t* title, uint32_t style, int32_t x, int32_t y, int32_t width, int32_t height, void* parent, void* menu, void* instance, void* given );

	__declspec ( dllimport ) int32_t __stdcall DestroyWindow ( void* window );

	__declspec ( dllimport ) intptr_t __stdcall DefWindowProcW ( void* window, uint32_t message, uintptr_t wparam, intptr_t lparam );

	__declspec ( dllimport ) int32_t __stdcall ShowWindow ( void* window, int32_t command );

	__declspec ( dllimport ) int32_t __stdcall SetWindowPos ( void* window, void* after, int32_t x, int32_t y, int32_t width, int32_t height, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall GetWindowRect ( void* window, os::win32_rect* area );

	__declspec ( dllimport ) int32_t __stdcall GetClientRect ( void* window, os::win32_rect* area );

	__declspec ( dllimport ) int32_t __stdcall ClientToScreen ( void* window, os::win32_point* point );

	__declspec ( dllimport ) int32_t __stdcall ScreenToClient ( void* window, os::win32_point* point );

	__declspec ( dllimport ) int32_t __stdcall SetWindowTextW ( void* window, const wchar_t* title );

	__declspec ( dllimport ) int32_t __stdcall GetWindowTextW ( void* window, wchar_t* title, int32_t room );

	__declspec ( dllimport ) int32_t __stdcall GetWindowTextLengthW ( void* window );

	__declspec ( dllimport ) int32_t __stdcall GetMessageW ( os::win32_message* got, void* window, uint32_t first, uint32_t last );

	__declspec ( dllimport ) uint32_t __stdcall MsgWaitForMultipleObjectsEx ( uint32_t count, void* const* handles, uint32_t milliseconds, uint32_t wake, uint32_t flags );
	__declspec ( dllimport ) int32_t __stdcall PeekMessageW ( os::win32_message* got, void* window, uint32_t first, uint32_t last, uint32_t remove );

	__declspec ( dllimport ) int32_t __stdcall TranslateMessage ( const os::win32_message* got );

	__declspec ( dllimport ) intptr_t __stdcall DispatchMessageW ( const os::win32_message* got );

	__declspec ( dllimport ) int32_t __stdcall PostMessageW ( void* window, uint32_t message, uintptr_t wparam, intptr_t lparam );

	__declspec ( dllimport ) intptr_t __stdcall SendMessageW ( void* window, uint32_t message, uintptr_t wparam, intptr_t lparam );

	__declspec ( dllimport ) int32_t __stdcall WaitMessage ( );

	__declspec ( dllimport ) int32_t __stdcall GetMessageTime ( );

	__declspec ( dllimport ) intptr_t __stdcall SetWindowLongPtrW ( void* window, int32_t index, intptr_t value );

	__declspec ( dllimport ) intptr_t __stdcall GetWindowLongPtrW ( void* window, int32_t index );

	__declspec ( dllimport ) int32_t __stdcall IsWindowVisible ( void* window );

	__declspec ( dllimport ) int32_t __stdcall IsIconic ( void* window );

	__declspec ( dllimport ) void* __stdcall GetForegroundWindow ( );

	__declspec ( dllimport ) uint32_t __stdcall GetDpiForWindow ( void* window );

	__declspec ( dllimport ) int32_t __stdcall AdjustWindowRectExForDpi ( os::win32_rect* area, uint32_t style, int32_t menu, uint32_t extended_style, uint32_t dpi );

	__declspec ( dllimport ) int32_t __stdcall SetProcessDpiAwarenessContext ( void* context );

	__declspec ( dllimport ) void* __stdcall MonitorFromWindow ( void* window, uint32_t flags );

	__declspec ( dllimport ) void* __stdcall MonitorFromPoint ( os::win32_point point, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall GetMonitorInfoW ( void* monitor, os::win32_monitor_info* info );

	__declspec ( dllimport ) int32_t __stdcall EnumDisplayMonitors ( void* context, const os::win32_rect* clip, os::win32_monitor_entry visit, intptr_t given );

	__declspec ( dllimport ) int32_t __stdcall EnumDisplaySettingsW ( const wchar_t* device, uint32_t mode, os::win32_device_mode* out );

	__declspec ( dllimport ) int32_t __stdcall GetDisplayConfigBufferSizes ( uint32_t flags, uint32_t* paths, uint32_t* modes );

	__declspec ( dllimport ) int32_t __stdcall QueryDisplayConfig ( uint32_t flags, uint32_t* path_count, os::win32_display_path* paths, uint32_t* mode_count, os::win32_display_mode* modes, void* topology );

	__declspec ( dllimport ) int32_t __stdcall DisplayConfigGetDeviceInfo ( void* request );

	__declspec ( dllimport ) int32_t __stdcall GetSystemMetrics ( int32_t which );

	__declspec ( dllimport ) void* __stdcall GetDC ( void* window );

	__declspec ( dllimport ) int32_t __stdcall ValidateRect ( void* window, const os::win32_rect* area );

	__declspec ( dllimport ) int32_t __stdcall InvalidateRect ( void* window, const os::win32_rect* area, int32_t erase );

	__declspec ( dllimport ) uintptr_t __stdcall SetTimer ( void* window, uintptr_t id, uint32_t milliseconds, os::win32_timer_entry entry );

	__declspec ( dllimport ) int32_t __stdcall KillTimer ( void* window, uintptr_t id );

	__declspec ( dllimport ) void* __stdcall LoadCursorW ( void* instance, const wchar_t* name );

	__declspec ( dllimport ) void* __stdcall SetCursor ( void* cursor );

	__declspec ( dllimport ) int32_t __stdcall GetCursorPos ( os::win32_point* point );

	__declspec ( dllimport ) int32_t __stdcall SetCursorPos ( int32_t x, int32_t y );

	__declspec ( dllimport ) int32_t __stdcall ClipCursor ( const os::win32_rect* area );

	__declspec ( dllimport ) void* __stdcall WindowFromPoint ( os::win32_point point );

	__declspec ( dllimport ) void* __stdcall SetCapture ( void* window );

	__declspec ( dllimport ) int32_t __stdcall ReleaseCapture ( );

	__declspec ( dllimport ) void* __stdcall GetCapture ( );

	__declspec ( dllimport ) int32_t __stdcall TrackMouseEvent ( os::win32_track_mouse* track );

	__declspec ( dllimport ) int32_t __stdcall RegisterRawInputDevices ( const os::win32_raw_device* devices, uint32_t count, uint32_t size );

	__declspec ( dllimport ) uint32_t __stdcall GetRawInputData ( void* input, uint32_t command, void* data, uint32_t* size, uint32_t header_size );

	__declspec ( dllimport ) void* __stdcall CreateIconIndirect ( os::win32_icon_info* info );

	__declspec ( dllimport ) int32_t __stdcall DestroyCursor ( void* cursor );

	__declspec ( dllimport ) int32_t __stdcall GetIconInfo ( void* icon, os::win32_icon_info* info );

	__declspec ( dllimport ) int32_t __stdcall OpenClipboard ( void* owner );

	__declspec ( dllimport ) int32_t __stdcall CloseClipboard ( );

	__declspec ( dllimport ) int32_t __stdcall EmptyClipboard ( );

	__declspec ( dllimport ) void* __stdcall SetClipboardData ( uint32_t format, void* data );

	__declspec ( dllimport ) void* __stdcall GetClipboardData ( uint32_t format );

	__declspec ( dllimport ) int32_t __stdcall IsClipboardFormatAvailable ( uint32_t format );

	__declspec ( dllimport ) void* __stdcall GetKeyboardLayout ( uint32_t thread );

	__declspec ( dllimport ) uint32_t __stdcall MapVirtualKeyExW ( uint32_t code, uint32_t kind, void* layout );

	__declspec ( dllimport ) int16_t __stdcall GetKeyState ( int32_t key );

	__declspec ( dllimport ) void* __stdcall CreateDIBSection ( void* context, const os::win32_bitmap_header* info, uint32_t usage, void** bits, void* section, uint32_t offset );

	__declspec ( dllimport ) void* __stdcall CreateCompatibleDC ( void* context );

	__declspec ( dllimport ) int32_t __stdcall DeleteDC ( void* context );

	__declspec ( dllimport ) void* __stdcall SelectObject ( void* context, void* object );

	__declspec ( dllimport ) int32_t __stdcall DeleteObject ( void* object );

	__declspec ( dllimport ) int32_t __stdcall BitBlt ( void* context, int32_t x, int32_t y, int32_t width, int32_t height, void* from, int32_t from_x, int32_t from_y, uint32_t operation );

	__declspec ( dllimport ) int32_t __stdcall StretchBlt ( void* context, int32_t x, int32_t y, int32_t width, int32_t height, void* from, int32_t from_x, int32_t from_y, int32_t from_width, int32_t from_height, uint32_t operation );

	__declspec ( dllimport ) int32_t __stdcall SetStretchBltMode ( void* context, int32_t mode );

	__declspec ( dllimport ) int32_t __stdcall PatBlt ( void* context, int32_t x, int32_t y, int32_t width, int32_t height, uint32_t operation );

	__declspec ( dllimport ) void* __stdcall CreateBitmap ( int32_t width, int32_t height, uint32_t planes, uint32_t bits_per_pixel, const void* bits );

	__declspec ( dllimport ) int32_t __stdcall GetObjectW ( void* object, int32_t size, void* out );

	__declspec ( dllimport ) void __stdcall DragAcceptFiles ( void* window, int32_t accept );

	__declspec ( dllimport ) uint32_t __stdcall DragQueryFileW ( void* drop, uint32_t index, wchar_t* path, uint32_t room );

	__declspec ( dllimport ) int32_t __stdcall DragQueryPoint ( void* drop, os::win32_point* point );

	__declspec ( dllimport ) void __stdcall DragFinish ( void* drop );

	__declspec ( dllimport ) void* __stdcall ImmGetContext ( void* window );

	__declspec ( dllimport ) int32_t __stdcall ImmReleaseContext ( void* window, void* context );

	__declspec ( dllimport ) int32_t __stdcall ImmGetCompositionStringW ( void* context, uint32_t index, void* out, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall ImmSetCandidateWindow ( void* context, os::win32_candidate_form* form );

	__declspec ( dllimport ) int32_t __stdcall ImmSetCompositionWindow ( void* context, os::win32_composition_form* form );

	__declspec ( dllimport ) int32_t __stdcall ImmAssociateContextEx ( void* window, void* context, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall GetDpiForMonitor ( void* monitor, int32_t kind, uint32_t* x, uint32_t* y );

	__declspec ( dllimport ) int32_t __stdcall SetProcessDpiAwareness ( int32_t awareness );

	__declspec ( dllimport ) int32_t __stdcall DwmGetWindowAttribute ( void* window, uint32_t attribute, void* out, uint32_t size );

}

#endif