#pragma once
#include "os/process/machine/machine.h"
#include "stock/strings/writer/writer.h"

#define LANGUAGE_CPP_20 "202002L"
#define LANGUAGE_CPP_23 "202302L"
#define LANGUAGE_CPP_26 "202400L"
#define LANGUAGE_C_99 "199901L"
#define LANGUAGE_C_11 "201112L"
#define LANGUAGE_C_17 "201710L"
#define LANGUAGE_C_23 "202311L"

namespace code {

	int32_t predefined_c_year ( const char* language );

	void predefined_write ( const char* language, os::system_kind system, os::processor_kind processor, bool hosted, bool strict, stock::writer& out );

	void predefined_write_c ( const char* language, os::system_kind system, bool strict, stock::writer& out );

	void predefined_write_cpp ( const char* language, os::system_kind system, stock::writer& out );

	const char* predefined_by_20 ( );

	const char* predefined_by_23 ( );

	const char* predefined_by_26 ( );

	const char* predefined_everywhere ( );

	const char* predefined_long_reals ( os::system_kind system, os::processor_kind processor );

	const char* predefined_for ( os::system_kind system, os::processor_kind processor );

	const char* predefined_letters ( os::system_kind system, os::processor_kind processor );

	const char* predefined_on ( os::system_kind system );

}