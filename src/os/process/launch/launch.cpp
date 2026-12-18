#include "os/process/launch/launch.h"
#include "os/windows/desktop/desktop.h"
#include "stock/containers/list/list.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool os::launch ( const stock::text& program, const stock::text& arguments, stock::text& why ) {

	stock::list < wchar_t > wide_program;
	stock::list < wchar_t > wide_arguments;

	stock::widen ( program.get ( ), program.size ( ), wide_program );
	stock::widen ( arguments.get ( ), arguments.size ( ), wide_arguments );
	wide_program.push ( 0 );
	wide_arguments.push ( 0 );

	void* done = ShellExecuteW ( nullptr, L"open", wide_program.data ( ), arguments.empty ( ) ? nullptr : wide_arguments.data ( ), nullptr, WIN32_SHOW_NORMAL );

	if ( reinterpret_cast < int64_t > ( done ) > WIN32_EXECUTE_FINE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot open " ).add ( program ).get ( ) );

	return false;

}