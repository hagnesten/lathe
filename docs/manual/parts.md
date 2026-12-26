# Game parts

Parts many games need and nobody wants to write twice: a bag, health and mana, effects, abilities, quests and conversations. Each is a component. An entity that has it has the part, and a game that uses none pays nothing. The engine keeps their times and counts. What an item, a quest or a line is stands in the game's own [data tables](scripting.md#data-tables), so a designer changes it in the Table view.

Everything has a name. The components keep the number that `lathe::event_key` makes from it, and every call takes the name in quotes. All of it is saved with the scene, and in an online game it reaches every player who has the entity; see [Online](#online).

| Component | Holds |
| --- | --- |
| `bag` | what an entity carries, in up to 40 slots |
| `pickup` | an item that lies in the scene |
| `stats` | up to 8 numbers such as health, mana and stamina |
| `effects` | up to 16 effects such as burning or slowed |
| `abilities` | up to 8 abilities with their times |
| `quests` | up to 16 quests |
| `facts` | up to 32 numbers a story remembers |
| `talk` | the conversation that goes on |

## Bags

```cpp
struct [[lathe::row ( "data/items.csv" )]] item {

	const char* title = "";
	int32_t stack = 20;
	float weight = 0.0f;
	lathe::asset picture;

};

[[lathe::system ( tick )]]
void drink ( lathe::query < hero&, lathe::bag&, lathe::stats& > heroes, lathe::rows < item > items ) {

	for ( auto [ hero, bag, stats ] : heroes ) {

		if ( hero.drinks && bag.take ( "potion" ) )
			stats.change ( "health", 40.0f );

		hero.slow = bag.weight ( items ) > 50.0f;

		for ( const lathe::bag_slot& slot : bag.slots )
			if ( const item* kind = lathe::find_kind ( items, slot.what ) )
				show ( kind->title, kind->picture, slot.count );

	}

}
```

`add` fills up slots with the same item first, then empty ones, and gives how many did not fit; it takes how many go in one slot as `stack`. `take` takes all or nothing. `move` moves a slot, or some of it, onto another: the same items join and different ones swap, which is what dragging in an inventory does. An item with `worn` does not stack.

An entity with a `pickup` and a collider gives `count` of `item` to whoever touches it and has a bag; a sensor does too. What does not fit stays. It is removed then, or comes back after `again` seconds. It sends the item's name as a [deed word](deeds.md), so quests count it and deeds hear it. In a deeds file, `give` and `take` put items in a bag and take them out.

## Stats and effects

```cpp
constexpr lathe::effect_rule burning = { .name = lathe::event_key ( "burning" ), .what = lathe::event_key ( "health" ), .how = lathe::EFFECT_FLOW, .amount = -5.0f, .seconds = 4.0f, .every = 1.0f, .most = 3 };
constexpr lathe::effect_rule slowed = { .name = lathe::event_key ( "slowed" ), .what = lathe::event_key ( "speed" ), .how = lathe::EFFECT_TIMES, .amount = 0.5f, .seconds = 2.0f };

stats.set ( "health", 100.0f );
stats.set ( "stamina", 50.0f, 10.0f, 1.5f );
effects.give ( burning );

float speed = effects.changed ( "speed", 6.0f );
```

`set` makes a number that is full, and says how much comes back in a second and how long after a loss that starts. `change` stays between 0 and the most, and `spend` takes all or nothing.

| Effect | What it does |
| --- | --- |
| `EFFECT_MARK` | nothing by itself; ask with `has`, as for stunned |
| `EFFECT_ADD`, `EFFECT_TIMES` | changes what `changed` gives for a value of that name, whether or not it is one of the `stats` |
| `EFFECT_FLOW` | adds `amount` to one of the `stats` each `every` seconds, or evenly in every second when `every` is 0 |

An effect that is given again starts its time over and adds up to `most` times. One with 0 `seconds` stays until `drop`.

## Abilities

```cpp
constexpr lathe::ability_rule fireball = { .cast = 0.4f, .rest = 3.0f, .charges = 2, .cost_of = lathe::event_key ( "mana" ), .cost = 20.0f, .blocked = lathe::event_key ( "stunned" ) };

abilities.learn ( "fireball" );

if ( pressed )
	abilities.use ( "fireball", fireball, &stats, &effects );

if ( abilities.strikes ( "fireball" ) )
	throw_fire ( );
```

`use` checks that it is known, rested, paid for and not blocked. It then winds up for `cast` seconds, strikes for exactly one tick, and goes on for `lasts` seconds. `strikes` is true on that one tick, at the earliest on the one after `use`. The rest begins when it is used, and each use comes back after its own `rest`. `share` goes from 1 to 0 for the mark over its button. `stop` breaks it off without giving anything back; ask `busy` when a character should do one thing at a time.

## Who an attack hits

A swing, a shot and an explosion differ in what they reach, whom they count and whom they take first. An `attack_rule` says so, and `attack_targets` finds them. It can be a field of a row, so a designer tunes it in the Table view:

```cpp
struct [[lathe::row ( "data/attacks.csv" )]] attack {

	lathe::attack_rule rule;
	float damage = 10.0f;

};

[[lathe::system ( tick )]]
void strike ( lathe::query < lathe::entity, const fighter&, const lathe::position&, const lathe::rotation&, lathe::abilities& > strikers, lathe::query < const fighter&, lathe::stats& > fighters, lathe::rows < attack > attacks, lathe::rays sight ) {

	const attack* swing = attacks.find ( "swing" );

	for ( auto [ who, self, place, turn, abilities ] : strikers ) {

		lathe::attack_target hit [ 8 ];

		if ( !swing || !abilities.strikes ( "swing" ) )
			continue;

		uint32_t own = self.side;

		auto foe = [ & ] ( lathe::entity one ) {

			auto found = fighters.find ( one );

			if ( !found )
				return false;

			auto [ other, theirs ] = *found;

			return other.side != own;

		};

		lathe::vector3 eyes = place.value.single ( ) + lathe::vector3 { 0.0f, 1.0f, 0.0f };
		int32_t count = lathe::attack_targets ( sight, swing->rule, eyes, turn.value, who, hit, 8, foe );

		for ( int32_t i = 0; i < count; i++ ) {

			auto [ other, theirs ] = *fighters.find ( hit [ i ].who );

			theirs.change ( "health", -swing->damage );

		}

	}

}
```

```
name,rule.shape,rule.reach,rule.wide,rule.order,rule.most,damage
swing,arc,2.5,120,nearest,3,20
blast,ball,6,,nearest,30,50
rifle,line,200,,nearest,1,34
```

| Field | Meaning |
| --- | --- |
| `shape` | `line` straight ahead, `ball` around the place, `arc` a slice in front that stands upright, `box` a box in front |
| `reach` | how far it goes, or the radius of a ball or slice |
| `wide`, `tall` | degrees of a slice or width of a box, and the height of both |
| `ahead` | moves the shape forward |
| `lift` | a target is aimed at this far above its place, such as at the chest of a character whose place is at its feet (1) |
| `order`, `most` | whom it takes first, and how many at most: `nearest`, `farthest`, `front` for the closest to the middle of the aim, `least` and `most` by a number the game gives |
| `layers` | the collider layers it hits |
| `hides` | the collider layers one can hide behind, the first one unless told otherwise; 0 goes through walls |

The filter is a function that gets an entity and says whether it counts, so sides, tags and the dead are up to the game. A second one after it gives the number for `least` and `most`: `fighters.find` and the health in it make a healing beam pick the weakest friend. A line with `most` at 3 goes through three who count, and never through a wall. `attack_targets_2d` does the same in 2D with the angle it faces. Up to 128 things within reach are looked at.

## Quests

```cpp
struct [[lathe::row ( "data/quests.csv" )]] task {

	const char* title = "";
	const char* about = "";
	const char* goals = "";
	float limit = 0.0f;
	bool hands_in = false;

};

if ( const task* one = tasks.find ( "wolves" ) )
	quests.take ( "wolves", *one );
```

```
name,title,about,goals,limit,hands_in
wolves,Wolves at the gate,Drive them off,wolf-down 3,,true
herbs,Herbs for the healer,She needs them today,"herb 5, water 1",600,
```

The table can have more columns, but needs `goals`, `limit` and `hands_in`. `goals` holds up to four words with how many of each it takes. The words are those of [deeds](deeds.md): one that a deed sends, the item of a pickup, or a `lathe::deed_sent` from game code, whose `value` says how many. With `own` on, only the words this entity sent count.

When all goals are met the quest is done, or waits for `hand_in` when `hands_in` is set. A quest that is done sends its own name as a word, so a deed can open the gate when it hears `wolves`. One with a `limit` fails after that many seconds. `shown` is the one to show on the screen; the engine keeps it on an open one.

## Conversations

```cpp
struct [[lathe::row ( "data/talk.csv" )]] line {

	const char* who = "";
	const char* says = "";
	const char* next = "";
	const char* needs = "";
	const char* otherwise = "";
	const char* learns = "";
	const char* sends = "";
	const char* answer_1 = "";
	const char* goes_1 = "";
	const char* asks_1 = "";
	const char* answer_2 = "";
	const char* goes_2 = "";
	const char* asks_2 = "";
	const char* answer_3 = "";
	const char* goes_3 = "";
	const char* asks_3 = "";
	const char* answer_4 = "";
	const char* goes_4 = "";
	const char* asks_4 = "";

};
```

```
name,who,says,next,needs,otherwise,learns,sends,answer_1,goes_1,asks_1,answer_2,goes_2
hello,Guard,Halt! Who are you?,,!met,again,met,,A friend.,friend,,None of your business.,rude
again,Guard,You again.,,,,,,"Here, five coins.",paid,coins >= 5,Farewell.,
friend,Guard,"Then pass, friend.",,,,,gate-open,,,,,
rude,Guard,Then stay outside.,,,,angry,,,,,,
paid,Guard,Pleasure doing business.,,,,coins -= 5,gate-open,,,,,
```

| Column | Meaning |
| --- | --- |
| `who`, `says` | who says what |
| `next` | the line after it; empty ends the conversation |
| `needs`, `otherwise` | what has to be true for the line, and where it goes when it is not |
| `learns` | facts it changes when it is said |
| `sends` | a word it sends, for deeds and quests |
| `answer_1` to `answer_4` | what the player can answer |
| `goes_1` to `goes_4` | where each answer leads; empty ends the conversation |
| `asks_1` to `asks_4` | what has to be true for the answer to be offered |

```cpp
if ( greets )
	talk.begin ( lines, "hello", known, guard );

if ( const line* now = talk.row ( lines ) ) {

	show_words ( now->who, now->says, talk.letters ( now->says ) );

	for ( int32_t i = 0; i < LATHE_TALK_ANSWERS; i++ )
		if ( talk.offers ( lines, i, known ) )
			show_answer ( i, talk.answer_of ( *now, i ) );

}

if ( picked >= 0 )
	talk.answer ( lines, picked, known );
else if ( pressed )
	talk.next ( lines, known );
```

The words in `needs`, `asks` and `learns` are facts of the `lathe::facts` that is passed in, usually the player's. A test is a name, `!` before it for not, or a name with `>`, `<`, `>=`, `<=`, `=` or `!=` and a number. `learns` takes a name for 1, `!` before it for 0, or `=`, `+=` and `-=` with a number. Commas part several, and all of them count. `facts.holds` and `facts.learn` do the same in game code, so quests and doors can use the same words. A conversation ends by itself when the entity it is with is gone.

To translate the words, keep names of a [string table](interface.md#languages) in `says` and look them up when they are shown.

## Online

The server decides, and every player who has the entity sees the result. The components above are replicated: an entity with `net_entity` sends what changed in them and nothing while they stand still. The engine's part runs where its answer counts:

| Part | Runs on | Why |
| --- | --- | --- |
| Pickups | the server | two players can touch one coin in the same tick, and only one may get it |
| Quests | the server | their goals are counted from words of the whole game, and a client that counted its own could finish them by itself |
| Conversations | the server | a line changes facts, takes coins and opens gates; the server says which line comes, and the client only shows it |
| Stats, effects and abilities | both | their times are the same sums everywhere, so a player's own character answers at once when it is [predicted](networking.md#prediction), and the server puts it right |

So a client asks for what a player wants, and a system on the server does it. For a conversation:

```cpp
struct [[lathe::event ( to_server )]] answered {

	int32_t sender = -1;
	int32_t which = 0;

};

[[lathe::system ( tick )]]
void hear_answers ( lathe::events < answered > heard, lathe::query < const lathe::net_entity&, lathe::talk&, lathe::facts& > heroes, lathe::rows < line > lines ) {

	for ( const answered& one : heard )
		for ( auto [ net, talk, known ] : heroes )
			if ( net.owner == one.sender )
				talk.answer ( lines, one.which, known );

}
```

`answer` checks again that the line offers it, so a changed client cannot pick what it was not offered. Do the same for moving things in a bag, taking a quest and handing one in. What a client changes in these components by itself is put back by the server.

The bag, facts and quests of a player reach the other players too, though a game need not show them. Keep what nobody else may learn in a component of the game that is not replicated.

## Saving

A saved game holds the whole world and with it all of these. `lathe::saves` keeps several under names of their own, with a picture and a few words about each; see [scripting.md](scripting.md). `lathe::awards` keeps what is won across all of them.

The components are in `sdk/lathe/bags.h`, `powers.h`, `quests.h` and `talks.h`. The engine's part is in `src/play/powering` and `src/play/questing`.