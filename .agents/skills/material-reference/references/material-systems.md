# Material Systems (UE 5.8)

Architecture reference: master materials, instances, MPCs, function libraries, layers, branching. For shader cost see `material-performance.md`; for Custom node HLSL see `hlsl-custom-node-guide.md`.

## Master material + instances

One `UMaterial` (master) compiles the shader graph → shader permutations. Every derived `UMaterialInstance` reuses that compiled shader and only overrides exposed parameters. **Prefer instances over new masters** — a new master = new base pass compile, new permutation set, more shader memory, more PSO cache. New master only when you genuinely need new graph topology (new nodes/wiring), not new values.

- Expose params on the master: Scalar/Vector/Texture/StaticBool params, `Static Switch`.
- Group + sort priority on params → tidy instance editor.
- Instances form a chain: `Master → Instance → Instance …`. Child overrides parent; unoverridden values inherit.
- Instances CANNOT add nodes or change graph. Value/texture/switch overrides only.

| Concept | Class | Notes |
|---|---|---|
| Master | `UMaterial` | Owns graph + compiled shaders |
| Instance base | `UMaterialInstance` | Abstract parent of MIC/MID |
| Interface handle | `UMaterialInterface` | Common base; APIs take this |

## MIC vs MID

Two concrete instance types, both `: public UMaterialInstance`.

| | MIC — `UMaterialInstanceConstant` | MID — `UMaterialInstanceDynamic` |
|---|---|---|
| Nature | Asset on disk (editor-authored) | Runtime object, transient |
| Mutable at runtime | No — baked at cook | Yes — `SetScalar/Vector/TextureParameterValue` |
| Created by | `.uasset` (Material Instance) | `UMaterialInstanceDynamic::Create(Parent, Outer, Name=NAME_None)` |
| Cost | Free — shares parent shader, no per-frame state | Per-instance uniform buffer; **breaks draw-call batching/instancing** |
| Use for | Static variants (skins, tints authored once) | Values that animate/respond at runtime |

MID param writes go into that instance's uniform expression set — cheap to set, but each unique MID is its own draw. **Prefer Custom Primitive Data (CPD) over DMI** when the only goal is per-instance values feeding a shared material: CPD stays on one material → keeps batching/instancing intact; DMIs each become a separate draw call. Reach for MID only when you need it as a full material object (swapping textures, driving things CPD floats can't carry).

Create MID: `UMaterialInstanceDynamic::Create(ParentMaterial, InOuter)` then assign to the component (`SetMaterial` / `CreateDynamicMaterialInstance`). Parent may be a master OR a MIC.

## MPC — Material Parameter Collection

`UMaterialParameterCollection : public UObject`. Global scalar/vector param bank in one uniform buffer; set once from code/BP, read by many materials. Good for time-of-day, team color, global wetness, player position.

- Layout: two arrays — `ScalarParameters` (float) and `VectorParameters` (float4). Vectors pack 4 floats each; a lone scalar still consumes a slot in the packed buffer, so group related values.
- Set at runtime: `UKismetMaterialLibrary::SetScalarParameterValue / SetVectorParameterValue(World, Collection, Name, Value)`. Editing values at runtime is cheap; adding/removing params triggers recompile of dependent materials.
- **Hard limit: a single material may reference at most 2 Material Parameter Collections.** Engine-enforced — source constant `MaxNumParameterCollectionsPerMaterial == 2` (`static_assert`), translator errors: *"A material may only reference 2 different collections."* Design your collections so any one material needs ≤2. Split by domain (e.g. one "Global/Weather" + one "GameplayTeam") rather than sprinkling many.
- MPC lookups are cheap uniform reads — cheaper than texture samples. But the 2-per-material ceiling means you can't treat them as unlimited config.

## Material function libraries (MF / MFI)

Reusable graph fragments. Author once, call from many materials via `Material Function Call` node.

| Concept | Class | Notes |
|---|---|---|
| Function interface (base) | `UMaterialFunctionInterface : public UObject` | Common base for all below |
| Function | `UMaterialFunction : public UMaterialFunctionInterface` | The reusable graph asset (MF) |
| Function instance | `UMaterialFunctionInstance : public UMaterialFunctionInterface` | MFI — parameterized override of an MF, like a material instance but for a function |

- MF = shared logic (noise, triplanar, blend). Inputs via `FunctionInput`, outputs via `FunctionOutput`.
- MFI lets you preset an MF's exposed params without duplicating the graph.
- Inlined at compile — a function call is NOT a runtime call; it expands into the caller's shader. So MF cost = its node cost, counted per call site.
- Set "Expose to Library" + category so it shows in the palette.

## Material layers & blends

Layered material system = stack of material-attribute layers combined by blend functions, hosted on the master via the `Material Attribute Layers` node.

| Concept | Class | Role |
|---|---|---|
| Layer stack node | `UMaterialExpressionMaterialAttributeLayers : public UMaterialExpression` | Hosts the layer/blend arrays; wire its output to material attributes |
| Layer asset | `UMaterialFunctionMaterialLayer : public UMaterialFunction` | One layer (outputs Material Attributes) |
| Layer instance | `UMaterialFunctionMaterialLayerInstance : public UMaterialFunctionInstance` | Parameterized layer |
| Blend asset | `UMaterialFunctionMaterialLayerBlend : public UMaterialFunction` | Combines layer below + above |
| Blend instance | `UMaterialFunctionMaterialLayerBlendInstance : public UMaterialFunctionInstance` | Parameterized blend |

- Master must output/route `Material Attributes` (Use Material Attributes) for layers to apply.
- Instances can add/reorder/swap layers + blends without touching the master graph — the flexible authoring win.
- Each layer + blend expands into the shader → costs stack. Watch instruction count + samplers (see `material-performance.md`). Layers are convenience, not free.

## Static vs dynamic branch

| | Static switch | Dynamic branch (`if` / lerp) |
|---|---|---|
| Node | `UMaterialExpressionStaticSwitchParameter` (StaticBool param) | runtime `If`, `lerp`, math on a scalar |
| Resolved | At compile — dead branch removed | Every pixel — both sides may execute |
| Cost | Zero runtime; the unused path is gone | Pays for the branch/both paths |
| Downside | **Doubles shader permutations per switch** | No permutation blowup |
| Override | Per material instance (recompiles that variant) | Per param value (no recompile) |

- Static switch when the choice is fixed per-instance (feature on/off) and you want the cheapest shader.
- **Each static switch doubles the permutation count.** Keep **≤ ~6 static switches per master material** (2^6 = 64 variants) — beyond that, compile time, cook time, and shader memory explode.
- Dynamic branch when the value changes at runtime or the permutation cost isn't worth it.
- StaticBool feeding a switch = static; a Scalar param feeding `If` = dynamic.

## Debugging checklist

- **Instance value ignored?** Param not exposed on master, or overridden higher in the instance chain, or name mismatch (params match by name). Confirm the checkbox is ticked in the instance.
- **MID change does nothing?** Component still points at the master/MIC, not the created MID. Re-assign after `Create`. Ensure you kept a reference (transient MID gets GC'd if unrooted).
- **"Material may only reference 2 different collections" compile error** → you exceeded `MaxNumParameterCollectionsPerMaterial` (2). Consolidate MPCs or move some values into params/CPD.
- **Every actor a separate draw call** → you spawned per-actor DMIs. Switch to CPD if values are just per-instance floats; keep one shared material.
- **Shader compile / cook is slow, huge permutation count** → too many static switches. Count them; collapse rarely-toggled ones to dynamic branches, cut to ≤6.
- **Layer edit not showing** → master isn't set to Use Material Attributes, or the layer output isn't routed; verify the `MaterialAttributeLayers` node feeds the result.
- **MF edit didn't propagate** → save the MF asset; callers recompile on function change, dirty then recompile if stale.
- **Runtime MPC set has no effect** → wrong World context, or you set it on the collection before params exist; verify param name + type (scalar vs vector slot).
- **Wrong branch runs at runtime** → static switch is baked per instance; if you need per-frame toggling you need a dynamic branch, not a static switch.
- **Instance chain confusion** → dump effective values; remember child overrides parent and unoverridden inherit downward.
