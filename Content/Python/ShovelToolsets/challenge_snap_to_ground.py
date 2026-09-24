# Day 10 - custom Shovel MCP tool `challenge_snap_to_ground`.
# Registered with toolset.register {code: <this file>, persist: true}; Shovel writes the persisted copy to
# Content/Python/ShovelToolsets/challenge_snap_to_ground.py and re-registers it at every editor launch.
# `shovel_tool` is pre-injected by Shovel. Runs synchronously on the game thread; only unreal.* is available.
#
# Gap vs the built-ins (mesh.snap_to_surface / settle_props move the pivot): this tool seats the BOTTOM of the actor's
# bounds on the ground, accepts only landscape / Mesh Partition hits (props, foliage and the river plane are skipped),
# works on a whole outliner folder, reports the navmesh Z next to the trace Z, and wraps the moves in one undo step.
import contextlib
import unreal

GROUND_CLASS_PREFIXES = ("Landscape", "MeshPartition")
TO_TUPLE = {"impact": 5, "normal": 7, "actor": 9}  # HitResult.to_tuple() slots: 0 blocking, 4 location, 5 impact, 7 impact normal, 9 actor
VISIBILITY = getattr(unreal.TraceTypeQuery, "ECC_VISIBILITY", None)  # 5.8 name; TRACE_TYPE_QUERY1 is deprecated
if VISIBILITY is None:
    VISIBILITY = unreal.TraceTypeQuery.TRACE_TYPE_QUERY1


def _read_hit(hit):
    """(blocking, impact_point, impact_normal, actor). line_trace_single returns None on a miss and a HitResult
    without attribute access on a hit, so to_tuple() is the only reader (18 slots, see day10_python_probe.json)."""
    if hit is None:
        return False, None, None, None
    t = hit.to_tuple()
    return bool(t[0]), t[TO_TUPLE["impact"]], t[TO_TUPLE["normal"]], t[TO_TUPLE["actor"]]


def _is_ground(actor):
    return actor is not None and actor.get_class().get_name().startswith(GROUND_CLASS_PREFIXES)


def _trace(world, x, y, z, height, ignore, ground_only):
    """Vertical Visibility trace through non-ground actors. Returns (hit dict or None, hops, reason)."""
    ignore = list(ignore)
    last = None
    for hop in range(1, 9):
        hit = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(x, y, z + height), unreal.Vector(x, y, z - height),
            VISIBILITY, False, ignore, unreal.DrawDebugTrace.NONE, True)
        blocking, point, normal, actor = _read_hit(hit)
        if not blocking:
            return last, hop, "no_hit"
        last = {"z": float(point.z), "normal": normal, "actor": actor, "is_ground": _is_ground(actor)}
        if last["is_ground"] or not ground_only:
            return last, hop, "hit"
        if actor is None or any(a == actor for a in ignore):
            return last, hop, "hit_unfilterable"
        ignore.append(actor)
    return last, 8, "max_hops"


def _nav_z(world, x, y, z, height):
    """Navmesh Z under (x, y) or None. project_point_to_navigation hands the query point back unchanged when
    nothing projects inside the extent, so a result equal to the input is re-checked from 1 cm higher."""
    nav = unreal.NavigationSystemV1
    extent = unreal.Vector(50.0, 50.0, height)
    try:
        res = nav.project_point_to_navigation(world, unreal.Vector(x, y, z), None, None, extent)
        if res is None:
            return None
        if abs(float(res.z) - z) < 1e-3:
            again = nav.project_point_to_navigation(world, unreal.Vector(x, y, z + 1.0), None, None, extent)
            if again is None or abs(float(again.z) - (z + 1.0)) < 1e-3:
                return None
    except Exception:
        return None
    return round(float(res.z), 2)


def _v3(v):
    return [round(float(v.x), 2), round(float(v.y), 2), round(float(v.z), 2)]


def _as_list(value):
    if value is None:
        return []
    if isinstance(value, str):
        return [s.strip() for s in value.split(",") if s.strip()]
    return [str(s) for s in value]


@shovel_tool(
    name="challenge_snap_to_ground",
    description="Seat level actors on the terrain: a vertical Visibility trace (and/or navmesh projection) that ignores "
                "everything but Landscape*/MeshPartition* actors and rests the BOTTOM of the actor bounds on the hit "
                "(seat=pivot moves the pivot like mesh.snap_to_surface). Takes actor labels, an outliner folder, or a "
                "query-only point ([x, y] or [x, y, z]) and reports before/after, ground_z, nav_z and the hit actor per actor.",
    params={
        "actors": {"type": "array", "description": "Actor labels or object names to snap (loaded actors only)."},
        "folder": {"type": "string", "description": "Outliner folder path (e.g. Challenge/EnemyCamp): snap every loaded actor in it and its sub-folders."},
        "point": {"type": "array", "description": "[x, y] or [x, y, z]: query only - report ground_z / nav_z under the point, move nothing."},
        "mode": {"type": "string", "enum": ["trace", "navmesh", "both"], "default": "trace",
                 "description": "trace = Visibility line trace; navmesh = NavigationSystemV1 projection; both = trace moves, navmesh reported."},
        "seat": {"type": "string", "enum": ["bounds_bottom", "pivot"], "default": "bounds_bottom",
                 "description": "bounds_bottom rests the bottom of the actor bounds on the ground; pivot puts the actor location there."},
        "ground_only": {"type": "boolean", "default": True,
                        "description": "Only Landscape*/MeshPartition* hits count; any other hit actor is ignored and the trace repeats (max 8 hops)."},
        "offset_z": {"type": "number", "default": 0, "description": "cm added above the ground after seating."},
        "align_to_normal": {"type": "boolean", "default": False, "description": "Tilt the actor so its up axis follows the hit normal (yaw kept)."},
        "trace_height": {"type": "number", "default": 5000, "description": "Trace from Z + this down to Z - this (cm); also the navmesh query half-height."},
        "dry_run": {"type": "boolean", "default": False, "description": "Report the planned moves, move nothing."},
        "transaction": {"type": "boolean", "default": True, "description": "Wrap the moves in one undoable editor transaction."},
    },
)
def challenge_snap_to_ground(p):
    mode = str(p.get("mode") or "trace")
    seat = str(p.get("seat") or "bounds_bottom")
    ground_only = bool(p.get("ground_only", True))
    dry = bool(p.get("dry_run", False))
    align = bool(p.get("align_to_normal", False))
    offset_z = float(p.get("offset_z") or 0.0)
    height = float(p.get("trace_height") or 5000.0)
    want = _as_list(p.get("actors"))
    folder = str(p.get("folder") or "").strip("/")
    point = p.get("point")
    if isinstance(point, str):
        point = [float(c) for c in point.split(",") if c.strip()]
    if not (want or folder or point):
        raise ValueError("challenge_snap_to_ground: give at least one of actors, folder, point")

    editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_sub.get_editor_world()
    pie_active = editor_sub.get_game_world() is not None  # editor-time tool: the actor subsystem returns nothing in PIE
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    targets, seen, found = [], set(), set()
    for a in actor_sub.get_all_level_actors():
        label, name, path = a.get_actor_label(), a.get_name(), str(a.get_folder_path())
        by_name = label in want or name in want
        by_folder = bool(folder) and (path == folder or path.startswith(folder + "/"))
        if by_name:
            found.update((label, name))
        if (by_name or by_folder) and name not in seen:
            seen.add(name)
            targets.append(a)
    not_found = [w for w in want if w not in found]
    totals = {"requested": len(want), "resolved": len(targets), "moved": 0, "skipped": 0, "no_ground": 0, "not_found": len(not_found)}

    def hit_fields(r):
        a = r["actor"] if r else None
        return {"hit_actor": a.get_actor_label() if a else None,
                "hit_class": a.get_class().get_name() if a else None,
                "is_ground": r["is_ground"] if r else None}

    def snap_one(a):
        loc = a.get_actor_location()
        row = {"label": a.get_actor_label(), "name": a.get_name(), "class": a.get_class().get_name(), "before": _v3(loc),
               "ground_z": None, "nav_z": None if mode == "trace" else _nav_z(world, loc.x, loc.y, loc.z, height),
               "hit_actor": None, "hit_class": None, "is_ground": None, "bounds_bottom_offset": 0.0,
               "after": _v3(loc), "delta_z": 0.0, "moved": False, "reason": "", "hops": 0}
        if seat == "bounds_bottom":
            origin, extent = a.get_actor_bounds(False)
            if extent.z > 0.0:
                row["bounds_bottom_offset"] = round(float(origin.z - extent.z - loc.z), 2)
            else:
                row["reason"] = "no_bounds_pivot_used;"
        r, why = None, "no_navmesh"
        if mode != "navmesh":
            r, row["hops"], why = _trace(world, loc.x, loc.y, loc.z, height, targets, ground_only)
            row.update(hit_fields(r))
            if why == "hit":
                row["ground_z"] = round(r["z"], 2)
        target_z = row["nav_z"] if mode == "navmesh" else row["ground_z"]
        if target_z is None:
            row["reason"] += why
            totals["no_ground"] += 1
            return row
        new_z = target_z + offset_z - row["bounds_bottom_offset"]
        row["delta_z"] = round(new_z - float(loc.z), 2)
        row["after"] = [row["before"][0], row["before"][1], round(new_z, 2)]
        if abs(row["delta_z"]) < 0.05 and not align:
            row["reason"] += "already_seated"
            totals["skipped"] += 1
            return row
        if dry:
            row["reason"] += "dry_run"
            totals["skipped"] += 1
            return row
        a.modify()
        a.set_actor_location(unreal.Vector(loc.x, loc.y, new_z), False, True)
        if align and r is not None and r["normal"] is not None:
            a.set_actor_rotation(unreal.MathLibrary.make_rot_from_zx(r["normal"], a.get_actor_forward_vector()), True)
        row["after"] = _v3(a.get_actor_location())
        row["moved"] = abs(row["after"][2] - round(float(loc.z), 2)) > 0.01 or align
        row["reason"] += "snapped" if row["moved"] else "set_location_no_effect"
        totals["moved" if row["moved"] else "skipped"] += 1
        return row

    query = None
    if point:
        pt = [float(c) for c in point] + [0.0]
        x, y, z = pt[0], pt[1], pt[2]
        r, hop, why = (None, 0, "skipped") if mode == "navmesh" else _trace(world, x, y, z, height, [], ground_only)
        query = {"point": [x, y, z], "ground_z": round(r["z"], 2) if why == "hit" else None,
                 "nav_z": None if mode == "trace" else _nav_z(world, x, y, z, height), "hops": hop, "reason": why}
        query.update(hit_fields(r))

    use_tx = bool(targets) and not dry and bool(p.get("transaction", True))
    tx = unreal.ScopedEditorTransaction("Challenge snap_to_ground") if use_tx else contextlib.nullcontext()
    with tx:
        rows = [snap_one(a) for a in targets]
    return {"mode": mode, "seat": seat, "dry_run": dry, "pie_active": pie_active, "query": query, "actors": rows,
            "not_found": not_found, "totals": totals}
