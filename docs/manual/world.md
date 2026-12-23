# Entities and the world

A running game is one world: entities, the components on them, and resources that belong to no entity. The scene in the editor is a world too, so what the Inspector shows is what the game starts with.

## Entities and components

An entity is only an id. What it is comes from its components, which are plain structs: a crate has a `position`, a `mesh_3d` and a `rigid_body_3d`, and taking the body off leaves a crate that no longer falls. Components hold no functions and no pointers, so a world can be copied, saved, sent and compared byte for byte.

An id is an index and a generation. When an entity is destroyed its index is used again, the last one freed first, and the generation goes up. An id kept from before then names nothing, and never the newcomer in the same place.

Entities with the same set of components lie together, in chunks of 16 KB with each component in its own array. A system that moves everything with a `position` reads those arrays from end to end and touches nothing else. Rows stay packed: destroying one moves the last row into its place. Adding or removing a component moves the entity to another table, so for something that changes many times a second a field is better than a component.

Each chunk remembers when each of its components was last written, which lets engine systems skip what has not changed.

## Parents and children

An entity can be attached to another. Its `position`, `rotation` and `scale` then count from the parent, so a turret rides on its tank. In the editor, drag one row onto another in the Hierarchy. In a game, use `lathe::commands` and `lathe::family`:

```cpp
[[lathe::system ( tick )]]
void load ( lathe::query < lathe::entity, const wants_loading& > crates, lathe::family kin, lathe::commands make ) {

	for ( auto [ one, wanted ] : crates )
		if ( !kin.parent ( one ).valid ( ) )
			make.attach ( one, wanted.cart );

}
```

| Call | What it does |
| --- | --- |
| `make.attach ( child, parent, stay )` | Attaches one entity to another, after its other children. It stays where it is in the world; with `stay` false its `position` is kept as it is and counts from the parent |
| `make.detach ( child, stay )` | Lets it stand alone again, where it is |
| `make.destroy ( one )` | Destroys an entity and everything attached to it |
| `kin.parent ( one )` | The entity it is attached to, or one that is not valid |
| `kin.children ( one )` | Its children in order, to loop over |
| `kin.top ( one )` | The highest entity above it, or itself |
| `kin.where ( one )` | Its `position`, `rotation` and `scale` in the world, whatever it is attached to |

Attaching an entity to something below itself does nothing. A parent stretched unevenly and turned cannot keep a child's exact shape, since a child has a turn and a size but no slant.

`lathe::family` reads transforms and parents, so its system waits for systems that write them. A system split across cores may take it as long as it moves nothing itself.

## Turning entities off

An entity that is off stays in the world with all its values, but takes no part in it: it is not drawn, has no body in the physics world, and no query finds it. Everything attached to it is off with it. Turning it on again brings it back as it was; a falling crate falls on at the speed it had.

![The Inspector's check box is empty for a lamp post, whose row in the Hierarchy is dim together with its lamp, and neither is in the scene view](../media/switching.png)

In the editor, the check box before the name in the Inspector turns an entity off and on, and so do **Turn off** in the Hierarchy's context menu and Alt+Shift+A. It works on all selected entities and is one step to undo. The rows of entities that are off are dim. Unlike [hiding](editor.md#hiding-and-locking), which only clears the view while working, this is part of the scene.

In a game:

```cpp
make.turn_off ( door );
make.turn_on ( door );
```

The entity itself gets the tag `lathe::switched_off`, and it and everything below it the tag `lathe::resting`, which the engine keeps up to date. A child that is off itself stays off when its parent is turned on. A query that names either tag finds what rests.

In an online game the server decides: what it turns off is off for every client, also for one that joins later.

## Tags

A tag is a name an entity either has or has not, for telling enemies, doors or spawn points apart without a component for each. The project's tags are made in the [Layers view](editor.md#layers), and any system can use them by name through `lathe::tags`:

```cpp
[[lathe::system ( tick )]]
void count_foes ( score& board, lathe::tags tags, lathe::commands make ) {

	for ( lathe::entity one : tags.all ( "enemy" ) )
		if ( tags.has ( one, "beaten" ) )
			make.untag ( one, "enemy" );

	board.left = tags.count ( "enemy" );

}
```

| Call | Does |
| --- | --- |
| `tags.has ( entity, name )` | Whether the entity has the tag |
| `tags.all ( name )` | Every entity with the tag, for a range-based `for` |
| `tags.first ( name )` | The first of them, or an entity that is not valid when there is none |
| `tags.count ( name )` | How many there are |
| `commands.tag ( entity, name )`, `commands.untag ( entity, name )` | Give or take a tag; like every command, it happens after the phase |

`all`, `first` and `count` pass over entities that are [off](#turning-entities-off), as queries do; `has` still answers for them. A name that neither the project nor one of its scenes has is reported as a fault with the name in it, so a typing mistake does not just find nothing.

A tag is stored as a component without fields named `tags::enemy`, so it costs no memory for each entity and walking a tag goes only through the chunks that have it. Scenes write it like any component, a shipped game carries the project's list, and a world read from a save or from the network brings the tags it uses. A name has up to 48 characters, and a game up to 1024 tags.
