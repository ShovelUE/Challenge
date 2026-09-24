# Challenge - asset census (Day 10). Runs inside the editor (python.execute_script or `py Scripts/UE/asset_census.py`).
# Counts every /Game asset per top folder and class, sums the package sizes on disk and lists the assets nothing
# references (per the asset registry) -> Saved/Generated/day10_asset_census.json + a markdown table on stdout.
import collections
import json
import os
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "Generated", "day10_asset_census.json")
CONTENT = unreal.Paths.project_content_dir()


def top_folder(package_name):
    parts = package_name.split("/")  # ['', 'Game', 'Challenge', 'AI', 'BB_Bandit']
    if len(parts) >= 5 and parts[2] in ("Challenge", "Imported"):
        return parts[2] + "/" + parts[3]
    return parts[2] if len(parts) >= 3 else "/"


def disk_size(package_name):
    rel = package_name[len("/Game/"):]
    for ext in (".uasset", ".umap"):
        path = os.path.join(CONTENT, rel + ext)
        if os.path.isfile(path):
            return os.path.getsize(path)
    return 0


def asset_class(a):
    try:
        return str(a.asset_class_path.asset_name)
    except Exception:
        return str(a.get_editor_property("asset_class"))


registry = unreal.AssetRegistryHelpers.get_asset_registry()
assets = registry.get_assets_by_path("/Game", True, False)
options = unreal.AssetRegistryDependencyOptions()
folders = collections.OrderedDict()
seen_packages = set()
orphans = []
total_bytes = 0
for a in assets:
    pkg = str(a.package_name)
    cls = asset_class(a)
    key = top_folder(pkg)
    f = folders.setdefault(key, {"assets": 0, "bytes": 0, "classes": collections.Counter(), "orphans": 0})
    f["assets"] += 1
    f["classes"][cls] += 1
    if pkg not in seen_packages:
        seen_packages.add(pkg)
        size = disk_size(pkg)
        f["bytes"] += size
        total_bytes += size
    if not pkg.startswith("/Game/__External"):
        refs = registry.get_referencers(a.package_name, options)
        if not refs:
            f["orphans"] += 1
            orphans.append({"asset": str(a.get_editor_property("object_path")) if hasattr(a, "object_path") else pkg, "class": cls, "folder": key})

report = {
    "total_assets": len(assets), "total_packages": len(seen_packages), "total_bytes": total_bytes,
    "folders": {k: {"assets": v["assets"], "bytes": v["bytes"], "orphans": v["orphans"], "classes": dict(v["classes"].most_common())}
                for k, v in sorted(folders.items())},
    "referencer_less": orphans,
}
os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w", encoding="utf-8") as fh:
    json.dump(report, fh, indent=1)

print("CHALLENGE_CENSUS assets=%d packages=%d bytes=%d folders=%d referencer_less=%d -> %s"
      % (len(assets), len(seen_packages), total_bytes, len(folders), len(orphans), OUT))
print("| Folder | Assets | MB | Top classes | Referencer-less |")
print("|---|---|---|---|---|")
for k, v in sorted(folders.items()):
    top = ", ".join("%s %d" % (c, n) for c, n in v["classes"].most_common(3))
    print("| `%s` | %d | %.1f | %s | %d |" % (k, v["assets"], v["bytes"] / 1048576.0, top, v["orphans"]))
