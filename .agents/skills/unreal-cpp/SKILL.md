---
name: unreal-cpp
description: Use when writing or debugging Unreal Engine C++ code via Shovel MCP — engine API lookup, signature verification, include paths, source reading, class hierarchies, config resolution. Triggers on C++, header, include, UCLASS, UFUNCTION, UPROPERTY, Build.cs, linker error.
---

# Unreal C++ Development Workflows

**20 actions** via `source_query()`, **7 config actions** via `config_query()` (6 read + `set_setting`).

```
shovel_discover({ namespace: "source" })
shovel_discover({ namespace: "config" })
```

## Source Actions

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `search_source` | `query` | Find symbols across engine source |
| `read_source` | `symbol` | Read engine source for a symbol |
| `get_class_hierarchy` | `symbol` | Inheritance tree |
| `find_callers` | `symbol` | Who calls this function |
| `find_callees` | `symbol` | What this function calls |
| `find_references` | `symbol` | All references to a symbol |
| `get_module_info` | `symbol` | Module dependencies, build type |
| `get_symbol_context` | `symbol` | Definition + surrounding context |
| `read_file` | `file_path`, `start_line`?(1), `end_line`?(start+199) | Raw source lines. Path: absolute, engine-relative (`Engine/Source/Runtime/...`), or module-relative suffix (`Runtime/Engine/Classes/GameFramework/Actor.h`); `/` or `\` |
| `get_include_path` | `symbol` | Canonical `#include` for a symbol (Public/Classes/Internal includable; Private warns) |
| `get_signature` | `symbol` | Exact overload signature(s) — body-free. `Class::Method` reads that class's own body, so you get THAT class's overloads, never a same-named method elsewhere |
| `check_deprecations` | `symbols` | Batch deprecation status; bare name or `Class::Method`. `status`: `deprecated` / `not_deprecated` / `not_found` |
| `verify_symbols` | `symbols` | Batch pre-flight: `evidence` + include + signature + deprecation per symbol in one call |
| `find_example_usage` | `symbol` | Ranked real call-site examples (±3 context lines), `prefer` engine/project, cursor-paged |
| `suggest_build_cs_deps` | `file_path` | Required Build.cs modules + missing deps for a file (works on uncommitted files) |
| `lint_header` | `file_path` | Regex UHT-gotcha lint of a header (works on UNINDEXED files); findings `{rule_id, line, message, severity}`. `invalid_specifier` checks a static per-macro UHT vocabulary (5.7+5.8 union) — catches `UPROPERTY(Abstract)` (real specifier, wrong macro) as well as typos. Keys inside `meta=(...)` are metadata, never specifiers, and are not checked. Reads no index rows, but the offline CLIs still need an `EngineSource.db` present to start |
| `generate_class_stub` | `parent`, `class_name`, `module` | UCLASS-derived `.h`/`.cpp` stub pair as TEXT (never writes; generated.h last, `<MODULE>_API`) |
| `audit_module_dep_reality` | `module_name` | Declared-vs-used Build.cs deps (reverse check) |
| `trigger_reindex` | -- | Full engine source re-index |
| `trigger_project_reindex` | -- | Incremental project-only re-index |

### Which lookup

| Question | Action |
|---|---|
| "what do I `#include`?" | `get_include_path` — never guess, never grep |
| "what are the args?" | `get_signature` (all overloads). Pass `Class::Method`, not the bare name — the bare name can match another class's method of the same name |
| "is this still current?" | `check_deprecations` |
| all three at once, for a list | `verify_symbols` — one round-trip pre-flight before writing code |
| "show me real calls" | `find_example_usage` — FTS over source lines, so it works for types with no `references` rows |
| "who calls this?" | `find_callers` — the `references` table (`ref_kind=call`); precise, but empty for unreferenced/newly-indexed symbols |
| "will this header survive UHT?" | `lint_header` — pure regex, works on a header you just wrote and never indexed |
| "scaffold a UCLASS" | `generate_class_stub` — returns TEXT, never writes |
| "which modules go in Build.cs?" | `suggest_build_cs_deps` (forward) / `audit_module_dep_reality` (reverse: declared-vs-used) |

## Common Workflows

```
// Find and read an API
source_query({ action: "search_source", params: { query: "ApplyDamage" } })
source_query({ action: "read_source", params: { symbol: "UGameplayStatics::ApplyDamage" } })

// Learn idiomatic usage from Epic's code
source_query({ action: "find_callers", params: { symbol: "UPrimitiveComponent::SetCollisionEnabled" } })

// Resolve config/CVar
config_query({ action: "resolve_setting", params: { file: "DefaultEngine", section: "/Script/Engine.RendererSettings", key: "r.Lumen.TraceMeshSDFs" } })
config_query({ action: "explain_setting", params: { setting: "r.DefaultFeature.AntiAliasing" } })

// Write a Project Setting (CDO + Default*.ini, like the Project Settings UI)
config_query({ action: "set_setting", params: { class: "RendererSettings", property: "bEnableRayTracing", value: true, dry_run: true } })
config_query({ action: "set_setting", params: { class: "GameMapsSettings", properties: { GlobalDefaultGameMode: "/Game/BP_MyGameMode.BP_MyGameMode_C" } } })
```
`set_setting`: `class` (`RendererSettings`/`URendererSettings`/`/Script/Engine.RendererSettings`) or `section`; `property`+`value` or `properties{}`; `post_edit_change` (true); `dry_run`. Only `config` UPROPERTYs. Returns per-property `old_value`/`new_value`/`persist_method`/`restart_required`/`cvar`, `ini_file`, `auto_changed[]` (dependent settings flipped to dodge engine modals: RT → skin-cache shaders; Lumen GI → Lumen reflections + distance fields; rolled back if the write fails). Nothing written → error msg lists `prop: reason`, full result JSON in 2nd content item. `restart_required:true` → restart editor (`editor.restart`).

## Build.cs Gotchas

| Error | Fix |
|-------|-----|
| `LNK2019` for `UDeveloperSettings` | Add `"DeveloperSettings"` module (separate from `Engine`) |
| `LNK2019` for any UE type | Check module with `get_module_info`, add to Build.cs |
| Missing `#include` | Use `search_source` to find correct header -- never guess |
| Template instantiation | Check if type needs `_API` export macro |

## C++ standard — C++23

Write modern C++23. Opt in **per module** in the `.Build.cs` ctor (`ModuleRules.CppStandard` is a nullable override; a plugin has no `*.Target.cs`):

```csharp
CppStandard = CppStandardVersion.Cpp23;
```

**Read the trap below before you set it.** Shovel's own modules deliberately do NOT — they compile at Cpp20; the C++23 rule is about how you write code, and gets no help from the compiler here.

- Without it you get `Cpp20` — `CppStandardVersion.Default` for game/plugin modules (BuildSettingsVersion V4+), `EngineDefault` for engine modules. 5.8 also sets `Minimum = Cpp20` and marks `Cpp14`/`Cpp17` `[Obsolete]` ("code will not compile").
- Project-wide (projects, not plugins): `CppStandard` / `CppStandardEngine` in `*.Target.cs`.
- Emitted flags: clang `-std=c++23`, MSVC `/std:c++23preview` (needs MSVC ≥14.43.34808) else `/std:c++latest`. **`CppStandardVersion.Latest` is not C++23** — it's `-std=c++2c`; don't reach for it.
- UBT calls Cpp23 "Experimental, compiler support is currently limited". The module's variant/PCH name gains `.Cpp23`, so flipping it forces a full rebuild of that module.

### The trap: a standard mismatch turns PCHs OFF

`UEBuildModuleCPP.cs` — module `CppStandard != CppStandardEngine` (test is `!=`, so *newer* trips it too) and `PCHUsage == UseExplicitOrSharedPCHs`:

| `PrivatePCHHeaderFile` | Result |
|---|---|
| set | `NoSharedPCHs` — module keeps its own PCH |
| **not set** | **`NoPCHs` — no PCH at all** |

A PCH must be built in the same environment as the TUs using it, and the engine's shared PCHs are compiled at `CppStandardEngine`. A plugin cannot raise that — it's a `TargetRules` property. So flipping a plugin module to Cpp23 silently drops its PCH, and every identifier the code got implicitly from `EngineSharedPCH.h` (`FJsonObject`, `FJsonValue`, `TCondensedJsonPrintPolicy`, `FAssetData`) / `UnrealEdSharedPCH.h` (`GEditor` via `Editor.h`) becomes undeclared. Measured on Shovel: **648 errors across 211 files in 20 modules**, none of them a C++23 language issue.

If you want Cpp23 on a plugin module, set `PrivatePCHHeaderFile` in the same commit — and fix the implicit includes, since unity builds (on by default) mask the same debt independently.
- Keep UHT-visible declarations (`UCLASS`/`USTRUCT`/`UPROPERTY`/`UFUNCTION` lines and reflected signatures) plain — UHT parses headers with its own parser and is standard-unaware. Modern syntax is free in bodies + non-reflected code.
- Prefer UE types (`TArray`, `TOptional`, `TStringView`, `FString`) over STL in engine-facing/reflected code regardless of standard.

Source: `Engine/Source/Programs/UnrealBuildTool/System/CppCompileEnvironment.cs` (enum), `Platform/Clang/ClangToolChain.cs`, `Platform/Windows/VCToolChain.cs`, `Configuration/Rules/ModuleRules.cs`.

## UE 5.7 Notes

- `FSkinWeightInfo`: `uint16` for `InfluenceWeights` (not uint8), `FBoneIndexType` for bones
- `CreatePackage` with same path returns existing in-memory package -- use unique names
- Live Coding (`trigger_build`): `.cpp` body changes only -- header/new-file changes require UBT (use the `build.run` MCP tool, not `Build.sh`) + editor restart
- **Unattended-mode flags differ.** `FApp::IsUnattended()` parses `-UNATTENDED` once at startup, can't toggle. `GIsRunningUnattendedScript` (`Misc/CoreMiscDefines.h`) is runtime-toggleable bool. MCP dispatcher flips the latter per-handler call (`Monolith::Diagnostics::FScopedUnattendedScript` in `MonolithToolRegistry.cpp`), so `FMessageDialog::Open` inside a handler short-circuits to default. For MCP-driven asset utilities, gate "attended?" on `GIsRunningUnattendedScript || FApp::IsUnattended()`, not `FApp::IsUnattended()` alone.

## Authoring C++ for MCP reflection

Custom `AActor`/`UActorComponent`/`UDataAsset` drivable from typed MCP actions (no `python_query` fallback) — dispatcher uses UE reflection. Three rules cover 95% of "why doesn't MCP see my method/field":

| Want to call from… | C++ requirement |
|---|---|
| `mesh.call_actor_function` | `public:` + `UFUNCTION(BlueprintCallable, ...)`. Dispatcher rejects without `FUNC_BlueprintCallable` (K2_-prefixed fallback for engine-style overrides). Private methods invisible to MCP. |
| `editor.set_actor_uproperties` / `mesh.spawn_actor properties:{}` | `UPROPERTY(EditAnywhere, BlueprintReadWrite)` — write via `FProperty` reflection. `VisibleAnywhere`/`BlueprintReadOnly` blocks write. |
| `editor.create_data_asset` / `editor.set_asset_properties` | Same `UPROPERTY` rule. `TArray<FTransform>`/`TArray<FText>` round-trip; USTRUCT-vs-`set_editor_property` quirks (FInputTag, FKey, FGameplayTag) in `MonolithPropertyWriter.h`. |

```cpp
// drivable from MCP -- yes
UCLASS()
class MEDIEVALGUILD_API AMGFireLight : public AActor {
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Fire")
    void IgniteAt(FVector Location);                 // mesh.call_actor_function ✓

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fire")
    FLinearColor FireColor;                          // set_actor_uproperties ✓
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fire")
    float FlickerAmplitude = 90.f;                   // spawn_actor properties:{} ✓
};

// invisible to MCP -- no
private:
    void Ignite();                                   // not BlueprintCallable
    UPROPERTY(VisibleAnywhere) float Internal;       // not BlueprintReadWrite
```

**Verify exposure landed** after Live Coding/UBT, before scripting:

```
editor_query({ action: "list_actor_functions", params: { actor_name: "MyActor_0", flags: ["BlueprintCallable"] } })
```

Empty = `UFUNCTION` didn't take, method is private, or wrong actor class. Consumer side: the `unreal-mesh` skill (`call_actor_function`) and `unreal-debugging` skill (`list_actor_functions`).

### Designer-friendly actor checklist

- `UCLASS(meta=(PrioritizeCategories="Fire Light"))` — your categories on top of the Details panel.
- `/** doc comment */` above each `UPROPERTY`/`UFUNCTION` = editor tooltip. Add `meta=(ClampMin, ClampMax, UIMin, UIMax, Units="cm")`.
- Editor-only helpers: `#if WITH_EDITORONLY_DATA UPROPERTY() TObjectPtr<UArrowComponent> Arrow; #endif`, create in ctor under `#if WITH_EDITORONLY_DATA` (`CreateEditorOnlyDefaultSubobject<UArrowComponent>`), `bIsEditorOnly` hides it in game.
- Per-instance look: `OnConstruction(const FTransform&)` → `UMaterialInstanceDynamic::Create(Base, this)` + `SetVectorParameterValue("Color", RandomColor)`; seed from a `UPROPERTY` so it's stable between reconstructs.
- Sane defaults in-class (`float Speed = 600.f;`), `EditAnywhere` for tuning, `VisibleAnywhere` for components.
- First C++ class in a **Blueprint-only** project: Tools → New C++ Class in the editor does it all. By hand: `Source/<Proj>/<Proj>.Build.cs` + module `.h/.cpp` (`IMPLEMENT_PRIMARY_GAME_MODULE`), `Source/<Proj>.Target.cs` + `<Proj>Editor.Target.cs`, `"Modules":[{"Name":"<Proj>","Type":"Runtime","LoadingPhase":"Default"}]` in the `.uproject` → regenerate project files → UBT build `<Proj>Editor` with the editor **closed** → relaunch. Live Coding can't add the first module.
- BP vs C++: small/tuning/level glue → Blueprint (`unreal-blueprints` `build_blueprint_from_spec`); complex/hot-path/editor-closed → C++ + `build.run`.

## Rules

- **Never guess** `#include` paths or signatures — verify with `source_query`
- Search action is `search_source` (not `search`)
- Source index: engine Runtime/Editor/Developer + plugins + shaders (1M+ symbols)
- `find_callers` for idiomatic usage; `get_symbol_context` for quick definition
- `config_query("explain_setting")` before changing unfamiliar CVars
- `check_deprecations` needs one full `source.trigger_reindex` for engine rows; before that it returns `index_state: "empty"` — not a clean bill
- `check_deprecations` `status: "not_found"` = index can't confirm symbol exists — NOT a clean bill (`deprecated` is false there too; read `status`). `matched_by: "name"` = some symbol of that name is deprecated, class unverified; `deprecated_symbol` names it when known. `matched_by: "qualified"` = exactly that `Class::Method`
- `find_callers` / `find_callees` / `find_references` take `Class::Method`; narrowed to that class when it has a row, else all same-named symbols
- A `NOTE: index was built by an older parser` line (or `index_stale: true`) means run `source.trigger_reindex` **for that engine** — each engine version has its own index, so 5.7 being current says nothing about 5.8. Until then a NOT FOUND may just be an unindexed type
- Non-existent: `get_function_signature`, `get_deprecation_warnings`

### `verify_symbols` evidence states

`evidence` is three-valued; `exists` is true only for `confirmed`.

| `evidence` | Means | Do |
|---|---|---|
| `confirmed` | the symbol itself was found (qualified row, class-body declaration, or out-of-line definition) | use the `signature` |
| `class_only` | the CLASS is real, the method is not declared in it and has no definition anywhere indexed | treat as a likely typo/hallucinated method — **no signature is reported**, by design |
| `not_found` | neither the symbol nor its class resolves | wrong name entirely |

`class_only` also shows up when the class itself was missed by the indexer, so it means "cannot confirm", not "definitely absent".

While the source indexer is still running (fresh editor launch, `trigger_reindex`), `verify_symbols` adds `index_state:"indexing"` and `read_source` / `get_signature` / `find_references` misses say so in the error — retry after indexing instead of trusting `not_found`. An `index_stale` warning (parser v<4: no UCLASS/USTRUCT member rows, no out-of-line `.cpp` definitions or their call refs) means run `source.trigger_reindex` once.

## cppreflect_query (v0.17)

`cppreflect_query` (6 actions) reads UHT reflection — UCLASS/UPROPERTY/UFUNCTION specifiers, asset-graph joins. Complements `source_query` (raw symbols). Full Reflection-Intelligence surface: see unreal-project-search.
