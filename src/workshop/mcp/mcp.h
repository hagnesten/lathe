#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/json/json.h"
#include "workshop/actions/actions.h"

#define MCP_PROTOCOL "2025-06-18"
#define MCP_SUMMARY_MOST 48
#define MCP_FEED_MOST 4096

namespace workshop {

	struct activity_line {

		int64_t number = 0;
		stock::text actor;
		stock::text tool;
		stock::text summary;
		bool fine = false;
		stock::text result;

	};

	struct mcp_server {

		const action_registry* registry = nullptr;
		action_context* context = nullptr;
		stock::text client;
		stock::text client_version;
		bool initialized = false;
		stock::list < activity_line > feed;
		int64_t calls = 0;

	};

	void mcp_start ( mcp_server& server, const action_registry& registry, action_context& context );

	bool mcp_handle ( mcp_server& server, const char* letters, int32_t size, stock::writer& out );

	void mcp_initialize ( mcp_server& server, const stock::json_document& request, int32_t params, stock::json_writer& to );

	void mcp_call ( mcp_server& server, const stock::json_document& request, int32_t params, stock::json_writer& to );

	void mcp_error ( stock::json_writer& to, int32_t code, const char* message );

	void mcp_begin_response ( stock::json_writer& to, const stock::json_document* request, int32_t id );

	stock::text mcp_client_name ( const char* given );

	stock::text mcp_value_text ( const stock::json_document& document, int32_t node );

	stock::text mcp_summary ( const action_values& given );

	bool mcp_secret ( const stock::text& name );

	bool mcp_path_like ( const stock::text& value );

}