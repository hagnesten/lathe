#include "os/window/appearance/appearance.h"
#include "os/windows/frame/frame.h"

#if defined ( _WIN32 )

bool os::appearance_light ( ) {

	uint32_t value = 0;
	uint32_t size = sizeof ( value );

	if ( RegGetValueW ( WIN32_HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", WIN32_RRF_RT_REG_DWORD, nullptr, &value, &size ) != 0 )
		return false;

	return value != 0;

}

#elif defined ( __linux__ )

bool os::appearance_light ( ) {

	return false;

}

#endif