# Deeds

Deeds script a game without code. A deed says when something happens and what is done then: when the hero touches the plate, open the door. Deeds are rows in a list, not boxes joined by wires. They live in a `.deeds` file, and a `lathe::deeds` component runs a file for its entity.

## The file

Component, Logic, Deeds (`deeds_create path=plate.deeds id=@...`) writes a file to start from and gives the entity deeds that use it. The file is JSON, and any number of entities can share it, each with its own values:

```
{
	"values": [ { "name": "coins", "value": 0 } ],
	"deeds": [
		{
			"when": "touch",
			"word": "hero",
			"do": [
				{ "act": "field", "who": "Door", "word": "position.value.y", "value": "3" },
				{ "act": "wait", "amount": 2 },
				{ "act": "field", "who": "Door", "word": "position.value.y", "value": "0" }
			]
		},
		{
			"name": "Won",
			"when": "become",
			"if": [ { "fact": "coins", "test": "at_least", "value": 10 } ],
			"do": [ { "act": "scene", "word": "ending" } ]
		}
	]
}
```

## When

| `when` | Starts |
| --- | --- |
| `start` | once, on the first tick the entity plays |
| `every` | each time `seconds` have passed |
| `press` | when a player presses the input action named in `word` |
| `touch` | when a body touches the entity, or enters it when it is a sensor. `word` can name the tag or the name of that body; empty takes any |
| `leave` | when that body leaves again |
| `hear` | when any deed or game code sends `word` |
| `become` | when all its tests turn true, also when they are true at the start |

A deed can have up to 8 tests in `if`, which look at the values as in [Minds](minds.md), and starts only when all of them hold. A deed that is still waiting in its steps does not start a second time.

## Do

Steps run one after another on the same tick, and `wait` holds those after it. A deed has up to 32. A deed starts at most once in a tick: two things touched or two words heard on the same tick start it once.

| `act` | What it does |
| --- | --- |
| `set` | sets the value in `word` to `amount` |
| `add` | adds `amount` to the value in `word` |
| `field` | writes `value` to the field in `word`, such as `light_3d.intensity` |
| `grow` | adds `amount` to the number in the field in `word` |
| `make` | places the pattern in `word` where `who` stands |
| `remove` | removes the entity |
| `on`, `off` | switches the entity on or off |
| `send` | sends `word` with the number `amount` to every deed that hears it, on the next tick |
| `wait` | waits `amount` seconds |
| `scene` | opens the scene in `word` |
| `give`, `take` | puts `amount` of the item in `word` into the [bag](parts.md#bags) of `who`, or takes up to that many out |
| `say` | writes `value` to the Console |

`who` picks the entity: `self`, which is the default, `other` for the one that touched, left or sent, `parent`, or a name. With several entities of one name it takes one of them, so give the one you mean a name of its own.

A field is written as component, field and, where it has them, part: `position.value`, `position.value.y`. Several numbers are parted by spaces, as in `1 0 0`. `true` and `false`, the names of an option, a file, the name of an entity and `none` work where the field takes them, and `=coins` writes what the value `coins` holds now.

A step that cannot be done, such as one for an entity that is gone, says so in the Console and the rest goes on.

## Values

Values are up to 16 numbers of the entity. The file says where they start. A deed only sees the values of its own entity; `send` tells others.

## The view

The Deeds view shows the file of the selected entity. Add deed and Add step add to the list, and the side shows what is selected. While the game plays, the values show what they are now. Every change is a step to undo. The actions are `deed_add`, `deed_set`, `deed_move`, `deed_remove`, `deed_step_add`, `deed_step_set`, `deed_step_move`, `deed_step_remove`, `deed_test_set`, `deed_test_remove`, `deed_value_set`, `deed_value_remove`, `deeds_read` and `deeds_edit`.

## With code

```
void game::reward ( lathe::query < lathe::deeds& > all, lathe::emit < lathe::deed_sent > tell ) {

	for ( auto [ deeds ] : all )
		deeds.set ( "coins", deeds.get ( "coins" ) + 1.0f );

	tell ( { lathe::event_key ( "paid" ), 1.0f } );

}
```

`send` arrives as a `lathe::deed_sent` event in the next `tick` phase, so code can listen too. Deeds run after that phase, in `after_tick`. In an online game deeds run on the server only; clients see what they changed when it is replicated. `press` there means the players at the server.

A file has up to 128 deeds. One that breaks a rule is refused with the reason in the Console, and entities that name it do nothing.