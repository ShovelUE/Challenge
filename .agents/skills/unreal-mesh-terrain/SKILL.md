---
name: unreal-mesh-terrain
description: Use when authoring UE 5.8 Mesh Terrain (Mesh Partition / MegaMesh) via Shovel MCP — the new 3D volumetric terrain system, NOT the classic heightfield landscape. Covers creating terrain, importing a heightmap, converting a static mesh to terrain, assigning a Mesh Partition Definition (MPD) + material, and the non-destructive modifier stack (brush, remesh, tessellate, noise, boolean, mesh-project, texture-patch, spline, spline-remesh, patch, lattice). Triggers on mesh terrain, mesh partition, MegaMesh, 3D terrain sculpt, cave, overhang, remesh modifier, tessellate modifier, boolean modifier, mesh project modifier, texture patch modifier, spline modifier, MPD, mesh partition definition, convert mesh to terrain, import heightmap terrain, sub-priority layer, nanite terrain, world ray hit query PCG.
---

# Unreal Mesh Terrain (Mesh Partition) Workflows

**13 actions** via `meshterrain_query({ action, params })`. Discover: `shovel_discover({ namespace: "meshterrain" })`.

**UE 5.8+ ONLY.** The Mesh Partition engine plugin doesn't exist on 5.7 — on older engines this namespace registers nothing and reports disabled. Distinct subsystem from the classic `ALandscape` heightfield (use `landscape_query` for that). Editor-only; PIE-blocked. World-Partition levels only.

Mesh Terrain = a `MegaMesh` (`AMeshPartition`) edited non-destructively by a stack of **modifiers**. True 3D: caves, overhangs, arbitrary geometry — not just up/down heightfield. Each modifier is its own actor pointed at the terrain; stack order = layer `type` then sub-`priority` (higher applies later). Nanite is disabled while editing and rebuilds on subsequent ticks (fly camera to refresh virtual shadows).

## Prereqs
- Enable engine plugins `Mesh Partition` + `Mesh Terrain Mode`, restart editor.
- Open a World-Partition level; load the region you'll edit.
- Experimental / glitchy — not for shipping projects.

## Workflow: sculpt + material a terrain
1. `create_terrain({ name:"Terrain1", size_x:12800, size_y:12800, vertex_count_x:129, vertex_count_y:129 })` → flat MegaMesh, ~1m/vertex.
2. Material: `create_definition({ save_path:"/Game/MeshTerrain/MPD_Terrain", material:"/Game/…/M_Terrain" })` then `set_terrain_definition({ terrain:"Terrain1", definition:"/Game/MeshTerrain/MPD_Terrain" })`. (Or later `set_definition_material`.)
3. Add detail geometry where needed, then sculpt:
   - `add_modifier({ terrain:"Terrain1", modifier_type:"remesh", location:{x:0,y:0,z:0}, scale:{x:20,y:20,z:20}, params:{ target_edge_length:100 } })` — dynamic denser topology under a big change.
   - `add_modifier({ terrain:"Terrain1", modifier_type:"noise", priority:1, params:{ Intensity:200, FBMOctaves:8 } })`.
4. `rebuild_terrain({ terrain:"Terrain1" })` if a preview looks stale. Verify with a viewport screenshot.

## Actions

### Create / convert
| Action | Key params | Purpose |
|---|---|---|
| `create_terrain` | `name?`, `size_x/size_y` (cm), `vertex_count_x/y`, `definition?`, `location?` ({x,y,z} or [x,y,z]) | Spawn flat MegaMesh (rectangle base layer). The base provider actor is placed at `location` too and labelled `<name>_Base` (`base_actor`). Same for `convert_mesh_to_terrain`. |
| `import_heightmap_terrain` | `heightmap_file` (disk), `size_x/y/z`, `vertex_count_x/y`, `sections_x/y?`, `name?`, `location?` | Build a partitioned terrain from a height image (FHeightmapImporter). Synchronous. `location` [x,y,z] = terrain CENTRE (default origin); importer builds at origin then terrain + section base actors move there. Bases labelled `<name>_Base` (several sections: `<name>_Base_Section_X<i>-Y<j>`). Returns `base_actor` (first), `base_actors[]`, `location`. |
| `convert_mesh_to_terrain` | `static_mesh`, `name?`, `definition?`, `location?` | Turn a static mesh's LOD0 into the terrain base layer — edit any imported mesh (or an exported old landscape) with modifiers. |

### Definition + material
| Action | Key params | Purpose |
|---|---|---|
| `create_definition` | `save_path`, `material?` | New MPD as a copy of `/MeshPartition/DataAssets/MPD_Default` (build variants, per-platform runtime, channel map, preview variant — without these nothing compiles for PIE). `based_on` echoes the template; `warnings[]` if it was missing. |
| `set_terrain_definition` | `terrain?`, `definition` | Assign an MPD to a terrain. |
| `set_definition_material` | `material`, `definition?` / `terrain?` | Set the MPD's Material (reflection — it has no public setter). Refreshes a terrain using it. |

### Modifier stack
| Action | Key params | Purpose |
|---|---|---|
| `add_modifier` | `terrain?`, `modifier_type`, `location?`, `scale?`, `priority?`, `type?`, `static_mesh?`, `params?` | Add + auto-wire a modifier. `params` = per-type UPROPERTY overrides. Host label `<Terrain>_<type>`, then `_2`, `_3`… — the id for `set_modifier_params`/`remove_modifier`. Coverage: boolean/mesh_project = mesh bounds × scale; remesh/tessellate/noise = (±1000,±1000,±5000) cm box × scale. |
| `set_modifier_params` | `modifier`, `params`, `terrain?` | Retune an existing modifier + rebuild. |
| `set_modifier_priority` | `modifier`, `priority?`, `type?` | Reorder within the stack. |
| `remove_modifier` | `modifier`, `terrain?` | Delete (destroys host actor) + rebuild. |
| `list_modifiers` / `list_terrains` | `terrain?` / — | Inspect the stack / all terrains. |
| `rebuild_terrain` | `terrain?` | Force `ForceRebuildAllSections`. |

## Modifier types (`modifier_type`)
`remesh` (form-aware retopo — `target_edge_length`, `RemeshIterations`, `SmoothingStrength`; expensive) · `tessellate` (cheap even subdivide — `TessellationLevel`) · `noise` (`Intensity`, `FBMOctaves`, `FBMLacunarity`, `FBMGain`, `Falloff`) · `boolean` (needs `static_mesh`; `BooleanOp`=Union/Subtract/Trim — carve caves/bridges from real mesh geometry) · `mesh_project` (needs `static_mesh`; projects a mesh's shape onto the terrain) · `texture_patch` (heightmap stamp) · `spline` / `spline_remesh` (raise/lower + retopo along a spline) · `patch` / `instanced_patch` (radial) · `brush` (project sculpt layers) · `lattice` · `instanced_projection`. Params are reflected onto the modifier's UPROPERTYs (snake_case or exact engine names, e.g. `FBMOctaves`).

`remesh` vs `tessellate`: tessellate subdivides evenly (cheap); remesh recomputes topology following the sculpted form (expensive) — add a remesh after an extreme sculpt/boolean so quads aren't stretched. `boolean` vs `mesh_project`: boolean adds the mesh's actual geometry (Subtract carves); mesh_project only displaces existing terrain polys to the mesh's silhouette.

## Painting material layers
Paint by writing weight channels on a `brush` modifier (its params expose the channel write). The MPD defines the channels; the assigned material blends them (auto-slope + painted). See `unreal-materials` for the terrain master material.

## PCG on mesh terrain
Classic-landscape PCG graphs use `Get Landscape Data` — that won't hit a MegaMesh. Swap it for a **World Ray Hit Query** node, or enable the `PCGMeshPartitionInterop` plugin for a **Mesh Partition Query** node (glitchy in early 5.8 — prefer World Ray Hit Query).

## Gotchas
- **UE 5.8 only** — namespace disabled otherwise.
- **World Partition required** — objects outside a loaded region won't appear; load the region first.
- **Nanite rebuild is deferred** — after edits, sections build over ticks; virtual shadows lag → move camera to refresh.
- **`remesh` in remesh mode is the most expensive op** — scope it to the area that needs it (`location`+`scale`).
- **Stack order** = layer `type` first, then sub-`priority` (no drag reorder — use `set_modifier_priority`).
- **`modifier` id** = the host-actor label (e.g. `Terrain1_boolean`, unique, checked first) or component name from `list_modifiers`. Component names repeat per host (`BooleanModifier_0` on every boolean) → a name matching >1 modifier errors `ambiguous` — use the host label.
- **MPD material has no public setter** — `set_definition_material` sets it via reflection.
- **Unknown params** come back in `unknown_params` (not applied) — check exact UPROPERTY spelling there.
