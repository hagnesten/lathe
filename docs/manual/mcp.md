# MCP

Lathe can be controlled by other programs over the Model Context Protocol (MCP). Every editor action is a tool: a client can create entities, set fields, add components, play the game, hold inputs, take pictures, record and check replays, and ship.

## Starting the server

```
lathe --mcp --project games/Kite/project/Kite.lathe
lathe --mcp --scene level.scene [--module games/Kite/module]
```

The server speaks MCP on standard input and output, one JSON-RPC message per line, with no window. Any client that starts a program and talks to it that way can use it. Most clients are set up with a file like this one:

```
{
	"mcpServers": {
		"lathe": {
			"command": "C:/path/to/lathe/build/release/windows/lathe.com",
			"args": [ "--mcp", "--project", "C:/path/to/game/project/game.lathe" ]
		}
	}
}
```

With `--join here` the server works in the scene that an open editor shares on this computer, and with `--join <invitation>` in one shared from elsewhere. Its changes show there as they are made; see [sharing.md](sharing.md#tools-in-a-shared-scene).

## The Assistant view

The Assistant view (Window > Help > Assistant) sends a request to a program of your choice and lets it work in the open scene. Lathe comes with no such program. Enter the command that starts yours, with its arguments. It reads the request from standard input and answers on standard output. `{tools}` in an argument becomes the path of a JSON file in the form shown above, which tells the program how to reach Lathe:

```
helper -tools {tools}
```

Lathe itself sends nothing over the internet. What the program sends, and where, is up to that program.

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

A client gives its name in the `initialize` message. Its changes are undo steps made in that name.

Every call goes into the activity feed: its number, who called, the tool, a summary of the arguments, whether it worked and what it said. In the summary, arguments whose names suggest secrets (`password`, `token`, `secret`, `key`, `credential`) read `<hidden>`, absolute paths read `<path>`, and long values are cut. The server writes each line to standard error as it happens:

```
lathe: Level Tools ran lathe_field_set id=@5170723961224133466 field=health.amount values=4.5: set
```

## The tools

The tools are the editor's actions; [editor.md](editor.md#actions) lists them with their arguments. The ones made for testing a game from outside are the play tools ([editor.md](editor.md#play-tools)): start, stop, pause and step the game, hold actions as a player would, read entities and status, take pictures of the game view, which come back in the answer as images, rewind, and record and check replays.

The same actions run from a terminal without MCP:

```
lathe do level.scene entity_create
lathe do level.scene field_set id=@5 field=position.value "values=1 2 0"
```