---
name: unreal-gameplay-tags
description: Use when working with Unreal gameplay tags via Shovel MCP — finding which assets use a tag, listing the tags an asset uses, browsing the tag tree and its declaring sources, auditing unused and broken tags, and declaring, commenting, renaming, moving or removing ini tags. Works with GAS turned off. Triggers on gameplay tag, FGameplayTag, tag container, GameplayTagList, DefaultGameplayTags.ini, Config/Tags, tag redirect, unused tags, broken tags, rename tag, native tag, UE_DEFINE_GAMEPLAY_TAG, who uses this tag.
---

# Unreal Gameplay Tag Workflows

**14 actions** via `gameplay_tags_query({ action, params })` (13 + `ping`). Discover: `shovel_discover({ namespace: "gameplay_tags" })`. Toggle: Project Settings → Plugins → Shovel → `bEnableGameplayTags` (independent of `bEnableGAS`). Source: `Source/MonolithGameplayTags/`.

References come from the live Asset Registry `SearchableName` graph — same data the editor uses for "Cannot delete tag, still referenced by". No reindex needed, but only **saved** assets are seen, and a reference names a package, not the object inside it.

## Action Reference

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `find_references` | `tag`, `include_children`?, `limit`? | Packages using a tag (asset name + class per row). Refs are recorded against the exact tag → pass `include_children` for a subtree |
| `get_asset_tags` | `asset_path` | Tags one package references, nested objects included (package or object path) |
| `list` | `prefix`?, `limit`? | Tags with parent, child count, declaring sources, dev comment |
| `get_tag_info` | `tag` | One tag: sources, children, direct vs subtree ref counts |
| `find_unused` | `prefix`?, `scan_source`?, `limit`? | Tags no asset, project C++ literal or project config uses. `branch_root` marks where a dead branch starts; native tags listed apart |
| `find_broken` | `path_prefix`?, `limit`? | Assets referencing tags that no longer exist; redirected ones reported apart |
| `list_sources` | — | Declaring sources: ini, restricted ini, DataTable, native |
| `add_source` | `name` | New `Config/Tags/<name>.ini` |
| `add` | `tags`, `comment`?, `source`?, `restricted`?, `allow_non_restricted_children`? | Declare tags; invalid names come back with engine reason + suggested fix |
| `update` | `tag`, `comment`?, `allow_non_restricted_children`? | Edit a declaration. Errors if the ini can't be written (read-only / not checked out) |
| `remove` | `tags`, `dry_run`? | Delete; refused while assets, C++ literals or config still use the tag |
| `rename` | `old_tag`, `new_tag`, `rename_children`?, `dry_run`? | Rename + write `GameplayTagRedirect`; lists what still spells the old name |
| `move` | `tags`, `target_source` | Move declarations between ini sources |

`tags` accepts an array or a single string.

## Workflows

**Who uses this tag?** `find_references` with `include_children: true` for a parent tag. Then `blueprint_query` / `level_sequence_query` on the returned packages to find the node or property.

**Clean up dead tags.** `find_unused` → delete the `branch_root` rows with `remove` (`dry_run: true` first). A tag only built at runtime from strings has no literal to find — check before deleting.

**Rename safely.** `rename` with `dry_run: true` shows every asset, C++ literal and config setting holding the old name. Assets load through the redirect until resaved; C++ and config need hand edits. Restart the editor afterwards.

**Add tags in the right file.** `list_sources` to pick an ini, then `add` with `source`. Without `source`, tags go to `DefaultGameplayTags.ini` (or the developer tag file when Project Settings sets one).

## vs `gas_query` tag actions

| Need | Use |
|---|---|
| Who references a tag, unused/broken audit, safe delete | `gameplay_tags` (registry graph + C++/config evidence, branch roots, broken refs). `gas.search_tag_usage` reads the same graph but assets only |
| Rewrite tag values **inside** GAS assets (GE/GA containers) | `gas.rename_tag` |
| Scaffold hierarchy, naming audit, export/import hierarchy | `gas.scaffold_tag_hierarchy`, `gas.audit_tag_naming`, `gas.export_tag_hierarchy` / `import_tag_hierarchy` |
| Nested tree view | `gas.get_tag_hierarchy` (flat list: `gameplay_tags.list`) |

`gas.*` tag actions only exist with GAS enabled.

## Gotchas

- Native tags (`UE_DEFINE_GAMEPLAY_TAG`, `AddNativeGameplayTag`) and DataTable tags can't be changed via ini; write actions refuse them and say where to edit.
- Spaces are legal in tag names; invalid chars are a per-project setting (`InvalidTagCharacters`). Leading/trailing period always invalid.
- After a rename, looking up the old name returns the new tag (redirects followed).
- Write actions check the ini out through source control when that's enabled. Namespace is annotated destructive.
- Unsaved asset edits are invisible to reference queries — save first.
