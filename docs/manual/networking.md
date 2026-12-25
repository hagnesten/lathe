# Networking

Lathe's networking is written here, from the sockets up (`src/os/network` for the system side, `src/net` for everything above it). Games are server-authoritative: the server runs the world on the fixed tick and the clients send input and draw what the server says.

## Addresses

Addresses are written the usual way, with the port after a colon and IPv6 in brackets:

| Text | Meaning |
| --- | --- |
| `127.0.0.1:27015` | IPv4 loopback, port 27015 |
| `10.0.0.5` | an IPv4 address with no port (port 0) |
| `[::1]:27015` | IPv6 loopback, port 27015 |
| `[fe80::1%3]:27015` | an IPv6 link-local address on interface 3 |
| `::1` | IPv6 with no port; without brackets an IPv6 address cannot take a port |

IPv6 addresses print in the short form of RFC 5952: lowercase, leading zeros dropped, and the longest run of zero groups written as `::`. Host names are not looked up; give the address itself.

Port 0 asks the system for a free port. Everything Lathe opens on its own binds loopback only (`127.0.0.1` or `::1`), so no firewall prompt appears while you work.

Datagrams are at most 65507 bytes. Lathe keeps its own packets near 1200 bytes so they pass every path without being split by the network.

## Streams over TCP

Games play over UDP, described from the next part on. For talking to other programs, `src/os/network/tcp` opens TCP connections over IPv4 and IPv6. No call waits: each returns at once and says how it went.

| Call | Does |
| --- | --- |
| `tcp_listen` | listens on an address; port 0 picks a free one, which `tcp_local` tells |
| `tcp_accept` | takes the next waiting connection, or says `EMPTY` |
| `tcp_connect` | starts connecting |
| `tcp_connected` | says `EMPTY` while still connecting, `NONE` once open, or why it failed |
| `tcp_send` | sends what fits and says how much that was; `NO_ROOM` when the system's buffer is full |
| `tcp_receive` | reads what is there; `EMPTY` when nothing is, `ENDED` once the other side is done sending |
| `tcp_finish` | ends this side's sending; reading goes on |
| `tcp_close` | closes the socket |

A connection that nobody answers is `REFUSED`, and one that breaks is `RESET`. Closing a socket with bytes still unread breaks the connection for the other side, so read until `ENDED` before closing. Small sends go out at once instead of being gathered.

`sockets_wait` waits for up to 64 sockets, UDP and TCP together. Make each entry with `udp_watch` or `tcp_watch`, say whether to wait for reading, writing or both, and give a limit in nanoseconds, or a negative one for none. A connecting socket is ready for writing when it has opened or failed.

These connections are not encrypted, and there is no limit on how long the other side may stay silent; whatever is built on them brings both.

## Connections

Lathe's transport runs over UDP. A client connects in four packets:

1. The client sends a request with the game's protocol id, its version and a random salt, padded to 256 bytes.
2. The server answers with a challenge: its public key and a 16-byte token made from its secret, the client's address, the salt and the current ten-second window. The server keeps nothing for a request, and its answer is smaller than the request, so a forged sender address gains an attacker nothing.
3. The client sends the token back with a public key made for this connection only, padded to 256 bytes again.
4. The server checks the token against the sender's address and, if it holds and a slot is free, accepts with a one-time public key of its own, the client's slot number and a proof that it holds the secret behind both of its keys. A full server or a different version answers with a refusal that says why; a different protocol id gets no answer at all.

Both sides then work out the same two keys, one for each direction, and never send them. The keys come from two X25519 exchanges (RFC 7748), one with the server's one-time key and one with its lasting key, run through HKDF-SHA256 (RFC 5869) together with everything the handshake said. The one-time secrets are thrown away, so a server secret that leaks later does not open connections recorded earlier.

A client takes any server's key unless `server_key` names the one to expect; then a server that cannot prove it holds that key is refused. Without it the packets are still hidden from anyone who only listens, but someone who can change packets on the way could stand in for the server. Give the server a lasting key with `identity`, 32 secret bytes kept out of the game's files, and ship `endpoint.open_key`, the public half, with the client.

The server's secrets, the one-time keys and the clients' salts come straight from the operating system's random number source. If the system cannot give any, a server does not open and a client does not connect, and the error says so.

After that every packet carries a sequence number, the newest sequence it has received and a 32-bit field for the 32 before that, and is sealed with ChaCha20-Poly1305 (RFC 8439): the messages are hidden, and a 16-byte tag proves that neither they nor the header were changed. Each packet has its own 64-bit number, of which 16 bits are sent, so a recorded packet does not open again. A packet whose tag is wrong, that is too short or too long, that names an unknown kind, or whose messages do not add up exactly is dropped whole and counted; nothing in it is used. Connected packets come only from the address that connected.

| Setting | Default | Meaning |
| --- | --- | --- |
| `protocol` | Lathe's id | a number of your own, so another game's clients are never answered |
| `version` | 1 | raise it when the messages your game sends change; older clients are told the server runs another version |
| `links_most` | 64 | connections a server takes |
| `timeout` | 5 s | a connection that hears nothing this long ends |
| `keep_alive` | 100 ms | an idle connection sends an empty packet this often |
| `retry`, `connect_most` | 100 ms, 5 s | how often a connecting client repeats itself, and when it gives up |
| `rate_least`, `rate_start`, `rate_most` | 4, 32, 128 KB/s | the sending budget of each connection |
| `message_most` | 1 MB | the largest reliable message |
| `identity` | new each start | the secret key a server is known by |
| `server_key` | any | the public key a client expects its server to have |

A connection ends because the other side said goodbye (sent three times, so it arrives through loss), because it timed out, or because it was closed here. It times out after five seconds without a packet. Only time in which the game was reading its connection counts, so a computer that stands still while it loads a level does not end its own game; the other side still hears nothing in that time, and ends the connection after its five seconds. Each end is told to the game with the reason.

## Channels

Each connection has three channels:

| Channel | Use | Rules |
| --- | --- | --- |
| Unreliable | effects, voice-like streams | may be lost, repeated or arrive out of order; a message must fit one packet (1167 bytes); messages the budget cannot carry this tick are dropped |
| Sequenced | the newest state of one thing | may be lost; an older message never arrives after a newer one, and a message replaced before it was sent is never sent |
| Reliable | spawns, chat, commands, anything that must arrive | arrives exactly once and in order; resent when not acknowledged within about 1.25 round trips; messages over 1024 bytes are split into parts and put back together, up to `message_most` |

Round-trip time and loss are measured from acknowledgments. Each connection has a sending budget, a token bucket refilled at its rate: when more than a tenth of the packets in a round trip go missing the rate drops to 70%, at most once per round trip, and while nothing is lost and the game wants to send more it grows by 3% of `rate_most` each round trip. An acknowledgment that arrives after its packet was given up still counts, so a connection whose delay suddenly grows learns the new round trip. Packets carrying only acknowledgments are never held back by the budget and never ask for an answer.

## Replication

The server owns the world. An entity is sent to clients when it has the built-in `lathe::net_entity` component:

| Field | Default | Meaning |
| --- | --- | --- |
| `id` | 0 | the entity's network id, given by the server the first tick it sees the entity; the same on every client |
| `owner` | -1 | the slot of the client that controls the entity, or -1 for the server |
| `priority` | 1 | how much more often than others the entity is sent when a snapshot cannot hold everything |
| `distance` | 0 | how far from a client's own entity this one is still sent; 0 uses the server's setting, which may be 0 for everywhere |

When a client first needs an entity, the server spawns it there with a reliable message holding its parent and every component it has, except the engine's own bookkeeping. Text and buffers are copied into the client's store, and entity fields are turned into the client's own entities. After that only replicated components change it. A client drops the entities with `net_entity` from its own copy of the scene when it connects, so the server's are the only ones.

Components and fields replicate when they are marked:

```cpp
struct [[lathe::component ( replicated )]] health {

	int32_t points = 100;
	[[lathe::replicated ( off )]] float flash = 0.0f;

};

struct [[lathe::component]] mover {

	[[lathe::replicated ( step ( 0.01 ) )]] lathe::vector3 velocity;
	float wobble = 0.0f;

};
```

`component ( replicated )` sends every field but those marked `replicated ( off )`; a plain component sends only the fields marked `replicated`. `step ( x )` rounds a floating-point field, or every number in a record, to multiples of `x`; without it floats are sent bit for bit. `position` and `position_2d` are sent to the millimeter, `rotation` as its three smallest parts at 15 bits each (about a ten-thousandth of a radian), and `rotation_2d` to a ten-thousandth of a radian. Text and buffer fields go only with the spawn.

Each snapshot holds, for each entity that changed, only the fields that differ from the last state that client acknowledged, so a still scene costs a few bytes of header and nothing else. Positions and other numbers are sent as the difference from that state. A client that misses snapshots keeps acknowledging what it has; the server keeps encoding against the newest state the client is known to hold, and sends whole states once that is more than 48 snapshots old. When everything does not fit a snapshot's share of the connection's budget, entities wait their turn by priority: each waiting snapshot adds the entity's `priority`, times eight for the client's own entities and more the nearer the entity is, so far and unimportant ones are still sent every few snapshots. An entity farther than its `distance` from the client's own entity is taken away from that client and sent again when it comes back in reach, both by reliable messages.

A server with 64 clients, each near the others, and 1000 replicated entities of which 250 move, and a relevance distance of 50 m, sends each client about 49 KB a second at 64 ticks a second and 97 KB at 128. A change is encoded once and shared by every client that needs it. Two tests, `server_keeps_its_budget_with_64_clients_and_1000_entities` and `server_keeps_its_budget_at_128_ticks_a_second`, hold the median tick of a release build under 4 ms and the traffic under 55 and 110 KB a second a client.

### Entities below others

Put `net_entity` on the entity at the top, such as a car. Its wheels, its doors and what hangs on them go with it, and need no `net_entity` of their own:

- **Spawning:** the client gets everything below the entity, each at its place among its siblings. What is put below it later is sent then.
- **Attaching:** a change of parent reaches clients like any other change, in the snapshot of the tick in which it happened, so an entity never shows up under a new parent with its place under the old one. A wheel that is taken off the car is still sent, and stays the same entity.
- **Destroying:** when the parent goes, everything below it goes on the client too. An entity that was taken off first stays where it stood.
- **Owner:** a child without `net_entity` has the owner, `priority` and `distance` of the nearest entity above it that has one. A turret on a player's tank is moved ahead of the server with the tank, and put right with it.
- **Reach:** a child is never sent without its parent. Give a child its own `net_entity` when it should have its own owner or a shorter `distance`: it can then be left out while its parent is sent. Whatever is above a player's own entity is always sent to that player.

A networked entity can also hang below one that is not. If that parent was made while the game runs, it is sent as well, without the other entities below it. If it belongs to the scene, every client already has it, and only the link is sent. The place of such a parent is not sent, so give a parent from the scene that moves its own `net_entity`.

A message about a child can overtake the one that brings its parent. The child then waits where it was until the parent is there. An entity field that names an entity the client does not have yet is empty until that entity arrives. A tree can be 64 entities deep.

The tests are in `parentage_tests`: `a_networked_entity_brings_what_is_below_it`, `attaching_and_changing_parents_reaches_clients`, `a_child_waits_for_a_parent_that_arrives_later` and `what_a_pushed_body_carries_stays_on_it` show most of this.

### Hiding players behind walls

A cheat can draw every player the server has told its client about, so do not tell it about the ones that cannot be seen. Give each player's entity `net_sight`, and each opaque wall, floor and building `net_wall`:

| Component | Field | Default | Meaning |
| --- | --- | --- | --- |
| `net_sight` | `team` | -1 | players of the same team are always sent to each other; -1 is on no team |
| | `speed`, `climb` | 8, 5 | the fastest the player can move, in meters a second, level and up or down |
| `net_wall` | `size`, `center` | 0 | the box that blocks sight, in the entity's own space; a size of 0 uses its box `collider_3d` |

An entity with `net_sight` is left out for a player whose own entity also has it while one wall stands between the two, whichever way either of them moves in the time it takes to tell the client: twice the round trip, one snapshot and 100 ms, at most half a second in all. It is sent before it can come into view, and stays for a quarter of a second after it was last in reach of it. Both are taken half a meter larger than their colliders on every side.

A wall that stands on the ground hides whoever stands behind it, because nobody can fall lower than the ground. The ground is any level box `collider_3d` that does not move and is not a sensor; it needs no mark. On ground of another shape, such as a mesh or a slope, give an entity `net_wall` with a flat `size` just below the feet, or the filter reckons that a player may fall and be seen under the wall. The same holds near an edge that a player could run off in that time. A player who can jump may also be seen over a low wall: at the default `climb` of 5 a wall has to stand about 5 m high to hide someone 1.8 m tall for sure.

Only a single box is counted as cover, so two walls that meet leave a line between them; give a long wall made of pieces one `net_wall` that spans them. Leave glass and fences without one. A player whose entity is gone, such as a dead one, is sent everyone. A hidden entity does not exist on the client, so send the sounds it should still make as events with a place.

The Network view's Hidden page lists who is not being sent to which player and the wall in between, beside a picture of the walls and players from above in which each hidden pair is joined by a line. `network_hidden` lists the same.

![Four players in an arena, with the Hidden page of the Network view below: players 3 and 4 are not sent to each other, because the long wall is between them](../media/network-hidden.png)

## Network events

Events become remote calls when they say which way they go:

```cpp
struct [[lathe::event ( to_server )]] buy {

	int32_t sender = -1;
	int32_t item = 0;

};

struct [[lathe::event ( to_clients, unreliable )]] hit_marker {

	int32_t target = -1;
	lathe::entity who;
	float damage = 0.0f;

};
```

A `to_server` event emitted on a client arrives on the server the same way it was emitted, read with `lathe::events` by systems in the `tick` phase; an `int32_t sender` field is filled with the slot of the client that sent it, whatever the client wrote there. A `to_clients` event emitted on the server goes to every client, or only to the slot in an `int32_t target` field when that is 0 or more. Events are reliable and ordered unless marked `unreliable`. Entity fields are turned into the other side's entities; text and buffer fields are not carried.

### What a player may do

A request such as changing the map is not for everyone. Name the right it needs:

```cpp
struct [[lathe::event ( to_server, needs ( change_map ) )]] change_map {

	int32_t sender = -1;
	int32_t map = 0;

};
```

The server drops the event unless its sender has that right, whatever the sender's own copy of the game says. A right is any name of up to 64 letters, and a player holds up to 64. A system asks for `lathe::seats` to give, take and check them:

| Call | Does |
| --- | --- |
| `seats.allow ( slot, "change_map" )` | gives the player in that slot the right; with `false` as the last argument takes it back. On the server only |
| `seats.allowed ( slot, "change_map" )` | whether the player has it. A client can ask about its own slot, to show or hide a button |
| `seats.voice ( slot, talks, hears )` | sets who hears whom; see [Talking](#talking). On the server only |
| `seats.remove ( slot )` | ends that player's connection, with `NETWORK_END_REMOVED` as the reason. On the server only |

Whoever hosts the game from their own has every right, as does the first player when several play in the editor. A dedicated server started with `--host-password word` gives every right to those who join with that password in place of the game's. Everyone else starts with none. A player who lost the connection and comes back still has theirs. A game that is not networked allows everything.

A removed player can join again; a game that wants to keep them out has to remember them.

### Lending an entity to a player

A crate a player carries or a cart a player pushes feels late when only the server moves it. Give such an entity `net_lent` beside `net_entity`, and let a system on the server set who has it:

```cpp
[[lathe::system ( tick )]]
void grab ( lathe::events < pick_up > asks, lathe::query < lathe::net_lent& > crates ) {

	for ( const pick_up& one : asks )
		if ( lathe::net_lent* crate = crates.find < lathe::net_lent > ( one.what ) )
			if ( crate->slot < 0 )
				crate->slot = one.sender;

}
```

| Field | Default | Meaning |
| --- | --- | --- |
| `slot` | -1 | the player whose computer moves the entity; -1 is the server |
| `speed` | 20 | the fastest that player may move it, in units a second; 0 allows any speed |

That player's game then moves the entity with its own systems and physics, and sends the server its place, its rotation and its body's velocities every tick. The server puts them on its own copy before it runs the tick, and everyone else gets the entity from the server as before. Everything else on it stays the server's: a lent crate cannot be healed or renamed by the player who carries it.

- Set `slot` back to -1 to end the loan. The server goes on from the last place and velocity it was sent.
- A loan ends by itself when the player leaves or loses the connection, and when the entity is moved faster than `speed` allows. The player's computer then puts the entity back where the server has it.
- The server checks speed, not walls: a changed game could push a lent entity through one. Lend what may be carried, not what decides a match.
- When a loan begins, the entity steps from where the player saw it to where the server has it, which only shows if it was moving.

The tests `a_lent_crate_goes_where_its_player_moves_it`, `a_loan_ends_when_its_player_goes_too_fast`, `nobody_moves_what_is_not_lent_to_them` and `a_loan_ends_with_its_players_connection` cover it at 40 ms each way with 2% loss.

### Bodies that players push

Crates, balls and doors that anyone may push or shoot at belong to nobody, so they cannot be lent. Give each `net_ahead` beside `net_entity`; **Entity > Physics > Pushed by players at once** (`ahead_add id=@... reach=8`) adds both:

| Field | Default | Meaning |
| --- | --- | --- |
| `reach` | 8 | how near a player has to be, in meters, for that player's own computer to move it |
| `velocity`, `angular_velocity`, `asleep` | | how the body moves, set every tick from its body and sent with it |

Within reach the body is [predicted](#prediction) with the player's own entity: it moves in the same tick as the push, on the tick the player is on, and touches the player and the other bodies near it as it will on the server. The server still decides. When a snapshot shows that one of them was elsewhere, all of them and the player go back to that tick together and the ticks since then are run again; the picture closes the gap as it does for the player's own entity, in place and in rotation. Out of reach a body is drawn between snapshots like everything else. It goes over from one to the other without a jump, closing half the gap every 250 ms, and only leaves at a quarter more than `reach`, so that one at the edge does not change back and forth.

- It works for 2D and 3D bodies.
- It works for a [soft body](physics.md#soft-bodies) too. The server puts its place, turn and speed right; how it is squeezed is worked out by each computer and kept for the ticks that may have to run again. [Cloth](physics.md#cloth) and [liquid](physics.md#liquids) have [a component of their own](#cloth-and-liquids).
- Give it to the player's own entity too, with a `walker`, a body or a `vehicle`, so that its speed is put right with its place.
- A [vehicle](physics.md#vehicles) goes back with its engine, gear, steering and wheels, so a car its player drives answers at once. Set its pedals from `net_input` in a system that runs on both sides. Every player is sent its pedals, gear, engine speed and steering, enough for its sound and the turn of its wheels.
- Every body a crate leans on should have it too. One without it stands where the server had it a moment ago.
- What another player pushes is guessed from the last the server said of both, so it is put right more often.
- Going back runs the whole tick again. The more often bodies are put right, the more it costs the player's computer, so keep `reach` to what a player can touch.
- For a shot with a seer, such a body is not taken [back in time](#lag-compensation) while the shooter is within reach: the shooter saw it where it is.

![Player 1 walks through a stack of crates at 100 ms each way: both players see it fall at once, and each has 7 bodies ahead](../media/network-ahead.png)

In the scene view a selected body shows its `reach` as circles around it. The Connections page of the Network view counts the bodies each player has ahead. The tests `ahead_a_pushed_crate_moves_with_its_player`, `ahead_a_pushed_cushion_moves_with_its_player`, `ahead_a_crate_left_behind_goes_back_to_the_server`, `ahead_a_pushed_stack_falls_alike_for_all`, `ahead_shots_meet_it_where_the_player_saw_it`, `ahead_a_driven_car_answers_at_once` and `ahead_a_struck_car_is_put_right_with_its_wheels` cover it at 100 ms each way with 2% loss.

### Cloth and liquids

Every player's computer works out [cloth](physics.md#cloth) and [liquids](physics.md#liquids) by itself. Without more, their folds and drops soon differ between players. Give a cloth or a liquid `net_soft` beside `net_entity` and the server sends its shape again and again; **Entity > Physics > Same shape for all players** (`alike_add id=@...`) adds both:

| Field | Default | Meaning |
| --- | --- | --- |
| `every` | 0.2 | the shortest time between two shapes, in seconds |
| `most` | 32 | the most it may cost each player, in kilobytes a second; the server then sends less often, 0 sets no limit |
| `close` | 0.1 | the time in which the picture closes half of a difference, in seconds; 0 closes it at once |

![Two players see the same flag, the same water from a tap and the same holes in a wall, 40 ms away from the server with 5% loss](../media/network-soft.png)

A shape is a round trip old when a player acts on it, so the player's computer runs that one cloth or liquid again from the server's tick to its own, at most half a second, together with the cloths and liquids that touch it. The game then goes on from the right shape. The picture closes the gap over `close`, so nothing jumps.

- Only the server tears a cloth with `net_soft`. A tear shows after the trip from the server, in the same place for everyone, also for those who join later.
- Drops keep their number from the tap to the drain. When a drain takes another drop on a player's computer than on the server, the player gets the server's back. A drop more than three spacings away is put in place without sliding.
- Taps, drains and `keep` run on both sides between two shapes. A `liquid_spout_3d`, `liquid_meter_3d` or `soft_pin_3d` that names the liquid or cloth needs a `net_entity` too, or it finds nothing on a player's computer: the action adds it.
- Points are sent to the millimeter, drops to a fiftieth of their `spacing`, speeds to 1 cm a second. A flag of 221 points costs about 7 KB a second. A shape that lies still is sent once and then costs nothing.
- Bodies that touch the cloth while it runs again stand where they are now, not where they were.
- Hair is not sent. The shape of a soft body is worked out by each computer, see [above](#bodies-that-players-push).

The Connections page of the Network view counts the shapes each player keeps right and shows how far the worst point was off when the last one came. While two or more players play in the editor, the scene view shows the world of the player you steer, with red lines from each point of such a cloth or liquid to where the player's picture still has it. The tests `mending_cloth_flies_alike_for_all`, `mending_pours_alike_for_all`, `mending_only_the_server_tears`, `mending_is_drawn_without_jumps`, `mending_is_silent_at_rest`, `mending_reaches_who_comes_late` and `mending_costs_no_more_than_allowed` cover it at 40 ms each way with 5% loss: a flag in gusty wind stays within 1 cm of the server's on average.

### Volumes that are cut

A [voxel volume](physics.md#voxel-volumes) with `net_entity` belongs to the server. Only the server's `carve_3d`, `fill_3d` and `hit_3d` change it; the same events on a player's own computer leave it as it is, so a grenade system can run on both sides. Players then get the result:

- After a snapshot in which cells changed, each player who has the volume is sent the chunks of 16 x 16 x 16 cells that differ from what they had, packed, over the reliable channel. A chunk that changed several times in between is sent once, as it is now.
- Each player gets at most about 8 KB of cells with a snapshot, and none while an earlier message is still waiting to go out. A large blast therefore fills in over a few snapshots instead of holding up the rest.
- A player who joins late, or comes near a volume for the first time, gets every chunk that differs from how the volume starts.
- Loose pieces get a `net_entity` of their own, with the `priority` and `distance` of the volume, and move as the server says.
- `carved_3d` arrives on every player's computer once for each cut, so dust and sound go in one system for the server's game and the players'.

A shot therefore shows its hole after a round trip to the server. Volumes without `net_entity` are cut on each computer by itself.

### Marking moments in a recording

A system on the tick can mark what just happened, so a recording can be watched for its kills or its won rounds alone:

```cpp
[[lathe::system ( tick )]]
void kills ( lathe::events < death > deaths, lathe::replay tape ) {

	for ( const death& one : deaths )
		tape.mark ( "kill", 4.0f, 2.0f );

}
```

The two numbers are the seconds to show before and after the moment, 5 and 3 if left out. When a networked game is recorded, only the server's marks are kept, never one a player's computer guessed. Without a recording nothing is kept, so a game can always mark. While watching, turn on Marked parts in the Game view's bar to go from one part to the next. The timeline shows the parts in orange:

![A recording whose four kills are marked on the timeline](../media/marks-view.png)

### Hits shown at once

A hit marker that waits for the server comes a round trip late. Mark the event `guessed`, and run the same system on both sides:

```cpp
struct [[lathe::event ( to_clients, guessed )]] hit_marker {

	int32_t target = -1;
	int32_t guess = 0;
	lathe::entity who;
	float damage = 0.0f;

};
```

The client emits it while it predicts the shot, and its own systems hear it that tick with a number in `guess`. When the server runs the same tick it says whether it emitted the event too, and the client's `tick` systems hear a `lathe::guess_answer`: `guess` is the number and `right` is true or false. Draw a guess softly, firm it up when it is right and take it away when it is not.

- An event the server emits that the client did not guess arrives as usual, with `guess` 0.
- A guess is right when every whole number, true or false, and entity in it matches. Numbers with a fraction may differ. When they do not match, the guess is wrong and the server's event arrives as its own.
- An event another player would get is not guessed.
- The Network view's Events page lists the newest 256 of each player with the server's answer and how long it took: confirmed, withdrawn, or sent by the server without having been guessed. A check marks what was guessed right and a warning what was not, as on the Shots and Guesses pages. `network_events count=20` lists them too.
- `cast_3d_seen_by` and `cast_parts_seen_by` on the client cast against the others where the player sees them, as the server will.
- The `network` resource counts `guesses` and `wrong_guesses`.

![The Events page after a few shots, each hit marker confirmed 133 ms after the player's game guessed it](../media/network-events.png)

A snapshot carries 2 more bytes when a game has guessed events. The tests `a_hit_shows_at_once_and_is_confirmed`, `a_wrong_guess_is_withdrawn_and_counted` and `a_hit_the_client_missed_comes_from_the_server` cover it at 100 ms each way with 2% loss.

## Playing over the network

The server runs the world at the rate in its `tick` resource (`lathe::tick.step`) and tells each client that rate when it joins, together with the client's slot and a fingerprint of the replicated types; a client built from other game code is turned away with that reason. Times on the wire are ticks, with fractions of a tick where it matters.

When a client joins or leaves, the server's world gets a `lathe::net_peer` event (`slot`, `joined`), seen by systems in the `tick` phase, which is where game code makes or removes that player's entity. Give the entity `net_entity` with `owner` set to the slot, and `net_input`.

The `network` resource tells game code where it runs: `role` is `NETWORK_SERVER` or `NETWORK_CLIENT` (`NETWORK_OFFLINE` when not networked), `slot` is the client's own slot, `server_tick` the newest tick heard from the server, and on clients `rtt` and `delay` (seconds), `corrections`, `guesses` and `wrong_guesses`.

### Input

Each tick the client samples its input into a command for that tick and sends the server its newest commands and the three before them, so a lost packet costs nothing. When a frame is longer than a tick, as at 1000 ticks a second on a 60 Hz screen, the commands of all its ticks go out together. A command holds the tick's `net_input`, with every change at its fraction of the tick ([simulation.md](simulation.md#sub-tick-input)), and the moment (tick and fraction) of the world the player was looking at. Fractions travel to a 65536th of a tick, the aim to 3 millionths of a radian and the movement stick to a 32767th; the client rounds its own copy the same way before it plays the tick, so both sides use the same numbers. The server applies each client's command at the command's own tick by writing it into the `net_input` of every entity that client owns, then runs the tick. A command that has not arrived in time is replaced by what the previous one ended with, with nothing pressed.

A press is never lost and never counted twice, however short it is and however uneven the connection. A command in which a button went down or up is also sent on the reliable channel. When it arrives after its tick, the server puts those presses and releases at the start of the next tick it runs, once, each with the aim it was made with; the rest of the late command is dropped. The player's own game had guessed the press for the earlier tick. It is corrected to what the server did, and does not play the press again.

A shot from such a press is judged by what the player saw when pressing, as any other is ([lag compensation](#lag-compensation)), if the shot gives the event's fraction as its moment. `rewind_most` counts back from the tick that fires it, so the time a command came late is part of it, and a changed client gains nothing by sending late. The tests are `presses_shorter_than_a_tick_reach_the_server_once`, `frames_slower_than_ticks_take_every_press_once` and `a_late_shot_is_judged_when_it_was_fired`.

The `input` resource holds the same on the computer of the player who pressed it, for menus and anything else that is only that player's business. On the server it stays empty.

The server checks what a command claims. It refuses one whose changes are out of order, name an action that does not exist, or are more than a tick can hold. It keeps no more changes than the project allows, moves actions marked `whole` to the tick's start whatever the client says, leaves out presses that break an action's `wait` or `alone` ([input.md](input.md)), and holds a view that claims to show a tick the server has not run yet to the newest one it has.

The client runs a little ahead of the server so its commands arrive before they are needed: the server reports how early they arrive, and the client ticks slightly faster or slower to keep them two ticks or 15 ms early, whichever is more, and up to 50 ms early on an uneven connection. If it falls far out of step it jumps back in.

The server also reports timing no hand keeps. Fingers vary by many milliseconds from one press to the next, a script does not. When twelve lengths in a row differ by less than 2 ms, it sends the game code the event `lathe::net_odd`, and a dedicated server prints a line:

| `kind` | What kept the same length | `action` |
| --- | --- | --- |
| `ODD_PRESSES` | from one press of a button to the next | the button's bit |
| `ODD_HOLDS` | from the press to the release | the button's bit |
| `ODD_SWAPS` | from letting go of one direction to moving the opposite way | 0 left and right, 1 forward and back |

`slot` is the player, `milliseconds` the average length and `spread` how much the twelve differed. The server does nothing else about it. Take it as a reason to look at a recording, not as proof: a gamepad is read once a frame, so its lengths are whole frames and can repeat by chance. With sub-tick off, and for actions marked `whole`, nothing is reported.

### Prediction

The client runs the game's systems on its own world every tick, so its own entity moves the moment the player presses a key. It keeps the replicated state of its entity after each tick. When a snapshot arrives, the server's state of that entity is compared with the state the client had at the same tick; if they differ by more than a few millimeters, the client puts its entity back to the server's state and runs the ticks since then again with the commands it kept, without sending events a second time, and keeps only the result for its own entity. Everything the player owns is guessed, compared and run again together, with what is [below it](#entities-below-others). The move this makes is not drawn at once: the picture closes half the gap every 50 ms, at any tick rate and between ticks too. A move of more than a meter snaps.

### Interpolation

Other entities are drawn between the two snapshots around a moment about two snapshots behind the newest one, so they move smoothly through late and lost packets. Positions are blended straight and rotations by the shortest way. An entity that changed its parent between the two is drawn under the one it had until the moment passes the change. The tick itself always uses the newest state.

The two snapshots are the project's `drawn_behind`. A client whose snapshots arrive unevenly draws the others later than that: far enough that no more than one snapshot in 200 comes too late, going by the last 10 seconds or so, and never more than `drawn_behind_most` milliseconds. It moves there and back at a twentieth of a tick each tick, so nobody is seen to jump. A player can also choose the delay with [`steady`](#hosting-and-joining-from-the-game). `network.delay` says how far behind they are drawn now, in seconds. Each command carries the moment its player saw, so lag compensation answers to whichever delay was in use; the delay and the trip to the server together have to fit in `rewind_most`.

### Lag compensation

The server keeps the poses, for 300 ms unless the project says otherwise ([below](#network-settings)), of every replicated entity that has a `collider_3d` or a skeleton, and of what a `tie_3d` ties a character to. A ray cast in game code on behalf of a player,

```cpp
rays.cast_3d_seen_by ( shooter, eye, aim, 100.0f, found );
```

first puts those entities back where that player saw them when they fired (the tick and fraction carried by the command, plus the fraction of the tick given as the last argument, usually the fire event's `fraction`, blended between the two kept ticks around it), casts, and puts them back. One that hung below another is put back on the parent it had then. The shooter is never moved, nor anything else the shooter's player owns. A player whose view is older than the kept history is held to the oldest pose kept, so a shot at where a target no longer is misses. On a client, a cast for its own player is against the others as that player sees them; offline it is an ordinary ray cast at the present. `through_3d` with a seer, and any probe with one, rewind the same way ([physics.md](physics.md#lines-through-walls)).

To tell a hit on the head from one on the arm, cast against the capsules around a character's bones instead ([animation.md](animation.md)):

```cpp
lathe::part_hit found;

if ( rays.cast_parts_seen_by ( shooter, eye, aim, 100.0f, found, part.from ) )
	damage = found.is ( "Head" ) ? 100.0f : 25.0f;
```

`found` names the character in `what` and the bone in `bone`, with the point, the normal and the distance. Every character near the ray is posed as the shooter saw it at that moment, then put back. `cast_parts` casts against the characters as they are now. Walls do not stop either one: cast a ray at the colliders too and keep the nearer hit.

### Characters over the network

The server does not send poses. It sends what a character's animator is doing (its states, how far through them it is, its parameters, the gesture it plays) with the tick that was true at, and the client runs the same animator on from there. A state is sent again when the server's animator does something the client's copy would not, such as taking a transition or getting a new parameter, and once a second in any case. A character that walks steadily costs one state a second. The tests `a_steady_walk_is_sent_once_a_second` and `a_shot_hits_the_part_the_shooter_saw` cover it, the second with a runner's legs at 100 ms each way.

The client draws the others' characters, and casts against their parts, at the moment it draws their positions. Its own character's animator is predicted and corrected with the rest of its entity. A state larger than 256 bytes is not sent, and that character animates on its own on each computer.

## Running the game on every computer

A game with hundreds of moving things, or a fighting game where both players must see the same frame, suits another way to play: every computer runs the whole game, and only the players' input is sent. Set `together` to 1. The game code stays as it is.

The server puts everyone's input for a tick into one frame, runs the tick and sends the frame to all. A player's computer runs ahead of the frames it has, guessing that the others go on doing what they did. When a frame arrives that differs from the guess, it goes back to that tick and runs the game again from there. Sounds and pictures are not played a second time.

| Setting | More of it | Less of it |
| --- | --- | --- |
| `input_delay` | fewer guesses are wrong, since input is sent before it acts | a press acts sooner |
| `guess_most` | a player goes on through a longer wait for the others | less is run again. At 0 nothing is guessed: each tick waits for its frame, and with everyone's trip to the server under `input_delay` nobody notices |

Once a second each player's computer sends a hash of its world for a tick the server has run too. If they differ, the server sends that player its world, and the player's console names the components and resources that were not the same.

Game code has to follow a few rules:

- `network.role` is `NETWORK_SERVER` on every computer, since each runs the whole game. `network.slot` is the computer's own, so a system on the tick must not read it, nor the `input` resource, for anything but asking with a `to_server` event; use `net_entity.owner` and `net_input`.
- Ticks must give the same result everywhere: use the world's own random numbers, and keep everything that lasts from tick to tick in components and resources.
- A `to_server` event, asked for on the tick or in a frame, travels in the frames and arrives in the same tick on every computer. A right it `needs` is checked by the server before it goes into a frame. A `to_clients` event is heard on every computer.
- Every player's computer holds the whole game, so a cheat can show hidden players.

A game run together takes at most 16 players, and its world has to fit in 1 MB when packed, since a joining player is sent all of it. It does not go with `watch_delay` or `hand_over`; the server says so and does not start.

## Network settings

The Settings view's project page has them under Network, `project_set field=... value=...` changes them, and the project keeps the changed ones in one line, `network server_players 64 snapshot_every 2 ...`. The editor's hosted games and `lathe serve` use them from the next start.

![The Network part of the project page in the Settings view](../media/network-settings.png)

| Setting | Default | Meaning |
| --- | --- | --- |
| `server_players` | 16 | the most players a server takes, 1 to 1024 |
| `server_watchers` | 0 | the most people it lets [watch](#hosting-and-joining-from-the-game) besides its players, 0 to 1024 |
| `watch_delay` | 0 | seconds behind the players that watchers are shown the game, 0 to 900, so that a watcher cannot tell a player where the others are. The server holds the game back itself: until that long has passed since it started, a watcher is still joining |
| `seat_held` | 60 | seconds the slot of a player whose [connection was lost](#losing-the-connection) is kept, 0 to 3600 |
| `relay_only` | 0 | 1 sends a [shared game](#sharing-a-game-by-a-code) through the relay alone, so that players never learn each other's addresses |
| `hand_over` | 0 | 1 lets another player [go on hosting](#when-the-host-leaves) when the player who hosts leaves; 0 ends the game for everyone |
| `snapshot_every` | 1 | ticks between the snapshots each client is sent, 1 to 64. More saves bandwidth and draws others later |
| `drawn_behind` | 2 | how many snapshots behind the newest the other players are drawn, 0 to 16. Fewer shows them sooner; a late or lost packet then shows as a stop |
| `drawn_behind_most` | 150 | the most milliseconds others are drawn behind for a player with an [uneven connection](#interpolation) or who asked for it, 0 to 1000; 0 always keeps to `drawn_behind` |
| `rewind_most` | 300 | how many milliseconds back a shot can put others, 0 to 1000. A shooter needs the round trip, the time commands arrive early and the time others are drawn behind; past this, shots miss moving targets. A lower cap favors the players shot at, who are hit less often after reaching cover; 0 never puts anyone back |
| `send_distance` | 0 | meters around a player's own entity that the player is sent, 0 for everything; `net_entity.distance` overrides it for one entity |
| `client_rate` | 128 | the most kilobytes a second each client is sent, 8 to 100000. The server slows below it by itself when packets are lost |
| `level_rate` | 4000 | the most kilobytes a second a joining player is sent of a [level](#levels-a-player-does-not-have) it does not have, 8 to 100000 |
| `voice_rate` | 24 | kilobits a second of a player who [talks](#talking), 0 to 80: 0 lets nobody talk, and less than 9 counts as 9 |
| `voice_range` | 0 | meters a voice carries, 0 to 10000; 0 is heard by everyone at full volume |
| `voices_heard` | 128 | the most players one player hears within ten seconds, 1 to 1024, and never more than the players the server takes. Each one who talks takes about 260 KB of the listener's memory, given back after ten seconds of silence |
| `together` | 0 | 1 has every player's computer [run the whole game](#running-the-game-on-every-computer) from everyone's input; the settings above for snapshots, drawing, rewinding and distance then do nothing |
| `input_delay` | 2 | ticks a press waits before it acts in such a game, 0 to 32 |
| `guess_most` | 8 | the most ticks such a game goes on without the others' input, 0 to 32 |

## Servers

A dedicated server runs a project's game with no window:

```
lathe serve --project game/project/game.lathe [--port 27015] [--public] [--clients n] [--password word] [--host-password word] [--identity file] [--level name] [--feed port] [--record file] [--repeat file] [--share] [--list name] [--details text] [--matches kind] [--relay address] [--say line] [--ticks n] [--scene file]
```

It builds the game code, starts the scene and runs it at the tick rate of its `tick` resource. It listens on `127.0.0.1` unless `--public` is given, which listens on every interface (and may make the system's firewall ask whether to allow it). `--clients` is how many players it takes, in place of the project's setting, and `--ticks` stops it after that many ticks. `--say "weather.wind 9"` types a [command or setting](scripting.md#commands-and-settings-to-type) into the game before its first tick, and can be given several times, but not with `--record`. Every ten seconds it prints its tick, its players, the size of its last snapshot and how much of its time the ticks take; past 100% it cannot keep its tick rate.

`--record match.replay` keeps the server's world of every snapshot, its sounds and the game's [marks](#marking-moments-in-a-recording) in a file, which the Content view opens and the Game view plays. The file is written while the match runs, a stretch of 64 worlds at a time, so a recording takes no more memory in the third hour than in the first, and a server that dies leaves everything up to its last whole stretch. A file that is there already is never replaced: the server says so and does not start.

`--repeat match.replay` runs such a recording again instead of serving: the same world, the same players sitting down and leaving, what each pressed and asked for, without a network and as fast as it goes. After each recorded tick the world is compared with the one kept. The command ends with 0 when all of them are the same, and otherwise with 1 and the first tick that differs and which components did. Use it to see whether the game does the same every time, whether a change of code alters a match, and whether a recording or a result somebody sent was really played with your game. A recording of a game played alone is checked the same way. The project has to be the one the match was played with; the scene comes from the recording. Games that [run on every computer](#running-the-game-on-every-computer) compare their worlds while they are played, and their recordings can only be watched.

The server ends when it is told to stop (Ctrl+C, closing its console, or `SIGTERM` on Linux) and tells its players that it closed. A shipped game is its own dedicated server with `--serve`, and `lathe ship --server` makes a folder with only what a server needs ([ship.md](ship.md#a-server-on-its-own)).

## Hosting and joining from the game

A frame system with a `lathe::online` parameter hosts, joins and leaves, for example from a menu:

```
[[lathe::system ( frame )]]
void game::party ( lathe::ui out, lathe::online party, const lathe::network& net ) {
	if ( out.button ( "Host" ) )
		party.host ( );
	if ( out.button ( "Join" ) )
		party.join ( "192.168.1.20" );
	if ( net.joining )
		out.label ( "Joining" );
	if ( net.ended == lathe::NETWORK_END_FULL )
		out.label ( "That game is full" );
}
```

| Call | Does |
| --- | --- |
| `host ( port, only_here, password )` | Starts a server in this program and joins it as its first player. The port is 27015 unless given, and 0 takes a free one. `only_here` listens on `127.0.0.1` alone; without it the system's firewall may ask whether to allow the game |
| `join ( address, password )` | Joins a server at an IPv4 or IPv6 address, with `:port` when it is not 27015, or a shared game by its code. Host names are not looked up |
| `watch ( address, password )` | Joins as a watcher: it is sent the whole game, has no slot and plays no part. The project's `server_watchers` is how many a server takes |
| `steady ( milliseconds )` | Draws the other players that far behind the newest snapshot, for a player who wants smoother play over a bad connection, held between the project's `drawn_behind` and `drawn_behind_most`. 0, which it starts with, goes by the connection. It lasts until the program ends; keep the player's choice with the game's other settings |
| `share ( )` | Asks the project's [relay](#sharing-a-game-by-a-code) for a code that others join the hosted game with |
| `code ( )` | That code, such as `KWPT-93XH`, or an empty text until there is one |
| `list ( name, details )` | Shares the hosted game and puts it in the relay's [list](#sharing-a-game-by-a-code) |
| `seek ( wish )`, `seek_end ( )` | Asks the relay for a [match](#sharing-a-game-by-a-code) with players alike, or stops asking |
| `browse ( shown )`, `listings ( games )` | Asks for that list, and points at the games in it and returns how many there are |
| `talk ( on )`, `mute ( slot, on )`, `speaking ( slot )` | [Voice chat](#talking) |
| `meter ( shown )` | Shows or hides the [connection meter](#the-connection-meter) |
| `leave ( )` | Leaves the game. Whoever hosts it ends it for everyone, unless the project lets [another player go on](#when-the-host-leaves) |

The game that asked goes on running while `network.joining` is set, so a menu stays alive. When the first snapshot has arrived, a world of the online game takes its place, made from the same scene and code. When the online game ends for any reason, the scene starts again offline, and `network.ended` says why:

| `network.ended` | The game |
| --- | --- |
| `NETWORK_END_NONE` | has not been online, or is joining |
| `NETWORK_END_LEFT` | was left with `leave` |
| `NETWORK_END_CLOSED` | was closed by its server |
| `NETWORK_END_LOST` | was not answered, or stopped being |
| `NETWORK_END_FULL` | had no place left |
| `NETWORK_END_PASSWORD` | has another password |
| `NETWORK_END_VERSION` | has other types or another version than this one |
| `NETWORK_END_STRANGER` | was not the server it was expected to be |
| `NETWORK_END_REMOVED` | removed this player |
| `NETWORK_END_LEVEL` | plays a [level](#levels-a-player-does-not-have) this game lacks files of |
| `NETWORK_END_CODE` | has no such code: it was mistyped, the game is over, or too many wrong ones were tried |
| `NETWORK_END_FAILED` | could not start: a bad address or port, or one in use. The console has the reason |

### Sharing a game by a code

Most home routers let nobody in who was not asked, so a friend elsewhere cannot join a hosted game by its address. A relay that both can reach leads them together. Run one on any machine with a public address:

```
lathe relay --public [--port 27016] [--games 1024] [--guests 64] [--rate 512]
```

Name it in the project (Relay on the Network part of the Project settings, `project_set field=relay value="203.0.113.4:27016"`, or `--relay address` for one run). Then:

```cpp
party.host ( );
party.share ( );
```

`party.code ( )` is a code of eight letters and digits a moment later, and `party.join ( "KWPT-93XH" )` joins with it. Small letters and a missing dash are fine. A dedicated server started with `--share` prints its code.

A shared game can also be put in a list that every player of the game sees. The host names it, and the others browse:

```cpp
party.list ( "Friday night", "bombs, first to 13" );
```

```cpp
party.browse ( );

const lathe::listing* games = nullptr;
int32_t count = party.listings ( &games );
```

A `listing` has the game's `code` to join with, its `name`, `details`, `level`, `players`, `most` and `locked`, which is set when it asks for a password. `network.lobby` is `LOBBY_LOOKING` until the first answer, then `LOBBY_LISTED`, or `LOBBY_FAILED` when the relay gave none; the console has the reason. The list is asked for again every 5 seconds until `browse ( false )` or an online game begins, and what `listings` returns is good for that frame. Only games whose networked components are the same as the player's own are listed, so none is shown that would turn the player away as another version. `list` shares the game by itself, may be called again to change the words, and takes it off the list with an empty name. A name holds 32 bytes, details and level 64. A dedicated server is listed with `--list name` and `--details text`.

Players who only want a game can be matched instead:

```cpp
lathe::match_wish wish;

wish.kind = "duel";
wish.players = 2;
wish.skill = rating;
party.seek ( wish );
```

The relay gathers players of the same game, `kind` and number of `players`, those who waited longest first. When there are enough, one of them hosts and the others join by themselves, as with `host` and `join`. While that goes on `network.lobby` is `LOBBY_SEEKING` and `network.waiting` counts the players who wait for the same kind. `seek_end` gives up.

| Field of `match_wish` | Starts as | Is |
| --- | --- | --- |
| `kind` | empty | what the game calls this sort of match, such as "ranked 5v5 dust" |
| `players` | 2 | how many the match takes, 2 to 255 |
| `skill`, `reach` | 0, 100 | the player's rating in units the game picks, and how far from it the others may be. The reach grows by its own size every 10 seconds of waiting. Two parties fit when each is within the other's |
| `group`, `group_players` | none, 1 | a word friends share, and how many they are. They wait for one another and are matched together, by the mean of their skill |
| `may_host` | true | false for a player whose computer should not host. A match in which nobody may waits for a server |
| `level` | none | the [level](#levels-a-player-does-not-have) to host with, if this player hosts |

A dedicated server started with `--matches kind` takes such matches while it is empty, before a player has to host. When the one who should host has not opened the game within 15 seconds, the others are matched anew without losing their place. The relay believes the skill it is told: a ranked game has to keep ratings on a server of its own.

- **The way.** Players talk through the relay at first, and both sides try each other's addresses at the same time, which most routers let through. When that works they go on without the relay. When that way has been silent for 3 seconds they go back to the relay; what was sent straight in those seconds is lost and sent again as any lost packet is.
- **Addresses.** To go straight, players have to learn each other's addresses. With `relay_only` at 1 the relay tells nobody any address and carries everything.
- **What the relay sees.** Packets are encrypted between the players, and the relay does not have the keys. It knows the code and could pretend to be the host, so set a password for a game that must keep strangers out: [the proof](#passwords) fails when someone sits in between.
- **Limits.** `--games` is how many games it leads to at once, 8 from one address; `--guests` the players in each; `--rate` the kilobytes a second it carries for one game. After ten wrong codes or 600 requests for the list in a minute an address is refused until the minute is over.
- **When the relay stops.** Players who go straight go on. When it starts again the host asks for the same code and gets it.
- **When the host leaves.** With `hand_over`, the next host is joined at its address, so it works for players who can reach each other.

The code is in `src/net/relay`. The tests are `players_meet_by_a_code_and_then_talk_straight`, `shared_games_are_found_by_those_who_can_play_them`, `players_near_in_skill_are_matched` and the others in `relay_tests`, and `a_shared_game_is_joined_by_its_code` and `two_players_who_seek_a_match_get_one`.

### Talking

`talk ( true )` sends what the player says to the others and `talk ( false )` stops. Tie it to a button, as here, or leave it on:

```
[[lathe::system ( frame )]]
void game::talk ( lathe::online party, const lathe::input& held ) {
	party.talk ( ( held.buttons & BUTTON_TALK ) != 0 );
}
```

The microphone is opened by the first `talk ( true )` in a game that is online, never before, and closed ten seconds after the player last talked. `speaking ( slot )` says whether that player is being heard right now, for a mark beside the name, and works for the player's own slot too. `mute ( slot )` keeps this player from hearing that one until the game is left.

Everyone hears everyone unless the server decides otherwise. `lathe::seats` gives each player two sets of 32 lines: `voice ( slot, talks, hears )`. A player is heard by those who hear at least one of the lines the player talks on:

```
seats.voice ( slot, team == RED ? 1 : 2, team == RED ? 1 : 2 );
seats.voice ( dead, 4, 7 );
```

The first gives each team its own line. The second lets a dead player hear both teams and be heard only by those who hear line 4, such as the other dead. A player who is not to hear a voice is sent nothing of it. Watchers hear the players if the server has no `watch_delay`, and cannot talk.

With `voice_range` a voice comes from where its player stands: full up to 2 meters, then fading, and gone at the range, past which the server sends nothing. If the listener's game does not know where the player is, as with one [hidden behind a wall](#hiding-players-behind-walls), the voice has the right volume and no direction.

Voices play on the bus named `voice` if the [mixer](sound.md) has one, and else on the master bus. Speech is sampled 24000 times a second, packed in frames of 21 milliseconds by Lathe's own codec, and encrypted like everything else between a player and the server. A listener holds two frames before playing them and up to eight on an uneven connection; a lost frame is covered by the one before it, fading over five. The server passes on at most 50 frames a second from each player.

### The connection meter

![A shipped game that joined a server, with the meter in its top right corner](../media/network-meter.png)

A ready-made panel in the top right corner of a shipped game tells the player why online play is rough. `online::meter ( true )` shows it, for example from the game's settings menu, and `--meter` shows it from the start. When a game could not be hosted or joined, or was lost, it says why, and it appears by itself when that was asked for with `--host`, `--join` or `--watch`. It is worked out once a second. The first line names the cause, looking at the player's own computer first, since a computer that draws too slowly also makes the connection look bad:

| First line | When |
| --- | --- |
| This computer draws too slowly, or stopped | under 30 frames a second, or a frame of more than 100 ms |
| The server is overloaded | its ticks take over 90% of its time |
| The server is not heard | nothing has come from it for half a second |
| The connection loses packets | over 2% of the packets either way |
| The connection is uneven | one snapshot in 200 comes over 30 ms late |
| The server is far away | the round trip is over 150 ms |
| Good | none of these |

Under it are the numbers: frames a second, round trip, packets lost, unevenness, how far behind the other players are drawn, and how busy the server is, which it says in a byte of every snapshot. The code is in `src/match/metering` and `src/ship/meter`.

### Where a press goes

The last rows of the meter follow one press of a key or mouse button at a time, and stay when the game is played alone. The Profiler's `last press` lane shows the same for the game in the editor, `profiler_report` writes it, and saved captures keep it.

| Time | From and to |
| --- | --- |
| **Press to picture** | what the player waits to see something happen |
| Device | the press, as the system stamped it, until a frame read it |
| Frame wait | reading it until the first picture that shows it was begun. When the game [answers before the tick](simulation.md#answering-before-the-tick) that is the same frame; without it the press's tick has to run first |
| Drawing | drawing that picture and handing it to the screen |
| **Press to answer** | what the player waits for the server to confirm it |
| Tick wait | the press until the tick that holds it began to run |
| Simulation | running that tick, and any others the frame ran with it |
| Sending | the round trip |
| Server | the rest, until a snapshot of that tick arrived: waiting for the tick's turn on the server, running it and waiting for the next snapshot |

The time in the keyboard or mouse before the system hears it, and the screen's own delay after the picture is handed over, cannot be measured from inside and are not counted.

### Sending the match to other programs

A stream overlay or a statistics page can follow the match. Name the components and resources it may see in the project, on the Network part of the Project settings or with `project_set field=feed value="breach::score, breach::round"`. Nothing is sent until the game is started with `--feed port`, and then only to that port on the same computer (`127.0.0.1`). A shipped game and a dedicated server both take it.

The program listens for web requests there. Each is a `POST /` with JSON:

```json
{"tick":812,"slot":2,"watching":false,"game":{
  "breach::score":[{"id":7,"owner":0,"value":{"kills":3,"team":"blue"}}],
  "breach::round":{"number":4,"time":71.5}}}
```

`id` and `owner` are there for entities with a `net_entity`. An enumeration is sent by name, a whole number of 64 bits as text, an entity as its `id` or `null`, a list as a JSON list, and a map as a list of `{"key":...,"value":...}` in the order of its keys. Packed bytes the engine keeps for itself are left out. A request is sent when something named has changed, at most ten times a second and one at a time; the program should answer it and close. If it is not there, the game tries again each second.

A player's game sends what that player's computer has been told, so hidden enemies are not in it. A watcher is told everything: set `watch_delay` so that a watcher's overlay cannot give a player away.

### Playing in a web browser

A shipped game can run on one computer and be played from a browser on another:

```
Kite.exe --page
lathe: play at http://127.0.0.1:8080/#5f0c6b1d2e...
```

It opens no window and plays no sound itself. It draws each picture at the project's window size, sends it to the page over a WebSocket, with the sound, and takes the page's keys, mouse, touches, pen and typed text as if they came from its own window. `--join`, `--host` and the other options work with it. In the meter, [a press](#where-a-press-goes) is timed from when it reached this computer until the picture is handed to the connection, so the way to and from the page is not in it.

| Option | Does |
| --- | --- |
| `--page [port]` | serves the page, on port 8080 unless told otherwise; 0 picks a free one |
| `--rate n` | draws at most n pictures a second, 60 unless told otherwise and at most 240 |
| `--public` | takes other computers too, not only this one |

- The letters after the `#` are a key made anew at every start. Nobody plays or watches without it, and the browser does not put it in its requests.
- The page that has been open longest plays, and up to seven more watch. When it leaves, its keys are let go and the next one plays.
- A page that cannot reach the game, or finds eight there already, tries again every second. With a wrong key it says so and stops.
- Pictures go out as VP8 video, which sends only what changed. A browser offers its video decoder to pages from this computer and over HTTPS; a page without one gets every picture whole, as a JPEG. The two can watch side by side.
- While little changes the video gets finer picture by picture, so a scene at rest turns sharp even at a low quality.
- A page that misses a picture of the video, or opens later, waits for the next whole one, which comes at most once a second and only when a page needs it.
- A page gets a new picture once it has shown one of the last two, so a slow connection lowers the rate instead of adding delay; the pictures also become coarser until it keeps up.
- Click the picture for sound, which browsers hold back until then. Lock the mouse keeps the pointer inside for games that look around with it, and Esc lets go.
- On a phone, a touch on a text field of the game brings up the phone's own keyboard, and the picture moves up until the field is above it.
- A game can ask for the [phone's place and heading](input.md#where-a-phone-is). The page asks the player first.
- The page is not encrypted. Past a network you trust, put it behind a web server that speaks HTTPS.

The tests `a_page_is_served_and_its_key_opens_the_game`, `a_page_turns_away_whoever_breaks_its_rules`, `what_a_page_sends_becomes_input`, `a_phone_tells_where_it_is_once_its_player_agrees`, `a_phone_faces_where_its_back_or_its_top_points`, `a_text_field_in_use_is_told_to_the_page`, `the_oldest_page_plays_and_the_rest_watch`, `a_page_that_falls_behind_a_video_joins_at_a_whole_picture` and `a_written_jpeg_reads_back_close` cover it, and `a_video_reads_back_as_the_writer_saw_it` checks the video with a reader of its own.

### Asking a web server

Any system but a drawing one can take a `lathe::web` parameter and talk to a web server, for accounts, scores or a list of news:

```
[[lathe::system ( frame )]]
void game::news ( lathe::web net, news_page& page ) {

	if ( page.number == 0 )
		page.number = net.get ( "https://kite.example/news.txt" );

	lathe::web_answer got = net.look ( page.number );

	if ( got.state == lathe::web_state::DONE && got.status == 200 )
		page.take ( got.body, got.size );
}
```

`get ( address )` and `ask ( request )` return at once with a number, or 0 if 256 are held already. `look ( number )` gives the state, and when it is `DONE` the status, the headers as lines, and the body, which stays until `end ( number )`. `FAILED` comes with a `problem` to show. A page that answers 404 is `DONE` with that status.

![A pier at sunset with a panel of harbor notices that came from a web server](../media/web-notices.png)

| Field of `web_request` | Starts as | |
| --- | --- | --- |
| `address` | | `http://` or `https://`, or `ws://` or `wss://` for a socket |
| `method` | `GET` | any other, such as `POST` |
| `headers` | none | lines such as `Authorization: Bearer 12`, one after the other |
| `body`, `size` | none | up to 64 MB |
| `seconds` | 30 | the longest the whole request may take; for a socket, until it is open |
| `most` | 16 MB | the largest answer, or message of a socket, that is taken |
| `trusted` | none | certificates as PEM text to trust instead of the computer's own |

A socket stays open for messages both ways. When its state is `OPEN`, `say ( number, words )` and `send ( number, bytes, size )` send, and `hear ( number, message )` takes the next that has come and returns false when there is none. `end` closes it.

Sixteen run at a time and the others wait their turn. Servers may pack their answers with gzip; the game gets them unpacked, and `most` limits that size too. A request with a `Range` header asks for the bytes as they are. A request follows up to five redirects, never from `https` to `http`, and leaves out `Authorization` and `Cookie` when it is sent to another server.

`https` and `wss` speak TLS 1.3 only, with AES-128-GCM or ChaCha20-Poly1305 over X25519; a server that offers nothing newer than TLS 1.2 is refused. The certificate must be signed, by way of those the server sends, by one the computer trusts: Windows is asked for it, and Linux keeps them in files such as `/etc/ssl/certs/ca-certificates.crt`. Lathe then checks the signatures, dates, names and limits itself. It does not ask whether a certificate was revoked. For a server of one's own, `trusted` takes its certificate and no other.

A key written into a game can be read by whoever has the game, so requests that need a secret belong on a dedicated server. There a system of the tick may use what came back. Running a recording again asks nobody, so a match that depended on an answer differs from the tick in which it came.

### Losing the connection

When a player's connection is lost rather than left, the server keeps their slot for `seat_held` seconds. It sends the event `lathe::net_away` with `away` set, gives their entity an input with nothing pressed, and leaves the rest to the game: a round-based shooter may let the body stand, another may hand it to a bot. Their own game shows the last thing it had with `network.joining` set, and tries again until it is back or the time is over. Back in time, they get the same slot, and `net_away` comes with `away` clear. After that time, or when a player leaves on purpose, the slot is free and `net_peer` says so.

A slot is kept by a random number of 16 bytes the server gives each player when they join. It is lost with the program, so a player who restarts the game joins as a new one.

### Levels a player does not have

A level is a folder under `levels` in the game's folder, which for a project is the one that holds both the project and its module, with a scene of the same name in it: `levels/arena/arena.scene`. Everything only that level uses lies in its folder; what the scene names elsewhere has to be part of the game. `online.host ( port, only_here, password, "arena" )` plays it, and so do `--host --level arena` and `--serve --level arena` of a shipped game and `lathe serve --level arena`. Shipping copies every level.

A server names its level by a SHA-256 hash of its files. A player who has the same files joins as always. One who lacks some comes back with `network.ended` at `NETWORK_END_LEVEL`, and `level_files` and `level_bytes` say how many files are missing and how large they are together. Nothing is sent until the game, having asked the player, calls `online.fetch ( )`:

```
if ( net.ended == lathe::NETWORK_END_LEVEL && agreed )
	online.fetch ( );
```

While the files come in `network.joining` is true and `level_got` counts the bytes. Then the game joins by itself. `online.leave ( )` stops it; files that were complete are kept.

- The client checks each file against its hash before it writes it, and writes only inside the level's own folder. Names that lead elsewhere are refused with the whole level.
- Only scenes, pictures, models, the files that animate them, sounds, fonts and maps are taken, never code: a level can use what the game's own code offers and nothing else.
- A level that came with the game is never changed. When the server's differs from it, joining fails and says so.
- At most four players fetch at once, each at `level_rate`. A level holds up to 1024 files, 256 MB each and 2 GB together.

### Changing the scene of an online game

[`commands::open_scene`](scripting.md#going-to-another-scene) on the server takes the whole game to another scene. Nobody has to join again: slots, rights and connections stay as they are.

- An entity with `stays` comes along on the server, and each player keeps their own copy of it. Give `stays` to the players' entities, or spawn new ones in the next scene.
- Each client opens the scene from its own files when the server's word arrives, before anything new in it is spawned. Entities with `net_entity` come from the server, as they do when joining.
- A player who joins later is told which scene is open and starts there. Watchers with a delay change when the delayed game does.
- Scenes the server opens [beside the first](scripting.md#opening-scenes-beside-each-other) are opened by each client too, from its own files and at the same number of entities per tick, and dropped when the server drops them.
- On a client `open_scene`, `add_scene` and `drop_scene` do nothing and return false, so a system that runs on both sides needs no check of its own.
- The scene has to be part of the game each player has. A client without it leaves with `network.ended` at `NETWORK_END_VERSION`.

### When the host leaves

A game hosted by one of its players ends when that player leaves, unless the project sets `hand_over` to 1. Then the server keeps one other player ready: once that player is in the game, it sends their computer the whole game, and once a second what has changed in it, and tells everyone else where to find it. When the host leaves, that computer starts a server from the newest copy and the others join it, each with the slot and rights they had. When the host stops answering instead, the others first try to reach it again for three seconds. The new host has every right, and the next player is kept ready in turn.

- At most the last second of play is lost, or a few seconds when more changes in a second than the connection to that player carries. Packed, the game has to fit in 1 MB; a larger one is not handed over. The game sees `net_away` for each player until they are back, and `net_peer` for a host who left.
- Only what is in entities, components, resources and events goes on. Anything a module keeps in its own variables is lost.
- The player kept ready is sent the whole game, hidden players included, so leave this off where cheating matters and use a dedicated server.
- The others have to be able to reach that player's computer as they reached the first host's.

### Being sure of the server

Every connection is encrypted, but an address alone does not say who answers there. A dedicated server started with `--identity server.key` keeps a lasting key in that file, which it makes the first time, and prints the public half when it starts. Players put it behind the address:

```
online.join ( "203.0.113.5:27015#3b6a27bcceb6a42d62a3a8d02a6f0d73653215771de243a63ac048a18b59da29" );
```

A server that cannot prove it holds that key is not joined, and `network.ended` is `NETWORK_END_STRANGER`. `--join` takes the same. Whoever has the file can pass for the server, so keep it out of the game's folder.

### Passwords

A server with a password lets in only those who prove they know it. The password itself is never sent: the proof is an HMAC-SHA256 of the keys of this one connection, so it is of no use on another. A wrong one is answered after a second, which slows down guessing. Someone who runs a false server can still try words against a proof that was sent to them, so do not use a password that is used elsewhere.

The host's own player joins through `127.0.0.1` with its own world, so its game is predicted and drawn as a visitor's is and its shots are checked like anyone's. In the editor these calls only say so in the status line; choose how many players to play with beside Play instead. The code is in `src/match`.

## Playing over the network in the editor

Pick `2 players` in the list beside Play (1 to 4), then press Play or Ctrl+P. The scene starts as a server and that many players, each with its own world built from the scene and the game code. The number is kept in the project (`project_set field=players value=2`), so from then on Play alone is enough.

The Game view shows one picture for each player, with its round trip, loss, bytes a second each way and corrections. Click a picture to steer that player. Player 1's world is the one the other views show. Play, pause, step and stop work as in a game for one, and so does swapping new code in, which starts the match again. A networked game cannot be rewound.

To play over a bad connection, `play_network` (Play over the network in the Play menu) takes `clients`, `delay` and `jitter` in milliseconds each way, `loss` from 0 to 1 and `seed`. Nothing leaves the editor: the packets cross an in-process network. `play_status` answers with the server's tick and every player's numbers, over MCP too.

While a networked game plays and the profiler records, each frame keeps the network's numbers and the profiler's network lane shows them for the picked frame: how many clients are in, their average round trip and loss, the bytes the server sent and received since the frame before, the size of its last snapshot and the clients' corrections. Saved profiles keep them.

![A server and two players in the Profiler: the network lane of the picked frame under the main thread, the graphics card and the memory](../media/network-lane.png)

### Reading a shot

The Network view (`view_show view=network`, or `network_page page=hidden` for one of its pages: shots, guesses, events, hidden or connections) lists on its Shots page the newest 256 rays cast with `cast_3d_seen_by` for a player in the networked game being played:

| Column | Meaning |
| --- | --- |
| Tick | when it was fired, to a hundredth of a tick |
| Saw | what it hit in the player's own game, with the others where the player saw them. `(not predicted)` means that the game casts this ray only on the server, so the player's game was asked afterward, from the eye the server used |
| Server hit | what it hit on the server, with the others put back |
| Rewound | how far back the server put them |
| Result | `Agreed`, or why the two differ: the shooter or the target stood somewhere else on the server and by how much, the player saw further back than the server keeps, or the server fired no such shot |

![Two players and the Shots page: each shot, what the player saw, what the server hit, and how far it rewound](../media/network-shots.png)

Click a shot to draw it from above, fired from left to right and centered on its target: the ray, the hit and the bodies nearest to it, once as the player saw them and once as the server did.

| Action | What it does |
| --- | --- |
| `network_shots count=20` | Lists the newest shots, one a line |
| `network_shot tick=812 player=2 order=1` | Picks a shot in the Network view; `order` tells apart the shots of one player in one tick |

### Reading a guess

The Network view's Guesses page compares, tick by tick, what each player's game [predicted](#prediction) of its own entity with what the server answered. It keeps the newest 256 answers of each player and lists the ticks that were guessed wrong; "Right ones too" lists the rest:

| Column | Meaning |
| --- | --- |
| Furthest off | the field furthest from the server's, among those that were further off than prediction lets pass, with the entity's name before it when it is below the player's own |
| Result | how far the correction moved the player and how many ticks were run again, or why there was nothing to compare: the entity had other components or another parent on the server, its animator was elsewhere, or the server was ahead of the player's game |

Click a tick to see every field of it that differed, with what was guessed, what the server had and how far apart they are. Fields close enough to be let pass are dimmed. A field that is wrong again and again is one that a system changes on the server only: let that system run for predicted entities too, or do not predict what depends on it.

| Action | What it does |
| --- | --- |
| `network_guesses count=20 all=false` | Lists the newest ticks guessed wrong, or all of them, one a line |
| `network_guess tick=812 player=2` | Picks a tick in the Network view |

### The connections

The Network view's Connections page has a line for each player: round trip, loss, bytes a second each way, how far behind it [draws the others](#interpolation), corrections, how many entities are [lent](#lending-an-entity-to-a-player) to it, how many bodies it has [ahead](#bodies-that-players-push), how many [cloths and liquids](#cloth-and-liquids) it keeps right and how far off the worst point was, how many of its presses the server left out for breaking an action's `wait` or `alone`, how often its [timing was reported](#input), its [rights](#what-a-player-may-do), and how the connection is encrypted with the first 16 digits of the key the server proved.

![The Connections page while four players play](../media/network-connections.png)

### Recording what each side had

Play > Recordings > Record keeps the server's world of each tick and each player's own, as it was drawn at the start of that tick: the others where the network had them, and the player's own entity, its shots and hits as guessed. Watch the file and switch between the sides in the Game view's bar, and the tick stays the same: what the server had at tick 900 beside what player 2 saw while pressing the buttons of tick 900. A hit that was guessed wrong shows on the player's side only.

## Network simulation

Every connection can run through a simulator that sits between the transport and the socket and acts on what is sent:

| Setting | Meaning |
| --- | --- |
| `delay` | added one-way delay |
| `jitter` | up to this much more or less delay for each packet, so packets cross |
| `loss` | the share of packets dropped |
| `duplicate` | the share sent twice |
| `reorder` | the share held back behind later ones |
| `rate`, `queue_most` | a bandwidth cap in bytes a second, and how much may wait in its queue before packets are dropped |
| `seed` | the random stream; the same seed and the same traffic give the same deliveries at the same times on every system |

Set it on both ends to simulate a path in both directions.