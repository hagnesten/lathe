# Sharing a scene

Several editors can work on one scene at the same time. One of them, the host, shares it. The others see its changes as they are made, and it sees theirs. Nothing listens until someone shares, and there are no accounts.

![A guest's editor following the host's tool while it builds: Stop Following on the host's row, what the tool did below, and the entity the host selected marked in the Hierarchy](../media/sharing-view.png)

## Sharing and joining

1. The host opens the Sharing view (Window > Show view: Sharing) and picks who can reach it: editors on this computer, anyone who can reach its address, or anyone through the project's [relay](networking.md#sharing-a-game-by-a-code). The view shows an invitation such as `KWPT-93XH/4TQ7-M2WD-R8NC` with a Copy button.
2. Everyone else opens the same project, puts the invitation in their Sharing view and picks Join.
3. The host sees who asks and picks Let Edit, Let Watch or Refuse. Until then the guest gets nothing but the answer.

The same things are actions: `share_start`, `share_join`, `share_allow`, `share_remove`, `share_look`, `share_follow`, `share_stop` and `share_status`.

The first part of the invitation is where the host is. The second part is a secret that is never sent. Both ends prove that they know it with an HMAC-SHA256 over the keys of the connection, so a relay or anyone between them can neither join nor pretend to be the host. Everything after that is encrypted.

The host's scene opens in the guest's project under the same file name, and both editors save it as usual. Pictures, models and code are not sent; keep those the same with git.

## Working together

- **Changes** are the journal's steps. Your own appear at once. The host puts everyone's in one order, and each editor ends with the same scene.
- **Two people at one entity.** Values are kept apart: if one sets a light's color and the other its range at the same moment, both hold. If both set the same value, the later one to reach the host wins. A change that no longer fits, such as putting an entity under one that has just been destroyed, is taken back where it was made.
- **While you drag** something, the others' changes wait until you let go.
- **Undo** takes back your own last step, whatever the others have done since. Values that someone has changed after you are left alone. The History view lists everyone's steps with their names.
- **Seeing each other.** The Hierarchy shows who has selected what. Look beside a name in the Sharing view moves your view to where that person looks, and Follow keeps it there as the person moves about, until Stop Following. You can look elsewhere meanwhile; your view goes back when the person moves on.
- Every two seconds in which something changed, the host sends a hash of the scene. An editor whose own differs asks for the whole scene again.
- When the host stops, or you leave, you keep the scene as it is, with its history.

A shared scene takes at most 16 guests and 64 MB of scene text.

## AI tools in a shared scene

`lathe --mcp --project <file> --join <invitation>` joins a shared scene instead of saving to a file of its own. Its changes appear in every open editor as they are made, under the name of the program that made them, and the host can take away its right to edit like anyone else's. Share with This Computer to work beside a tool on your own.

`--join here` needs no invitation: it finds the scene that an editor on this computer shares with This Computer from the same project folder. Set a tool up once with `lathe --mcp --project <file> --join here`, and it asks to join when it starts; once you pick Let Edit it works in your open scene. With nothing shared at that moment it works on the scene file, and `share_join invitation=here` joins later. The invitation waits in the project's `.lathe/shared`, which Git leaves out, until sharing stops.

A tool has no view, so Look and Follow select and frame the entity it changed last. Follow it to watch a level being built.

The lower half of the Sharing view lists each call of everyone's tools: which program, for whom, the tool, its arguments in short and what it answered. Values that look like secrets and paths on someone's disk are left out ([mcp.md](mcp.md#who-did-what)).

The code is in `src/workshop/sharing` (the messages in `words`, the session in `session`, the actions in `orders`), and the merging of values in `src/workshop/merging`. The tests are in `sharing_tests`; `editors_far_apart_end_with_the_same_scene` makes 600 random changes from three editors over a slow and lossy network.