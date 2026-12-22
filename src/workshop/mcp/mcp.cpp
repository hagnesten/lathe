#include "workshop/mcp/mcp.h"
#include "stock/codecs/base64/base64.h"

void workshop::mcp_start ( mcp_server& server, const action_registry& registry, action_context& context ) {

	server = mcp_server ( );
	server.registry = &registry;
	server.context = &context;
	context.sees_pictures = true;

}

bool workshop::mcp_handle ( mcp_server& server, const char* letters, int32_t size, stock::writer& out ) {

	stock::json_document request;
	stock::json_writer to;

	if ( !stock::json_read ( letters, size, request ) || stock::json_kind_of ( request, 0 ) != stock::json_kind::OBJECT ) {

		mcp_begin_response ( to, nullptr, JSON_NO_NODE );
		mcp_error ( to, -32700, "the message is not a JSON object" );
		stock::json_end ( to );
		out.add ( to.out.get ( ), to.out.size ( ) );

		return true;

	}

	int32_t id = stock::json_member ( request, 0, "id" );
	const char* method = stock::json_text_of ( request, stock::json_member ( request, 0, "method" ) );
	int32_t params = stock::json_member ( request, 0, "params" );
	stock::text name ( method ? method : "" );

	if ( id == JSON_NO_NODE )
		return false;

	mcp_begin_response ( to, &request, id );

	if ( name == "initialize" ) {

		mcp_initialize ( server, request, params, to );

	} else if ( name == "ping" ) {

		stock::json_key ( to, "result" );
		stock::json_begin_object ( to );
		stock::json_end ( to );

	} else if ( name == "tools/list" ) {

		stock::json_key ( to, "result" );
		stock::json_begin_object ( to );
		stock::json_key ( to, "tools" );
		actions_tools ( *server.registry, to );
		stock::json_end ( to );

	} else if ( name == "tools/call" ) {

		mcp_call ( server, request, params, to );

	} else {

		mcp_error ( to, -32601, "there is no method of that name" );

	}

	stock::json_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) );

	return true;

}

void workshop::mcp_initialize ( mcp_server& server, const stock::json_document& request, int32_t params, stock::json_writer& to ) {

	int32_t info = stock::json_member ( request, params, "clientInfo" );
	const char* client = stock::json_text_of ( request, stock::json_member ( request, info, "name" ) );
	const char* version = stock::json_text_of ( request, stock::json_member ( request, info, "version" ) );
	const char* asked = stock::json_text_of ( request, stock::json_member ( request, params, "protocolVersion" ) );

	server.client = mcp_client_name ( client );
	server.client_version = stock::text ( version ? version : "" );
	server.initialized = true;

	if ( server.context )
		server.context->actor = server.client;

	stock::json_key ( to, "result" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "protocolVersion" );
	stock::json_write_text ( to, asked ? asked : MCP_PROTOCOL );
	stock::json_key ( to, "capabilities" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "tools" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "listChanged" );
	stock::json_write_truth ( to, false );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_key ( to, "serverInfo" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "name" );
	stock::json_write_text ( to, "lathe" );
	stock::json_key ( to, "version" );
	stock::json_write_text ( to, "0.1" );
	stock::json_end ( to );
	stock::json_end ( to );

}

void workshop::mcp_call ( mcp_server& server, const stock::json_document& request, int32_t params, stock::json_writer& to ) {

	const char* tool = stock::json_text_of ( request, stock::json_member ( request, params, "name" ) );
	int32_t arguments = stock::json_member ( request, params, "arguments" );
	action_values given;

	if ( !tool ) {

		mcp_error ( to, -32602, "tools/call needs the tool's name" );

		return;

	}

	for ( int32_t i = 0; arguments != JSON_NO_NODE && stock::json_item ( request, arguments, i ) != JSON_NO_NODE; i++ ) {

		int32_t member = stock::json_item ( request, arguments, i );
		const char* key = stock::json_key_of ( request, member );

		if ( !key || stock::json_kind_of ( request, member ) == stock::json_kind::NOTHING )
			continue;

		given.names.push ( stock::text ( key ) );
		given.values.push ( mcp_value_text ( request, member ) );

	}

	action_result done = server.context ? actions_run ( *server.registry, *server.context, tool, given ) : action_result ( );
	activity_line line;

	if ( !server.context )
		done.message = stock::text ( "there is no editor context" );

	line.number = ++server.calls;
	line.actor = server.client.empty ( ) ? stock::text ( "an unnamed client" ) : server.client;
	line.tool = stock::text ( tool );
	line.summary = mcp_summary ( given );
	line.fine = done.fine;
	line.result = done.message;

	if ( server.feed.count ( ) >= MCP_FEED_MOST )
		server.feed.remove ( 0 );

	server.feed.push ( stock::move ( line ) );

	stock::writer said;

	said.add ( done.message );

	if ( !done.value.empty ( ) )
		said.letter ( ' ' ).add ( done.value );

	stock::json_key ( to, "result" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "content" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "type" );
	stock::json_write_text ( to, "text" );
	stock::json_key ( to, "text" );
	stock::json_write_text ( to, said.get ( ), said.size ( ) );
	stock::json_end ( to );

	if ( !done.picture.empty ( ) ) {

		stock::text letters = stock::base64_write ( done.picture.data ( ), done.picture.count ( ) );

		stock::json_begin_object ( to );
		stock::json_key ( to, "type" );
		stock::json_write_text ( to, "image" );
		stock::json_key ( to, "data" );
		stock::json_write_text ( to, letters.get ( ), letters.size ( ) );
		stock::json_key ( to, "mimeType" );
		stock::json_write_text ( to, "image/png" );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "isError" );
	stock::json_write_truth ( to, !done.fine );
	stock::json_end ( to );

}

void workshop::mcp_error ( stock::json_writer& to, int32_t code, const char* message ) {

	stock::json_key ( to, "error" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "code" );
	stock::json_write_integer ( to, code );
	stock::json_key ( to, "message" );
	stock::json_write_text ( to, message );
	stock::json_end ( to );

}

void workshop::mcp_begin_response ( stock::json_writer& to, const stock::json_document* request, int32_t id ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "jsonrpc" );
	stock::json_write_text ( to, "2.0" );
	stock::json_key ( to, "id" );

	if ( request && id != JSON_NO_NODE )
		stock::json_write_node ( to, *request, id );
	else
		stock::json_write_nothing ( to );

}

stock::text workshop::mcp_client_name ( const char* given ) {

	stock::writer folded;
	const char* letters = given ? given : "";

	for ( int32_t i = 0; letters [ i ]; i++ )
		folded.letter ( letters [ i ] >= 'A' && letters [ i ] <= 'Z' ? static_cast < char > ( letters [ i ] + 32 ) : letters [ i ] );

	stock::text name ( folded.get ( ), folded.size ( ) );
	const char* keys [ 8 ] = { "claude-code", "claude code", "claude", "chatgpt", "codex", "cursor", "visual studio code", "vscode" };
	const char* names [ 8 ] = { "Claude Code", "Claude Code", "Claude", "ChatGPT", "Codex", "Cursor", "Visual Studio Code", "Visual Studio Code" };

	for ( int32_t i = 0; i < 8; i++ )
		if ( name.find ( keys [ i ] ) >= 0 )
			return stock::text ( names [ i ] );

	return name.empty ( ) ? stock::text ( "an unnamed client" ) : stock::text ( letters );

}

stock::text workshop::mcp_value_text ( const stock::json_document& document, int32_t node ) {

	const stock::json_node* at = stock::json_at ( document, node );
	stock::writer out;

	if ( !at )
		return stock::text ( );

	switch ( at->kind ) {

		case stock::json_kind::TEXT:
			return stock::text ( stock::json_text_of ( document, node ) );

		case stock::json_kind::TRUTH:
			return stock::text ( at->truth ? "true" : "false" );

		case stock::json_kind::NUMBER:

			if ( at->whole )
				out.number ( at->integer );
			else
				out.real ( at->number );

			return stock::text ( out.get ( ), out.size ( ) );

		default:
			return stock::text ( );

	}

}

stock::text workshop::mcp_summary ( const action_values& given ) {

	stock::writer out;

	for ( int32_t i = 0; i < given.names.count ( ); i++ ) {

		const stock::text& value = given.values [ i ];

		if ( i > 0 )
			out.letter ( ' ' );

		out.add ( given.names [ i ] ).letter ( '=' );

		if ( mcp_secret ( given.names [ i ] ) )
			out.add ( "<hidden>" );
		else if ( mcp_path_like ( value ) )
			out.add ( "<path>" );
		else if ( value.size ( ) > MCP_SUMMARY_MOST )
			out.add ( value.get ( ), MCP_SUMMARY_MOST ).add ( "..." );
		else
			out.add ( value );

	}

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::mcp_secret ( const stock::text& name ) {

	const char* words [ 5 ] = { "password", "token", "secret", "key", "credential" };

	for ( const char* word : words )
		if ( name.find ( word ) >= 0 )
			return true;

	return false;

}

bool workshop::mcp_path_like ( const stock::text& value ) {

	bool drive = value.size ( ) >= 3 && ( ( value [ 0 ] >= 'A' && value [ 0 ] <= 'Z' ) || ( value [ 0 ] >= 'a' && value [ 0 ] <= 'z' ) ) && value [ 1 ] == ':' && ( value [ 2 ] == '\\' || value [ 2 ] == '/' );

	return drive || value.starts ( "/" ) || value.starts ( "\\\\" ) || value.starts ( "~/" );

}