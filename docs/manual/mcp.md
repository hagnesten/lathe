# MCP

Every editor action is also a Model Context Protocol tool, so an AI assistant can build and test a game the same way a person does in the editor: create entities, set fields, add components, play, hold inputs, take pictures, record and check replays, and ship.

## Starting the server

```
lathe --mcp --project games/Kite/project/Kite.project
lathe --mcp --scene level.scene [--module games/Kite/module]
```

The server speaks MCP on standard input and output, one JSON-RPC message per line, with no window. To use it from Claude Code:

```
claude mcp add lathe -- C:/path/to/lathe/build/release/windows/lathe.com --mcp --project C:/path/to/game/project/game.project
```

Any MCP client that starts a program and talks over standard input and output works the same way.

With `--join here` it works in the scene that an open editor shares on this computer, and with `--join <invitation>` in one shared from elsewhere. Its changes show there as they are made; see [sharing.md](sharing.md#ai-tools-in-a-shared-scene).

## The Assistant view

The Assistant view (Window > Show view: Assistant) asks an assistant from inside the editor. Name its program once, with its arguments: the program reads a request from standard input, answers on standard output, and `{tools}` in an argument becomes the path of a JSON file that names Lathe as an MCP server, in the `mcpServers` form most clients read. For Claude Code:

```
claude -p --mcp-config {tools} --allowedTools mcp__lathe
```

Lathe sends nothing anywhere itself; what the program sends, and to whom, is between you and it.

Type a request and press Enter. The open scene and the selected entities are named at its end, so "make this twice as tall" works. The program joins the open scene through [sharing](sharing.md) with an invitation of its own that works once, so it may edit without being let in, and only while it works on the request. If the scene was not shared, only this computer can reach it, and sharing stops when the answer is done. The view shows what the tools did beside what the program said. Its changes are undo steps of your editor, as if you had made them: Ctrl+Z takes them back one at a time.

![The Assistant view after a request: what the tools did, and the program's answer](../media/assistant-view.png)

The same things are actions of the editor: `assistant_command`, `assistant_ask` and `assistant_stop`. `lathe --mcp` refuses them, so a tool cannot start programs through Lathe.

## What it answers

| Method | Does |
| --- | --- |
| `initialize` | Follows the client's protocol version and offers tools |
| `ping` | Answers at once |
| `tools/list` | Every action as a tool named `lathe_<action>`, with a JSON schema made from its arguments: types, descriptions, choices as enums, entity patterns and the required list. `lathe tools` prints the same list |
| `tools/call` | Runs the action exactly as the editor would: its arguments are checked, the change is one undo step, and a refusal comes back as a tool result with `isError` and the reason. After each change the scene file is saved. A picture is an `image` in the result, a PNG in base64, after the text |

A message that is not JSON gets a parse error, an unknown method gets method-not-found, and a call without a tool name gets invalid-params, each as a JSON-RPC error.

## Who did what

The client's name comes from its `initialize` message and is shown as the product's name: Claude Code, Claude, ChatGPT, Codex, Cursor, Visual Studio Code, or the name it gave. Its changes are undo steps made in that name.

Every call goes into the activity feed: its number, who called, the tool, a summary of the arguments, whether it worked and what it said. In the summary, arguments whose names suggest secrets (`password`, `token`, `secret`, `key`, `credential`) read `<hidden>`, absolute paths read `<path>`, and long values are cut. The server writes each line to standard error as it happens:

```
lathe: Claude Code ran lathe_field_set id=@5170723961224133466 field=health.amount values=4.5: set
```

## The tools

The tools are the editor's actions; [editor.md](editor.md#actions) lists them with their arguments. The ones made for testing a game from outside are the play tools ([editor.md](editor.md#play-tools)): start, stop, pause and step the game, hold actions as a player would, read entities and status, take pictures of the game view, which come back in the answer as images, rewind, and record and check replays.

The same actions run from a terminal without MCP:

```
lathe do level.scene entity_create
lathe do level.scene field_set id=@5 field=position.value "values=1 2 0"
```