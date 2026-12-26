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
| `plan` | looks for the cheapest row of its steps that makes what it `want`s true, and does the first of them. See [Planning](#planning) |

These do something:

| Kind | What it does |
| --- | --- |
| `act` | goes on until the game's code answers it, by the name in `act` |
| `go` | walks to the mind's `about` entity, or to its `goal` without one, with the entity's `nav_agent_3d`, `nav_agent_2d` or `nav_flyer_3d`. It is done on arrival and fails when there is no way there. With `"to": "goal"` it goes to the `goal` even while there is an `about` |
| `find` | scores places around it and makes the best one the `goal`. See [Finding a place](#finding-a-place) |
| `take` | takes the nearest free `nav_spot` of the kind in `spot` and makes it the `goal`. See [Places to take](#places-to-take) |
| `leave` | gives back the place it took |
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
| `score` | none | under a `best` step: a `fact`, the value `from` that scores 0 and the value `to` that scores 1, and a `curve`. A list of up to four is multiplied |
| `cost` | 1 | under a `plan` step: how dear it is |
| `gives` | none | under a `plan` step: up to 8 facts that are changed when it is done |

A test has a `fact`, a `test` (`above`, `below`, `at_least`, `at_most`, `equal`, `not_equal`, `set` for not zero, which is the default, or `unset` for zero) and a `value`.

A mind has up to 512 steps, 32 deep, with 32 under one, and up to four acts at once. A file that breaks a rule is refused with the reason in the Console, and characters that name it do not think.

## Scores with a curve

A score is `straight` by default. `smooth` starts and ends slowly, `early` rises fast at first, and `late` stays low until the end. Several scores are multiplied, so one that is 0 rules the step out. This one drinks when it is thirsty, and rather when nobody is near:

```
{ "kind": "act", "act": "drink", "score": [ { "fact": "thirst", "from": 0, "to": 100, "curve": "late" }, { "fact": "distance", "from": 2, "to": 15 } ] }
```

## Planning

Under a `plan` step, each step says what has to hold before it (`when`), what is true after it (`gives`) and how dear it is (`cost`). The plan says what it wants, and the order is found by itself:

```
{
	"kind": "plan",
	"want": [ { "fact": "enemy_down" } ],
	"steps": [
		{ "kind": "act", "act": "shoot", "when": [ { "fact": "ammo", "test": "above", "value": 0 } ], "gives": [ { "fact": "enemy_down" } ] },
		{ "kind": "act", "act": "reload", "when": [ { "fact": "clips", "test": "above", "value": 0 } ], "gives": [ { "fact": "ammo", "value": 8 }, { "fact": "clips", "add": -1 } ] },
		{ "kind": "act", "act": "stab", "cost": 10, "gives": [ { "fact": "enemy_down" } ] }
	]
}
```

A `gives` with `value` (1) sets the fact, one with `add` adds to it. When a step is done its facts are changed, and the plan is made again from what is true then. A step that fails is left out until the plan is looked at anew. The plan is done when what it wants is true, and fails when no row of up to 12 steps leads there. A step under it without `gives` is never used. It looks at up to 256 states, so keep the facts that its steps change few.

## Finding a place

`find` looks at 36 places on three rings around the character, from `least` (2) to `most` (10) meters away. With `around` it looks around `about` or `goal` instead of `self`. It leaves out places where the entity's agent cannot stand or has no way to, such as a roof without stairs, and gives each of the others points:

| Member | Default | Points for |
| --- | --- | --- |
| `near_self` | 0.5 | being near the character |
| `near_about` | 0 | being near its `about`, or its `goal` without one |
| `hidden` | 0 | being out of sight from there |
| `apart` | 0 | being up to 5 m away from other characters with a mind |

A number below 0 turns it around: `"near_about": -1, "hidden": 1` flees out of sight, `"near_about": 0.5, "hidden": -1` looks for a place to shoot from. The best place becomes the `goal`, and a `go` step with `"to": "goal"` walks there. It does not check that there is a way there: `go` fails when there is none. At most four characters look in one tick, and the others wait for their turn.

## Places to take

A `lathe::nav_spot` on an entity is a place for one character at a time: cover, a chair, a post. `{ "kind": "take", "spot": "cover", "most": 15 }` takes the nearest free one of that `kind` within `most` (10) meters and makes it the `goal`. Without `spot` any kind will do. It passes over places the character has no way to, and fails when none is left. A character holds one place: taking another gives the first back, and so do `leave` and its own end. A place then stays closed for its `rest` seconds. The fact `spot` is 1 while the character holds one. Game code can call `take` and `leave` of the component too.

## Senses

A `lathe::senses` component sees and hears the entities that carry `lathe::noticed`:

```
void game::shoot ( lathe::emit < lathe::noise_made > noises ) {

	noises ( { .place = muzzle, .range = 40.0f, .who = shooter } );

}
```

It sees what is within `sight` meters (20) and inside `angle` (2.09, which is 120 degrees), with no collider of its `layers` between them. Anything within `around` meters (1.5) is noticed behind its back too. `ease` of the other entity says how far away it can be seen, for sneaking. A noise is heard up to its `range` times `hearing`, through walls as well. `groups` of both say who cares about whom. In a 2D game switch on `flat`: it then looks along its own right.

What was noticed is kept for `memory` seconds (10), up to 16 at once. `who`, `place`, `how` and `since` tell about the most pressing one: the nearest in sight, or else the newest. With `leads` on, the mind's `about` is who it sees. When it loses sight of it, `about` is empty and `goal` is where it was seen last, and a noise makes its place the `goal`.

A mind that lists these facts gets them from the senses: `seen` and `heard` are 1 while the most pressing one is seen or has just been heard, `known` is 1 while anything is remembered, and `since` is the seconds since then. Select the entity to see how far it sees and what it knows in the scene view. Senses work on the server only in an online game.

## Facts

Facts are numbers a mind knows, up to 16. The file says where they start, and the game's code changes them with `mind.set`. These are kept by the engine when the file lists them, besides those of [senses](#senses) and `spot`: `about` is 1 while the mind's `about` entity exists, and `distance` is how far it is, or how far `goal` is without one.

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

The view runs actions that also work from the command line and for an assistant: `mind_read` lists the steps with their numbers, and `mind_step_add`, `mind_step_set`, `mind_step_weigh`, `mind_step_plan`, `mind_step_find`, `mind_step_move`, `mind_step_remove`, `mind_fact_set`, `mind_fact_remove`, `mind_test_set` and `mind_test_remove` change them.

The file and its rules are in `src/play/minds`, the component in `src/play/deciding`, places in `src/play/seeking`, senses in `src/play/sensing`, and the editor's part in `src/workshop/deciding` and `src/workshop/views/deciding`.