#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/windows/window/window.h"

#if defined ( _WIN32 )

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall ImmGetCompositionWindow ( void* context, os::win32_composition_form* form );

	__declspec ( dllimport ) int32_t __stdcall ImmGetCandidateWindow ( void* context, uint32_t index, os::win32_candidate_form* form );

}

#endif