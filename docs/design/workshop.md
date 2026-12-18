# The editor

`src/workshop` is a Lathe application: it is drawn by the renderer, built from the interface system, and its views are ordinary interface modules that a game may ship.

## One action, many doors

Every operation the editor can do is an action, defined once in `src/workshop/actions`:

| Part | Example |
| --- | --- |
| Name | `entity_create` |
| Title and description | "Create entity", one sentence on what it does |
| Arguments | Typed fields with defaults, ranges and choices: `name` text, `parent` entity, `pattern` asset |
| Needs | What must be true to run: a scene open, a selection, play stopped |
| Run | A function that makes its changes through the journal and returns a result record or an error |

From that one definition the action is:

| Door | How |
| --- | --- |
| Menu item | A menu path given with the definition |
| Shortcut | A default binding, editable by the user |
| Finder entry | Found by title, name and keywords; "what can I do here" lists the actions whose needs are met |
| MCP tool | `lathe_entity_create`, with a schema generated from the arguments |
| Command | `lathe do entity_create name=Player`, and the same line in scripts |
| Undo step | The journal transaction the run produced, named by the title |
| Collaboration edit | The same transaction sent to peers |
| Activity line | Who ran it (a person or a named MCP client), with what, and the result |

A feature is not done until its actions exist. Interface code calls actions; it never changes project data itself.

## The journal

All project data lives in documents: scenes, patterns, asset settings, project settings. A document changes only through journal operations: set a field, add or remove an entity or a component, move in the hierarchy, reorder, create, rename or delete an asset. Each operation knows its inverse.

| Service | Built on the journal |
| --- | --- |
| Undo and redo | Per document and global, by transaction; a drag is one transaction |
| Dirty state and save | A document is dirty when its journal is past the saved point |
| Collaboration | Transactions are sent in order; each person undoes only their own |
| Activity feed | Transactions with their actor |
| Crash recovery | The journal since the last save is on disk and can be replayed |

## Shell

- One main window. Views are tabs in docked groups that can be split, moved and stacked; layouts are saved as workspaces (2D, 3D, Animate, Code, Profile, Interface). No popups and no extra windows.
- Menu bar, tool bar, status bar with background work and the last message.
- The finder (one key) searches actions, assets, entities and settings.
- Shortcuts are data and editable. Themes are dark and light.
- A project hub when no project is open: recent projects and templates.
- Settings are per user and per project. Tests and capture modes run against a settings folder they are given and never touch the user's.

## Views

A view is a function that draws itself with the interface system, plus its saved state. Views register by name in `src/workshop/views/<name>`. The first set: scene view (2D and 3D), game view, hierarchy, inspector, content browser, console, finder, code errors, settings, build and ship, activity.

The inspector is built from reflection: a component's fields and their attributes (range, unit, tip) give its controls, with no hand-written editor per type. A type may register a custom drawer.

## Playing

Editing happens in an authoring world. Play copies it into a play world and runs that; stop throws the copy away. Pause, step one tick, and rewind use the snapshot ring. Values changed while playing can be kept on request. Several play worlds can run at once, as a server and clients with a simulated network between them.

## MCP

`lathe --mcp` serves the Model Context Protocol on standard input and output, with or without a window. Every action is a tool. Play tools add: start, stop, pause, step, send input, query entities, read logs and frame times, take a picture of any view, run tests, record and play replays. Each client's name comes from its `initialize` message and is shown as a proper product name. Every call is logged in the activity feed with a short summary of its arguments in which secrets and absolute paths are masked.

## Folders

| Folder | Holds |
| --- | --- |
| `src/workshop/actions` | The registry and the doors |
| `src/workshop/journal` | Documents, operations, transactions, undo |
| `src/workshop/shell` | Window, docking, menus, finder, shortcuts, workspaces, hub |
| `src/workshop/views/<name>` | One folder per view |
| `src/play` | Play worlds and their controls, shared with shipped games |
| `src/workshop/mcp` | The server, tool schemas, client names, the activity feed |
| `src/workshop/collab` | Live sessions |
