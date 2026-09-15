---
name: unreal-level-sequences
description: Use when inspecting Unreal Level Sequences via Shovel MCP — listing every binding inside a sequence (legacy Possessables/Spawnables and UE 5.7 UMovieSceneCustomBinding subclasses like MovieSceneSpawnableActorBinding), reading Director Blueprint functions and variables when a Director is present, walking event-track bindings, and reverse-looking-up which sections fire a given director function across the project. Triggers on level sequence, sequencer, cinematic, possessable, spawnable, custom binding, MovieSceneSpawnableActorBinding, BindingReferences, director blueprint, event track, FMovieSceneEvent.
---

# Unreal Level Sequence Workflows

**8 actions** via `level_sequence_query()` — 7 inspection plus `ping`. Discover: `shovel_discover({ namespace: "level_sequence" })`.

Indexes **every** Level Sequence (including no-Director). Binding classified via both legacy `UMovieScene` (`FMovieScenePossessable`/`FMovieSceneSpawnable`) and UE 5.7 `UMovieSceneSequence::GetBindingReferences()` — modern custom bindings (`MovieSceneSpawnableActorBinding`, `MovieSceneReplaceableActorBinding`) report `spawnable`/`replaceable` instead of upgrade-stub `possessable`. Director BP introspection adds: own functions (incl. synthetic `SequenceEvent__ENTRYPOINT<DirBP>_N` UFunctions for "Quick Bind"), variables, event-track wiring.

## Key Parameters

- `asset_path` — full Level Sequence object path (e.g. `/Game/Cinematics/LS_Intro.LS_Intro`); matches `ULevelSequence::GetPathName()`
- `asset_path_filter` — optional glob (`*` and `?`) for `list_directors` and `find_director_function_callers`; converted to SQL `LIKE`
- `kind` (on `list_director_functions`) — `user` / `custom_event` / `sequencer_endpoint` / `event` (alias for the latter two) / `all`
- `kind` (on `list_bindings`) — `possessable` / `spawnable` / `replaceable` / `custom` / `all`
- `function_name` — exact, case-sensitive name for `find_director_function_callers`

## Action Reference

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `list_bindings` | `asset_path`, `kind`? | Every binding inside one LS (one row per `Guid×BindingIndex`), regardless of event-track presence. Each row carries `name`, `kind`, `bound_class`, `custom_binding_class` (e.g. `MovieSceneSpawnableActorBinding`) and `custom_binding_pretty` when a `UMovieSceneCustomBinding` is attached, plus `track_count` and a `kind_counts` breakdown |
| `list_directors` | `asset_path_filter`? | All LSes with a Director BP, ordered by path. Each row: `ls_path`, `director_bp_name`, `function_count`, `variable_count` |
| `get_director_info` | `asset_path` | One Director's summary: `function_breakdown` grouped by kind, `variable_count`, `event_bindings.{total,resolved}`, sample of up to 10 functions ordered user → custom_event → sequencer_endpoint |
| `list_director_functions` | `asset_path`, `kind`? | Director's own functions with parsed signatures. Inherited base-class methods and compiler-generated `ExecuteUbergraph*` are not indexed (own-only, matches `blueprint_query` convention) |
| `list_director_variables` | `asset_path` | Director's own variables (name + K2-formatted type) in declaration order |
| `list_event_bindings` | `asset_path` | All event-track entries grouped by binding GUID. Each binding shows kind (now correctly `spawnable` / `replaceable` for UE 5.7 custom bindings), bound class, and an array of sections (`trigger` / `repeater`) with the Director function each fires (resolved name + kind + signature when matched) |
| `find_director_function_callers` | `function_name`, `asset_path_filter`? | Cross-sequence reverse lookup. Returns every event-track section across the project that fires the named function, with LS path and binding context (binding GUID/name/kind/bound class, section kind, resolved bool) |

## Common Workflows

### "What's inside this Level Sequence?"
```
level_sequence_query({ action: "list_bindings", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro" } })
```
Spot modern UE 5.7 spawnables by their `custom_binding_class` (`MovieSceneSpawnableActorBinding` etc.) and the `kind_counts` breakdown.

### "Just the spawnables, please"
```
level_sequence_query({ action: "list_bindings", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro", kind: "spawnable" } })
```

### "Which sequences in module X have a Director?"
```
level_sequence_query({ action: "list_directors", params: { asset_path_filter: "/Game/Cinematics/*" } })
```

### "What does this LS Director do?"
```
level_sequence_query({ action: "get_director_info", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro" } })
level_sequence_query({ action: "list_director_functions", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro", kind: "user" } })
level_sequence_query({ action: "list_director_variables", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro" } })
```

### "Which actor in the level fires which Director function in this LS?"
```
level_sequence_query({ action: "list_event_bindings", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro" } })
```
Returns event-bound bindings grouped by GUID — for each Possessable / Spawnable / master track, see all event-track sections and the Director function each fires.

### "Where else is this Director function called from?"
```
level_sequence_query({ action: "find_director_function_callers", params: { function_name: "OnPlayerEntered" } })
level_sequence_query({ action: "find_director_function_callers", params: { function_name: "SequenceEvent__ENTRYPOINTLS_Intro_DirectorBP_0", asset_path_filter: "/Game/Cinematics/*" } })
```

### Combine with `blueprint_query` for full graph introspection
The Director Blueprint is also a regular `UBlueprint` accessible via `blueprint_query` using `subobject:` syntax:
```
blueprint_query({ action: "get_blueprint_info", params: { asset_path: "/Game/Cinematics/LS_Intro.LS_Intro:LS_Intro_DirectorBP" } })
blueprint_query({ action: "get_graph_summary", params: { asset_path: "...:LS_Intro_DirectorBP", graph_name: "Sequencer Events" } })
```
`level_sequence_query` covers Sequencer-side metadata (bindings, event-track structure); `blueprint_query` covers BP graph-level details.

## Rules

- **Read-only namespace.** Inspection only, no write actions in MVP.
- **Strict path.** Full object path from `ULevelSequence::GetPathName()` (`/Module/.../File.File`), not just `/Module/.../File`. Errors hint.
- **`list_bindings` ≠ `list_event_bindings`.** `list_bindings` = full binding inventory regardless of event tracks. `list_event_bindings` filters to event-bound + joins Director functions.
- **UE 5.7 binding kinds.** `UMovieSceneSpawnableBindingBase` → `spawnable`; `UMovieSceneReplaceableBindingBase` → `replaceable`; other `UMovieSceneCustomBinding` → `custom`; plain possessables → `possessable`. `custom_binding_class` carries exact UCLASS name when present.
- **`function_name` exact + case-sensitive.** `Start` won't match `start_event`.
- **Glob:** `*` → `%`, `?` → `_`. Single quotes escaped auto.
- **`kind` for functions:** `event` aliases both `custom_event` (graph `K2Node_CustomEvent`) and `sequencer_endpoint` (`SequenceEvent__ENTRYPOINT*`). Use precise values to distinguish.
- **`fires_function_id` may be NULL** when `fires_function_name` set — empty trigger sections (no keyframes) + rare cross-Director calls. Check `resolved` in `find_director_function_callers`.
- **`function_count` includes synthetics** — user fns + CustomEvents + Sequencer endpoints. `list_director_functions` w/ `kind` to slice.
- **Inherited base-class API NOT indexed.** `ULevelSequenceDirector::OnCreated`, `GetBoundActor`, `GetCurrentTime` don't show — matches `blueprint_query.get_functions` convention.
