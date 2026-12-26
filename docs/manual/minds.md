# Minds

A mind lets a character decide what to do. It is a `.mind` file with a tree of steps, and a `lathe::mind` component that names it. The engine walks the tree a few times a second and picks what the character should be doing. The game's code does it and says how it went.

## The steps

Component, Character, Mind (`mind_create path=guard.mind id=@...`) writes a file to start from and gives the entity a mind that uses it. The file is JSON, and every character that names it shares it:

```
{
	"facts": [ { "name": "sees", "value": 0 }, { "name": "distance", "value": 0 } ],
	"mind": {
		"kind": "first",
		"steps": [
			{
				"kind": "each",
				"name": "Fight",
				"when": [ { "fact": "sees" } ],
				"steps": [
					{ "kind": "go", "when": [ { "fact": "distance", "test": "above", "value": 2 } ], "ends": "done" },
					{ "kind": "act", "act": "strike", "rest": 1 }
				]
			},
			{ "kind": "each", "name": "Patrol", "steps": [ { "kind": "act", "act": "next_post" }, { "kind": "go" }, { "kind": "wait", "seconds": 2, "spread": 1 } ] }
		]
	}
}
```

Every step is running, done or failed. These hold other steps:

| Kind | What it does |
| --- | --- |
| `first` | takes the first step that does not fail. It looks from the top on every thought, so a step higher up takes over as soon as it can |
| `each` | does its steps one after another, and fails when one of them does |
| `together` | does its steps at the same time. It is done when all are, and fails when one does |
| `best` | takes the step with the highest score, and moves to another only when that one is better by `keep` (0.1) |
| `any` | picks one at random by its `chance` (1) and stays with it until it ends |

These do something:

| Kind | What it does |
| --- | --- |
| `act` | goes on until the game's code answers it, by the name in `act` |
| `go` | walks to the mind's `about` entity, or to its `goal` without one, with the entity's `nav_agent_3d` or `nav_agent_2d`. It is done on arrival and fails when there is no way there |
| `wait` | waits `seconds`, and up to `spread` more picked at random |
| `set` | sets the fact named in `fact` to `value` |
| `mind` | does the steps of another file named in `file`, such as `patrol.mind`, up to 8 deep |

Any step also takes:

| Member | Default | Meaning |
| --- | --- | --- |
| `name` | none | what it is called in the editor |
| `when` | none | up to 8 tests that all have to hold. They are looked at on every thought, and a step that no longer passes stops and fails |
| `limit` | 0 | seconds after which it fails; 0 has no limit |
| `rest` | 0 | seconds after it ends before it can be taken again |
| `repeat` | 1 | how many times it is done; -1 is for ever |
| `ends` | `as_is` | how its end counts: `as_is`, `opposite`, `done` or `failed` |
| `score` | none | under a `best` step: a `fact`, the value `from` that scores 0 and the value `to` that scores 1 |

A test has a `fact`, a `test` (`above`, `below`, `at_least`, `at_most`, `equal`, `not_equal`, `set` for not zero, which is the default, or `unset` for zero) and a `value`.

A mind has up to 512 steps, 32 deep, with 32 under one, and up to four acts at once. A file that breaks a rule is refused with the reason in the Console, and characters that name it do not think.

## Facts

Facts are numbers a mind knows, up to 16. The file says where they start, and the game's code changes them with `mind.set`. Two are kept by the engine when the file lists them: `about` is 1 while the mind's `about` entity exists, and `distance` is how far it is, or how far `goal` is without one.

## In code

```
void game::fight ( lathe::query < lathe::mind&, const lathe::position& > guards ) {

	for ( auto [ mind, at ] : guards ) {

		mind.set ( "sees", sees_hero ( at ) ? 1.0f : 0.0f );

		if ( mind.began ( "strike" ) )
			start_swing ( );

		if ( mind.seconds ( "strike" ) > 0.6f )
			mind.done ( "strike" );

		if ( mind.doing ( "next_post" ) ) {

			mind.goal = next_post ( );
			mind.done ( "next_post" );

		}

	}

}
```

| Call | Meaning |
| --- | --- |
| `doing` | whether an act is being done and has no answer yet |
| `began` | whether it began on this tick |
| `seconds` | how long it has gone on |
| `done`, `failed` | the answer; the mind thinks about it on the next tick |
| `set`, `get` | change and read a fact |

A mind thinks every `every` seconds (0.1), and at once when an act is answered. Minds are spread over the ticks so that a crowd does not think all at once. With `thinking` off it stays at what it is doing. The same scene and the same input always give the same choices, the random ones too. In an online game minds think on the server only.

## In the editor

The Mind view shows the file of the selected entity: the steps on the left, and what the chosen one does, its tests and the facts on the right. Add step puts a step inside the chosen one, or after it when it holds none. While the game plays, the steps the character is in are colored and the facts show their values. A double click on a `.mind` file in the Content view opens it too. A change to the file is one step to undo and is taken up at once, also while the game plays; the characters that use it start over from the top.

The view runs actions that also work from the command line and for an assistant: `mind_read` lists the steps with their numbers, and `mind_step_add`, `mind_step_set`, `mind_step_weigh`, `mind_step_move`, `mind_step_remove`, `mind_fact_set`, `mind_fact_remove`, `mind_test_set` and `mind_test_remove` change them.

The file and its rules are in `src/play/minds`, the component in `src/play/deciding`, and the editor's part in `src/workshop/deciding` and `src/workshop/views/deciding`.