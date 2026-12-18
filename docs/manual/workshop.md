# The editor

`src/workshop` is Lathe's editor. It is being built in stage 3; the design is in [design/workshop.md](../design/workshop.md). This page covers the parts that exist.

## The journal

Every change the editor makes to a document goes through the journal (`src/workshop/journal`), so every change can be undone, redone, saved and, later, sent to collaborators. A document is one scene in a world with its scene set.

| Call | Records |
| --- | --- |
| `journal_create ( doc )` | A new entity in the document's scene, with a new stable id; returns the id |
| `journal_destroy ( doc, id )` | Removes an entity; one with children is refused until they are moved or destroyed |
| `journal_set ( doc, id, "health.amount", "2.5" )` | Sets a field, adding its component if needed. Values are written as in scene files: numbers, `true`, quoted text, `@id` links |
| `journal_add ( doc, id, "label" )`, `journal_remove ( doc, id, "label" )` | Adds a component with its defaults, or removes one |
| `journal_move ( doc, id, parent, order )` | Moves an entity under another, or to the top with parent 0; moving an entity under itself or its own child is refused |

Each change is an operation holding the entity's id, the component's name, and the component or whole entity before and after, written as scene lines. Undoing applies the before lines, redoing the after lines, so links, texts and buffers come back exactly, and hierarchy lists are rebuilt.

`journal_begin ( doc, title, actor )` and `journal_end ( doc )` group changes into one step: a drag that sets a field a hundred times is one step with one operation, the first value before and the last after. Outside a group, each change is a step of its own, titled after what it did. `journal_cancel ( doc )` undoes an open group and records nothing.

`journal_undo` and `journal_redo` move through the steps. `journal_saved` marks the saved point; `journal_dirty` is true whenever the document is elsewhere. A new change after undoing past the saved point drops the redo steps and the saved state can no longer be reached, so the document stays dirty until it is saved again.

A change that cannot be made (an unknown entity, type or field, a value of the wrong kind) is refused with the reason in `doc.problem`, and leaves the document exactly as it was.

## Tests

`journal_undoes_and_redoes_every_change`, `journal_groups_a_drag_into_one_step`, `journal_tracks_the_saved_point`, `journal_refuses_bad_changes`.