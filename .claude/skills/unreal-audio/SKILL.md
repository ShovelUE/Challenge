---
name: unreal-audio
description: Use when creating, editing, or inspecting Unreal Engine audio assets via Shovel MCP. Covers Sound Cues, MetaSounds, attenuation, sound classes, submixes, batch ops, and templates. Triggers on audio, sound, metasound, sound cue, attenuation, submix, reverb.
---

# Unreal Audio Workflows

**98 audio actions** via `audio_query()` (37 of them MetaSound, gated on `WITH_METASOUND`). Discover first: `shovel_discover({ namespace: "audio" })`

## Key Parameters

- `asset_path` -- audio asset path (e.g. `/Game/Audio/SA_MyAttenuation`)
- `asset_paths` -- array of paths for batch operations
- `spec` -- JSON graph spec for `build_sound_cue_from_spec` / `build_metasound_from_spec`

## Action Reference

### Asset CRUD (15)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_sound_attenuation` | `asset_path`, `settings?` | Create USoundAttenuation |
| `get_attenuation_settings` | `asset_path` | Read FSoundAttenuationSettings |
| `set_attenuation_settings` | `asset_path`, `settings` | Partial update |
| `create_sound_class` | `asset_path`, `parent_class?`, `properties?` | Create USoundClass w/ hierarchy |
| `get_sound_class_properties` | `asset_path` | FSoundClassProperties + parent + children |
| `set_sound_class_properties` | `asset_path`, `properties`, `parent_class?` | Update class properties |
| `create_sound_mix` | `asset_path`, `eq_settings?`, `class_effects?`, `timing?` | Create USoundMix w/ EQ + adjusters |
| `get_sound_mix_settings` | `asset_path` | EQ bands, class adjusters, timing |
| `set_sound_mix_settings` | `asset_path`, `eq_settings?`, `class_effects?`, `timing?` | Update mix |
| `create_sound_concurrency` | `asset_path`, `settings?` | Create USoundConcurrency |
| `get_concurrency_settings` | `asset_path` | MaxCount, ResolutionRule, ducking |
| `set_concurrency_settings` | `asset_path`, `settings` | Update |
| `create_sound_submix` | `asset_path`, `parent_submix?`, `effect_chain?` | Create USoundSubmix |
| `get_submix_properties` | `asset_path` | Effect chain, volume, hierarchy |
| `set_submix_properties` | `asset_path`, `properties` | Update |

### Query & Search (10)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `list_audio_assets` | `type`, `path_filter?`, `limit?` | By type (SoundWave/SoundCue/MetaSoundSource/All/...) |
| `search_audio_assets` | `query`, `type?`, `limit?` | FTS name search |
| `get_sound_wave_info` | `asset_path` | Duration, channels, sample rate, compression, class, attenuation |
| `get_sound_class_hierarchy` | `root_class?` | Recursive tree |
| `get_submix_hierarchy` | `root_submix?` | Routing tree + effect chains |
| `find_audio_references` | `asset_path` | Bidirectional refs |
| `find_unused_audio` | `type?`, `path_filter?`, `limit?` | Zero-reference assets |
| `find_sounds_without_class` | `path_filter?` | Unassigned SoundBases |
| `find_unattenuated_sounds` | `path_filter?` | Missing attenuation |
| `get_audio_stats` | — | Counts by type, sizes, compression breakdown |

### Batch Operations (10)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `batch_assign_sound_class` | `asset_paths[]`, `sound_class` | Class on N |
| `batch_assign_attenuation` | `asset_paths[]`, `attenuation` | Attenuation on N |
| `batch_set_compression` | `asset_paths[]`, `quality?`, `type?` | Compression on N SoundWaves |
| `batch_set_submix` | `asset_paths[]`, `submix` | Submix on N |
| `batch_set_concurrency` | `asset_paths[]`, `concurrency` | Concurrency on N |
| `batch_set_looping` | `asset_paths[]`, `looping` | Looping flag |
| `batch_set_virtualization` | `asset_paths[]`, `mode` | Restart/PlayWhenSilent/Disabled |
| `batch_rename_audio` | `asset_paths[]`, `prefix?`, `suffix?`, `find?`, `replace?` | Rename patterns |
| `batch_set_sound_wave_properties` | `asset_paths[]`, `properties` | Multi-prop reflection |
| `apply_audio_template` | `asset_paths[]`, `template` | Class+attenuation+compression+submix+concurrency in one pass |

### Sound Cue Graph (21)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_sound_cue` | `asset_path`, `sound_waves?[]` | Create cue, auto-Random if multiple waves |
| `get_sound_cue_graph` | `asset_path` | JSON: nodes[], connections[], first_node |
| `add_sound_cue_node` | `asset_path`, `node_type`, `node_id`, `properties?` | Add any of 22 node types |
| `remove_sound_cue_node` | `asset_path`, `node_id` | Remove |
| `connect_sound_cue_nodes` | `asset_path`, `from_node_id`, `to_node_id`, `child_index?` | Wire |
| `set_sound_cue_first_node` | `asset_path`, `node_id` | Set root output |
| `set_sound_cue_node_property` | `asset_path`, `node_id`, `property_name`, `value` | Set any property |
| `list_sound_cue_node_types` | — | All 22 types w/ max_children |
| `find_sound_waves_in_cue` | `asset_path` | All WavePlayer refs |
| `validate_sound_cue` | `asset_path` | Check issues |
| `build_sound_cue_from_spec` | `asset_path`, `spec` | **Crown jewel** — declarative JSON |
| `create_random_sound_cue` | `asset_path`, `sound_waves[]`, `weights?[]` | Template: Random |
| `create_layered_sound_cue` | `asset_path`, `sound_waves[]`, `volumes?[]` | Template: Mixer |
| `create_looping_ambient_cue` | `asset_path`, `sound_waves[]`, `delay_min?`, `delay_max?` | Template: Loop+Random+Delay |
| `create_distance_crossfade_cue` | `asset_path`, `bands[]` | Template: Distance crossfade |
| `create_switch_sound_cue` | `asset_path`, `parameter_name`, `sound_waves[]` | Template: Switch |
| `duplicate_sound_cue` | `source_path`, `dest_path` | Clone |
| `delete_audio_asset` | `asset_path` | Delete |
| `preview_sound` | `asset_path` | Editor playback |
| `stop_preview` | — | Stop |
| `get_sound_cue_duration` | `asset_path` | Cached duration |

### MetaSound Graph (25, requires WITH_METASOUND)

| Action | Key Params | Purpose |
|--------|-----------|---------|
| `create_metasound_source` | `asset_path`, `format?`, `one_shot?` | Create via Builder API |
| `create_metasound_patch` | `asset_path` | Reusable subgraph |
| `add_metasound_node` | `asset_path`, `node_class` [NS, Name, Variant] | Add from 76+ node types |
| `remove_metasound_node` | `asset_path`, `node_id_or_handle` | Remove |
| `connect_metasound_nodes` | `asset_path`, `from_node`, `from_output`, `to_node`, `to_input` | Wire by name |
| `disconnect_metasound_nodes` | `asset_path`, `from_node`, `from_output`, `to_node`, `to_input` | Disconnect |
| `add_metasound_input` | `asset_path`, `name`, `data_type`, `default_value?` | Graph input |
| `add_metasound_output` | `asset_path`, `name`, `data_type` | Graph output |
| `set_metasound_input_default` | `asset_path`, `input_name`, `value` | Set default |
| `add_metasound_interface` | `asset_path`, `interface_name` | UE.Source, UE.OutputFormat.Mono, etc |
| `get_metasound_graph` | `asset_path` | JSON: nodes, edges, inputs, outputs |
| `list_metasound_connections` | `asset_path` | All edges |
| `list_available_metasound_nodes` | `filter?` | Registered node classes |
| `get_metasound_node_info` | `node_class` | Inputs/outputs/types |
| `find_metasound_node_inputs` | `asset_path`, `node_id_or_handle` | Node inputs |
| `find_metasound_node_outputs` | `asset_path`, `node_id_or_handle` | Node outputs |
| `get_metasound_input_names` | `asset_path` | Graph inputs w/ types/defaults |
| `build_metasound_from_spec` | `asset_path`, `spec` | **Crown jewel** — declarative JSON |
| `create_metasound_preset` | `asset_path`, `reference_metasound` | Preset from existing |
| `create_oneshot_sfx` | `asset_path`, `sound_wave` | Template: WavePlayer → Out |
| `create_looping_ambient_metasound` | `asset_path`, `sound_wave` | Template: LFO-modulated |
| `create_synthesized_tone` | `asset_path`, `oscillator_type?` | Template: Osc→Filter→ADSR |
| `create_interactive_metasound` | `asset_path`, `sound_waves[]`, `parameter_name` | Template: Crossfade/Switch |
| `add_metasound_variable` | `asset_path`, `name`, `data_type`, `default_value?` | Graph variable |
| `set_metasound_node_location` | `asset_path`, `node_id_or_handle`, `x`, `y` | Editor layout |

## Common Workflows

### Create randomized footstep Sound Cue
```
audio_query("create_random_sound_cue", {
  "asset_path": "/Game/Audio/SC_Footstep_Concrete",
  "sound_waves": ["/Game/Audio/Waves/Concrete_01", "/Game/Audio/Waves/Concrete_02", "/Game/Audio/Waves/Concrete_03"],
  "weights": [1.0, 1.0, 0.5]
})
```

### Build MetaSound from spec
```
audio_query("build_metasound_from_spec", {
  "asset_path": "/Game/Audio/MS_Wind",
  "spec": {
    "type": "Source", "format": "Mono", "one_shot": false,
    "interfaces": ["UE.Source", "UE.OutputFormat.Mono"],
    "inputs": [{"name": "Intensity", "type": "Float", "default": 0.5}],
    "nodes": [
      {"id": "player", "class": ["UE", "Wave Player", "Mono"]},
      {"id": "gain", "class": ["UE", "Multiply", "Audio Float"]}
    ],
    "connections": [
      {"from": "player", "output": "Audio", "to": "gain", "input": "Audio"}
    ],
    "graph_input_connections": [
      {"input": "Intensity", "to_node": "gain", "to_pin": "Float"}
    ]
  }
})
```

### Batch configure imported sounds
```
audio_query("apply_audio_template", {
  "asset_paths": ["/Game/Audio/Waves/Gun_01", "/Game/Audio/Waves/Gun_02"],
  "template": {
    "sound_class": "/Game/Audio/Classes/SC_SFX",
    "attenuation": "/Game/Audio/Attenuation/SA_Medium",
    "compression": {"quality": 60, "type": "BinkAudio"}
  }
})
```

## Gotchas

- `USoundWave::CompressionQuality` and `SoundAssetCompressionType` are **private** -- use reflection, not direct access
- `EVirtualizationMode` values: `Restart`, `PlayWhenSilent`, `Disabled` (NOT `Pause`)
- MetaSound `AddGraphInputNode` returns `FMetaSoundBuilderNodeOutputHandle` (counterintuitive!)
- `UMetaSoundEditorSubsystem` accessed via `GEditor->GetEditorSubsystem<>()`, NOT `::Get()`
- Sound Cues need `LinkGraphNodesFromSoundNodes()` + `CacheAggregateValues()` after ANY graph mutation
- MetaSound data types: Float, Int32, Bool, String, Trigger, Time, Audio, WaveAsset
- MetaSound interfaces: "UE.Source", "UE.Source.OneShot", "UE.OutputFormat.Mono", "UE.OutputFormat.Stereo"

## 2026-04-25 Test Pass — Discovered Quirks

Phase 1-5 audio test recipes; source-of-truth until underlying actions are fixed.

### `search_audio_assets` returns duplicates (issue #5)

- Results NOT de-duplicated. Identical paths can appear multiple times when an asset matches both name and class filters internally.
- **How:** post-filter unique by `asset_path` (Set keyed on path), OR prefer `list_audio_assets` + client-side substring match for clean enumeration.
- `total`/`count` reflect duplicated array length — NOT distinct match count.

### `add_metasound_interface` has no discovery action (issue #8)

No `list_metasound_interfaces` action. Canonical list (verified UE 5.7):

| Interface name | Purpose |
|---|---|
| `UE.Source` | Base Source interface (OnPlay/OnFinished triggers, IsFinished output) |
| `UE.Source.OneShot` | One-shot variant — auto-finishes when audio completes |
| `UE.OutputFormat.Mono` | 1-channel audio output (`Out Mono` pin) |
| `UE.OutputFormat.Stereo` | 2-channel audio output (`Out Left` + `Out Right` pins) |
| `UE.OutputFormat.Quad` | 4-channel surround |
| `UE.OutputFormat.5dot1` | 5.1 surround |
| `UE.OutputFormat.7dot1` | 7.1 surround |
| `UE.Attenuation` | Adds Distance + WorldPosition system inputs (auto-driven by attenuation) |
| `UE.Spatialization` | Adds Azimuth/Elevation system inputs |
| `UE.SourceOrientation` | Adds source forward/up/right vectors |
| `UE.AudioParameterInterfaces.*` | Project-specific parameter interfaces — use `find_metasound_node_inputs` on a known-good asset to enumerate |

**Required combos:**
- Source: minimum `UE.Source` + ONE `UE.OutputFormat.*`.
- One-shot SFX: `UE.Source.OneShot` + `UE.OutputFormat.Mono`/Stereo.
- Loops/ambient: `UE.Source` (no OneShot) + format.

**Discovery fallback:** open shipped MetaSound, copy `Interfaces` from details, mirror via `add_metasound_interface`. No MCP enumeration today.

### Pin-name discoverability for sound cue / metasound nodes (issue #9)

Pin names don't appear in `list_sound_cue_node_types`/`list_available_metasound_nodes`. Recipe per class:

**Sound Cue** — `connect_sound_cue_nodes` uses `child_index` (int, NOT pin name). All cue nodes have implicit "input" + indexed "output" children. Indexes in document order:

| Node class | Pin convention |
|---|---|
| `Mixer`, `Random`, `Concatenator`, `Looping`, `Doppler`, `Switch` | `child_index: 0..N-1` for inputs |
| `Modulator`, `Attenuation`, `LowPassFilter`, `Branch`, `Delay`, `Enveloper` | `child_index: 0` (single input) |
| `WavePlayer`, `Dialogue Player` | terminal — no children, only output |
| `Mature` | `child_index: 0` (mature) or `1` (non-mature) |

Prefer `build_sound_cue_from_spec` — wires via node IDs, avoids index trap.

**MetaSound** — pin names ARE discoverable:
- `find_metasound_node_inputs(asset_path, node_id)` — exact pin names + types
- `find_metasound_node_outputs(asset_path, node_id)` — outputs
- `get_metasound_node_info(node_class)` — class-level schema BEFORE adding

**Common MetaSound pins** (verified):

| Node class | Inputs | Outputs |
|---|---|---|
| `["UE", "Wave Player", "Mono"]` | `Wave Asset`, `Start Time`, `Pitch Shift`, `Loop`, `Loop Start`, `Loop Duration`, `Play`, `Stop` | `Audio`, `On Play`, `On Finished`, `On Looped`, `On Cue Point` |
| `["UE", "Wave Player", "Stereo"]` | (as Mono) | `Audio L`, `Audio R`, `On Play`, `On Finished`, `On Looped`, `On Cue Point` |
| `["UE", "Multiply", "Audio Float"]` | `Audio`, `Float` | `Out` |
| `["UE", "Add", "Audio"]` | `In Audio 0`, `In Audio 1` | `Out Audio` |
| `["UE", "ADSR Envelope (Audio)", "Audio"]` | `Trigger Attack`, `Trigger Release`, `Attack Time`, `Decay Time`, `Sustain Level`, `Release Time` | `Out Envelope`, `On Attack Triggered`, `On Done` |
| `["UE", "LFO", "LFO"]` | `Frequency`, `Amplitude`, `Offset`, `Pulse Width`, `Type`, `Reset` | `Out` |
| `["UE", "Sine Oscillator (Audio)", "Audio"]` | `Frequency`, `Phase Offset`, `Glide Factor`, `Sync` | `Audio` |
| `["UE", "BiQuad Filter", "Audio"]` | `In`, `Cutoff Frequency`, `Bandwidth`, `Gain`, `Type` | `Out` |

**Rule:** before blind connect, ALWAYS call `find_metasound_node_inputs`/`outputs` on the just-added node — pin names drift between UE patches.

### Batch action conventions: `asset_paths` array, not `asset_path` (issue #10)

Every `batch_*` action AND `apply_audio_template` takes ARRAY `asset_paths`. Single `asset_path` string → "missing required field".

**11 batch-style actions** (all need `asset_paths: [...]`):

`batch_assign_sound_class`, `batch_assign_attenuation`, `batch_set_compression`, `batch_set_submix`, `batch_set_concurrency`, `batch_set_looping`, `batch_set_virtualization`, `batch_rename_audio`, `batch_set_sound_wave_properties`, `apply_audio_template`, + any other `batch_*`.

**Single-asset:** wrap it: `{"asset_paths": ["/Game/Audio/MyWave"], ...}`. Cleaner than two code paths.

**Inverse:** every NON-batch audio action takes singular `asset_path`. Never mix.

### Sound Cue node IDs re-index after `remove_sound_cue_node` (issue #11)

`remove_sound_cue_node` reorders surviving nodes; IDs from earlier `get_sound_cue_graph` are STALE.

**How:**
- After every `remove_sound_cue_node`, re-call `get_sound_cue_graph` and rebuild node-ID map. Discard cached IDs.
- For multi-step edits, prefer `build_sound_cue_from_spec` — declarative IDs, recomputes graph atomically.
- Scripted removals: walk REVERSE order so earlier IDs stay valid, OR re-fetch between removals.
- Doesn't apply to MetaSound — uses stable handles (`node_id_or_handle`). Sound Cue = array-index IDs; MetaSound = GUID-style handles.

## MetaSound introspection (audio ns, v0.17)

Read-only actions to inspect MetaSound docs before editing:
`list_metasounds`, `list_metasound_documents`, `get_metasound_document`, `get_metasound_summary`, `inspect_metasound_node_instance`, `get_metasound_document_connections`, `get_metasound_document_variables`, `get_metasound_user_parameters`, `search_metasound_document_nodes`, `get_metasound_info`, `get_metasound_dependencies`, `validate_metasound`.

Pairs with existing authoring actions — read graph state first, then edit.
