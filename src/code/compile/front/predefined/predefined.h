#pragma once
#include "os/process/machine/machine.h"
#include "stock/strings/writer/writer.h"

#define LANGUAGE_CPP_20 "202002L"
#define LANGUAGE_CPP_23 "202302L"
#define LANGUAGE_CPP_26 "202400L"

namespace code {

	void predefined_write ( const char* language, os::system_kind system, bool hosted, stock::writer& out );

	const char* predefined_by_20 ( );

	const char* predefined_by_23 ( );

	const char* predefined_by_26 ( );

	const char* predefined_everywhere ( );

	const char* predefined_on ( os::system_kind system );

}