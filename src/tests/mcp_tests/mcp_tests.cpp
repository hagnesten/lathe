#include "tests/mcp_tests/mcp_tests.h"
#include "stock/strings/writer/writer.h"

stock::text tests::mcp_ask ( workshop::mcp_server& server, const char* line ) {

	stock::writer out;

	if ( !workshop::mcp_handle ( server, line, stock::length ( line ), out ) )
		return stock::text ( );

	return stock::text ( out.get ( ), out.size ( ) );

}

void tests::mcp_answers_initialize_and_lists_tools ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::mcp_server server;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	workshop::mcp_start ( server, registry, at );

	stock::text hello = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},\"clientInfo\":{\"name\":\"claude-code\",\"version\":\"2.1\"}}}" );
	stock::json_document read;

	report.expect ( stock::json_read ( hello.get ( ), hello.size ( ), read ), "the answer to initialize is JSON" );

	int32_t result = stock::json_member ( read, 0, "result" );
	int32_t info = stock::json_member ( read, result, "serverInfo" );
	const char* name = stock::json_text_of ( read, stock::json_member ( read, info, "name" ) );
	const char* version = stock::json_text_of ( read, stock::json_member ( read, result, "protocolVersion" ) );

	report.expect ( name && stock::text ( name ) == "lathe" && version && stock::text ( version ) == "2025-06-18" && stock::json_member ( read, stock::json_member ( read, result, "capabilities" ), "tools" ) >= 0, "it names itself, follows the client's protocol version and offers tools" );
	report.expect ( stock::json_integer_of ( read, stock::json_member ( read, 0, "id" ), -1 ) == 1, "and answers with the request's id" );
	report.expect ( server.client == "Claude Code" && at.actor == "Claude Code", "the client is known by its proper name, and its changes are made in that name" );
	report.expect ( mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}" ).empty ( ), "a notification gets no answer" );

	stock::text listed = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":\"two\",\"method\":\"tools/list\"}" );
	stock::json_document tools;

	report.expect ( stock::json_read ( listed.get ( ), listed.size ( ), tools ) && stock::json_item ( tools, stock::json_member ( tools, stock::json_member ( tools, 0, "result" ), "tools" ), 7 ) >= 0, "tools/list gives every action" );
	report.expect ( listed.find ( "\"id\":\"two\"" ) >= 0, "a text id comes back as text" );
	report.expect ( mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"ping\"}" ).find ( "\"result\":{}" ) >= 0, "ping answers" );

	report.expect ( workshop::mcp_client_name ( "ChatGPT Desktop" ) == "ChatGPT" && workshop::mcp_client_name ( "cursor-vscode" ) == "Cursor" && workshop::mcp_client_name ( "claude-ai" ) == "Claude" && workshop::mcp_client_name ( "my-tool" ) == "my-tool" && workshop::mcp_client_name ( "" ) == "an unnamed client", "known clients get their product names and others keep theirs" );

}

void tests::mcp_calls_actions_and_keeps_a_feed ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::mcp_server server;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	workshop::mcp_start ( server, registry, at );
	mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"clientInfo\":{\"name\":\"Codex\"}}}" );

	stock::text made = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_entity_create\",\"arguments\":{}}}" );
	int32_t at_sign = made.find ( "@" );
	uint64_t id = 0;

	for ( int32_t i = at_sign + 1; at_sign >= 0 && i < made.size ( ) && made [ i ] >= '0' && made [ i ] <= '9'; i++ )
		id = id * 10 + static_cast < uint64_t > ( made [ i ] - '0' );

	report.expect ( made.find ( "\"isError\":false" ) >= 0 && id != 0 && workshop::journal_entity ( bench.doc, id ).valid ( ), "a tool call creates an entity and says its id" );

	stock::writer call;

	call.add ( "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_field_set\",\"arguments\":{\"id\":\"@" ).natural ( id ).add ( "\",\"field\":\"health.amount\",\"values\":\"4.5\"}}}" );
	report.expect ( mcp_ask ( server, call.get ( ) ).find ( "\"isError\":false" ) >= 0 && journal_text ( bench ).find ( "health.amount 4.5" ) >= 0, "a field is set through a tool" );

	stock::writer moved;

	moved.add ( "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_entity_move\",\"arguments\":{\"id\":\"@" ).natural ( id ).add ( "\",\"order\":2}}}" );
	report.expect ( mcp_ask ( server, moved.get ( ) ).find ( "\"isError\":false" ) >= 0, "JSON numbers arrive as values" );

	stock::text refused = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_entity_destroy\",\"arguments\":{\"id\":\"@1\",\"token\":\"abc\"}}}" );

	report.expect ( refused.find ( "\"isError\":true" ) >= 0 && refused.find ( "no argument named token" ) >= 0, "a refused call is a tool error with the reason" );

	stock::text file = mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_field_set\",\"arguments\":{\"id\":\"@1\",\"field\":\"label.name\",\"values\":\"C:\\\\Users\\\\someone\\\\secret.txt\"}}}" );

	report.same ( server.feed.count ( ), 5, "every call is in the feed" );

	if ( server.feed.count ( ) < 5 )
		return;

	report.expect ( server.feed [ 0 ].actor == "Codex" && server.feed [ 0 ].tool == "lathe_entity_create" && server.feed [ 0 ].fine && server.feed [ 0 ].number == 1, "with who called, which tool, whether it worked and in what order" );
	report.expect ( server.feed [ 1 ].summary.find ( "field=health.amount" ) >= 0 && server.feed [ 1 ].summary.find ( "values=4.5" ) >= 0, "and a summary of what it was given" );
	report.expect ( server.feed [ 3 ].summary.find ( "token=<hidden>" ) >= 0 && server.feed [ 3 ].summary.find ( "abc" ) < 0, "secrets are hidden in the summary" );
	report.expect ( server.feed [ 4 ].summary.find ( "values=<path>" ) >= 0 && server.feed [ 4 ].summary.find ( "Users" ) < 0 && file.find ( "isError" ) >= 0, "and absolute paths are masked" );
	report.expect ( bench.doc.steps.count ( ) == 3 && bench.doc.steps [ 0 ].actor == "Codex", "the changes are journal steps made in the client's name" );

}

void tests::mcp_answers_mistakes_with_errors ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::mcp_server server;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	workshop::mcp_start ( server, registry, at );

	report.expect ( mcp_ask ( server, "{not json" ).find ( "-32700" ) >= 0 && mcp_ask ( server, "{not json" ).find ( "\"id\":null" ) >= 0, "a message that is not JSON is a parse error with no id" );
	report.expect ( mcp_ask ( server, "[1,2]" ).find ( "-32700" ) >= 0, "and so is JSON that is not an object" );
	report.expect ( mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"resources/list\"}" ).find ( "-32601" ) >= 0, "an unknown method is method-not-found" );
	report.expect ( mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"tools/call\",\"params\":{}}" ).find ( "-32602" ) >= 0, "a call without a tool name is invalid params" );
	report.expect ( mcp_ask ( server, "{\"jsonrpc\":\"2.0\",\"id\":11,\"method\":\"tools/call\",\"params\":{\"name\":\"lathe_fly\"}}" ).find ( "no action named" ) >= 0, "an unknown tool is a tool error that says so" );
	report.same ( server.feed.count ( ), 1, "only the call that reached an action is in the feed" );
	report.expect ( server.feed [ 0 ].actor == "an unnamed client", "a client that never said its name is called unnamed" );

}

void tests::mcp_tests ( suite& into ) {

	into.add ( "mcp_answers_initialize_and_lists_tools", mcp_answers_initialize_and_lists_tools );
	into.add ( "mcp_calls_actions_and_keeps_a_feed", mcp_calls_actions_and_keeps_a_feed );
	into.add ( "mcp_answers_mistakes_with_errors", mcp_answers_mistakes_with_errors );

}