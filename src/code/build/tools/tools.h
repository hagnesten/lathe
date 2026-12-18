#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define TOOLS_CLANG "clang"
#define TOOLS_CLANG_CL "clang-cl"
#define TOOLS_LLD "lld-link"
#define TOOLS_LLD_ELF "ld.lld"
#define TOOLS_ENVIRONMENT "LATHE_LLVM"
#define TOOLS_VERSION_WAIT 30000000000ll

namespace code {

	enum class build_compiler : uint8_t {

		CLANG,
		LATHE

	};

	enum class tool_source : int32_t {

		NONE,
		SETTING,
		ENVIRONMENT,
		VISUAL_STUDIO,
		LLVM,
		PATH

	};

	struct tool_places {

		stock::text setting;
		stock::text environment;
		stock::list < stock::text > program_folders;
		stock::text program_data;
		stock::text path;

	};

	struct tool_look {

		stock::text folder;
		tool_source source = tool_source::NONE;
		bool clang = false;
		bool lld = false;

	};

	struct toolset {

		stock::text folder;
		stock::text clang;
		stock::text clang_cl;
		stock::text lld;
		stock::text clang_version;
		stock::text lld_version;
		tool_source source = tool_source::NONE;
		stock::list < tool_look > looked;

		bool found ( ) const;

	};

	const char* tool_source_name ( tool_source source );

	const char* build_compiler_name ( build_compiler which );

	bool build_compiler_named ( const char* name, build_compiler& out );

	stock::text tool_file ( const char* stem );

	const char* tool_linker ( );

	tool_places tool_places_here ( const char* setting );

	bool tools_find ( const tool_places& places, toolset& out );

	void tools_look ( const stock::text& folder, tool_source source, toolset& into );

	void tools_visual_studio ( const tool_places& places, toolset& into );

	void tools_visual_studio_root ( const stock::text& root, toolset& into );

	bool tools_install_path ( const char* json, int32_t size, stock::text& out );

	bool tools_same_folder ( const stock::text& a, const stock::text& b );

	bool tools_versions ( toolset& set );

	stock::text tools_version_of ( const stock::text& output, const char* mark );

	stock::text tools_report ( const toolset& set );

	int32_t doctor_run ( const char* setting );

}