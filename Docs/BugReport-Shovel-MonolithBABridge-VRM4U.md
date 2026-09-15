# Bug Report: Shovel fails to load: hard import of optional plugin VRM4U

| Field          | Value                                                              |
|----------------|--------------------------------------------------------------------|
| Plugin         | Shovel 0.29.0 (`Engine/Plugins/Marketplace/Shovel`)                |
| Engine         | UE 5.8 (installed/launcher build, BuildId `55116800`)              |
| Platform       | Win64 (Windows 11)                                                 |
| Project        | Fresh/empty C++ project; Shovel enabled in `.uproject`             |
| Severity       | Blocker: editor refuses to start while plugin is enabled           |

## Symptom

On first install, or when Shovel is enabled in an empty project, the editor aborts at startup with:

```
Plugin 'Shovel' failed to load because module 'MonolithBABridge' could not be loaded.
There may be an operating system error or the module may not be properly set up.
```

The dialog names `MonolithBABridge` only because it is the first `Default`-phase module
that gets loaded. It is not the module that is broken.

## Log evidence (`Saved/Logs/<Project>.log`)

```
LogModuleManager: InternalLoadLibrary: 'MonolithBABridge' ('.../Shovel/Binaries/Win64/UnrealEditor-MonolithBABridge.dll')
LogWindows: Failed to preload '.../Shovel/Binaries/Win64/UnrealEditor-MonolithCore.dll' (GetLastError=126)
LogWindows:   Missing import: UnrealEditor-VRM4U.dll
LogWindows:   Missing import: UnrealEditor-VRM4ULoader.dll
LogWindows:   Looked in: ../../../Engine/Binaries/Win64
LogWindows:   Looked in: <Project>/Binaries/Win64
LogWindows:   Looked in: <every *enabled* plugin>/Binaries/Win64   (VRM4U not listed)
LogWindows: Failed to load '.../Shovel/Binaries/Win64/UnrealEditor-MonolithBABridge.dll' (GetLastError=126)
LogWindows:   Missing import: UnrealEditor-MonolithCore.dll
```

The same chain repeats for every Monolith* module (`MonolithCore` is imported by all of them).

## Root cause

1. `Source/MonolithCore/MonolithCore.Build.cs` (around lines 289-409) decides at **compile time**
   whether to link VRM4U. It does this by probing the disk:
   `Engine/Plugins/Marketplace/VRM4U/Binaries/Win64/UnrealEditor-VRM4ULoader.dll` plus the `.lib` files.
   If they are found (and `SHOVEL_RELEASE_BUILD` is not set), it adds `VRM4U`, `VRM4ULoader`
   and `VRM4UImporter` to `PrivateDependencyModuleNames`. That creates **hard PE imports** in
   `UnrealEditor-MonolithCore.dll`.
2. `Shovel.uplugin` references VRM4U as `"Optional": true`. As the comment in
   `MonolithModuleRules.HasEnginePlugin` already notes, an optional reference does **not**
   enable the plugin. VRM4U has `"EnabledByDefault": false`, so a project that does not list
   VRM4U itself never mounts it.
3. At runtime the Windows loader looks for DLLs only in the Binaries folders of *enabled*
   plugins. It cannot resolve `UnrealEditor-VRM4U.dll`, so `MonolithCore` fails with error 126,
   and so does every module that imports it. The whole plugin fails to load.

So having a plugin installed in the engine at build time is treated as if it will be
enabled at run time. That is false for every project that does not explicitly enable VRM4U.
This happens with the per-machine source build (the plugin compiled locally; this install has
`.shovel_build_engine`, and the binaries have the same timestamp as the install). It also
happens with any release zip built on a machine that has VRM4U installed without
`SHOVEL_RELEASE_BUILD=1`.

## Reproduction

1. Install VRM4U into `UE_5.8/Engine/Plugins/Marketplace/VRM4U` (binaries + import libs present).
2. Install Shovel into `UE_5.8/Engine/Plugins/Marketplace/Shovel`, then build it against that engine.
3. Create a new blank C++ project and enable only `Shovel` in the `.uproject`.
4. Launch the editor. The error dialog appears and the editor exits.

## Workaround (applied locally)

Enable VRM4U explicitly in the project so its Binaries folder is on the DLL search path:

```json
{ "Name": "VRM4U", "Enabled": true, "TargetAllowList": [ "Editor" ] }
```

Another option is to rebuild Shovel with `SHOVEL_RELEASE_BUILD=1` (or with VRM4U not installed),
which compiles the VRM4U path out (`MONOLITH_HAS_VRM4U=0`).

## Suggested upstream fixes (any one is sufficient; 1 or 2 preferred)

1. **Move the VRM4U integration out of `MonolithCore`** and into its own module, e.g.
   `MonolithVRM4UBridge`. Then either make it a separate plugin that references VRM4U
   non-optionally, or load it on demand with `FModuleManager::LoadModulePtr` after checking
   `IPluginManager::Get().FindEnabledPlugin("VRM4U")`. A missing optional integration then
   disables one feature instead of the whole plugin. `MonolithBABridge`, `MonolithComboGraph`
   and `MonolithLogicDriver` need the same check.
2. **Delay-load the VRM4U DLLs** (`PublicDelayLoadDLLs` for the three VRM4U modules on Win64) and
   guard every VRM4U call behind a runtime `FindEnabledPlugin("VRM4U")` check, so a missing
   DLL never blocks `MonolithCore` from loading.
3. **Gate the compile-time probe on the target, not the disk.** Only link VRM4U when the
   project/target actually enables it: parse `Target.ProjectFile` for an enabled `VRM4U`
   entry, or check `Target.EnablePlugins`. Otherwise, never link it in locally built binaries.
4. At minimum, have the post-build/installer step warn about this case, or add VRM4U to the
   project automatically, and document it in `SHOVEL_GUIDE.md`.

Also consider giving the startup failure a clearer message: name `MonolithCore` and the missing
`VRM4U` dependency instead of the first module in load order (`MonolithBABridge`).
