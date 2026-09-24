# Day 10 - custom Shovel MCP tool `challenge_gamepass_set_status`.
# Registered with toolset.register {code: <this file>, persist: true}; Shovel writes the persisted copy to
# Content/Python/ShovelToolsets/challenge_gamepass_set_status.py and re-registers it at every editor launch.
# `shovel_tool` is pre-injected by Shovel. Runs synchronously on the game thread; only unreal.* is available.
#
# The project's own vocabulary as one validated verb: "Day 10 is Done" -> DT_GamePass row Day10.Status (the in-game Tab
# board rebuilds from the table) + the same value mirrored into the save slot's DayStatus array (ChallengeSaveGame.h,
# ToDo Day 10). The table is written through DataTableFunctionLibrary's JSON export -> edit -> fill round trip; the
# fill empties the table first, so the tool refuses to fill unless the parsed rows still count 14, verifies by column
# read-back afterwards and re-fills the exported JSON (rollback) when the verification fails.
import json
import re
import unreal

STATUS = ["Locked", "InProgress", "Done", "Blocked"]  # EChallengeDayStatus order == uint8 index stored in DayStatus
COLS = ["Day", "Date", "Post", "BuildGoal", "Status", "PlayerStartTag"]
SLOT, USER = "ChallengeSlot", 0


def _norm(s):
    """'EChallengeDayStatus::InProgress' / 'In progress' / 'inprogress' -> 'inprogress'."""
    return re.sub(r"[^a-z]", "", str(s).split("::")[-1].lower())


def _status_index(s):
    n = _norm(s)
    return next((i for i, st in enumerate(STATUS) if _norm(st) == n), 0)


def _export_rows(dt, DTL):
    """(json text, source): the engine's JSON export, or the rows rebuilt column by column."""
    fn = getattr(DTL, "export_data_table_to_json_string", None)
    if fn is not None:
        try:
            out = fn(dt)
            if isinstance(out, (tuple, list)):
                out = out[1] if (len(out) > 1 and out[0]) else None
            if isinstance(out, str) and out.lstrip().startswith("["):
                return out, "export_json"
        except Exception:
            pass
    names = [str(n) for n in DTL.get_data_table_row_names(dt)]
    cols = {c: [str(v) for v in DTL.get_data_table_column_as_string(dt, c)] for c in COLS}
    rows = []
    for i, n in enumerate(names):
        r = {"Name": n}
        r.update({c: (cols[c][i] if i < len(cols[c]) else "") for c in COLS})
        r["Status"] = STATUS[_status_index(r["Status"])]
        try:
            r["Day"] = int(r["Day"])
        except ValueError:
            pass
        rows.append(r)
    return json.dumps(rows), "column_rebuild"


def _mirror(day, status, statuses, dry):
    """DayStatus[day-1] in the save slot (created when absent, padded to 14 days from the table)."""
    GS = unreal.GameplayStatics
    cls = getattr(unreal, "ChallengeSaveGame", None)
    if cls is None:
        return {"slot": SLOT, "error": "unreal.ChallengeSaveGame not exposed"}
    existed = bool(GS.does_save_game_exist(SLOT, USER))
    sg = GS.load_game_from_slot(SLOT, USER) if existed else None
    created = not isinstance(sg, cls)
    if created:
        sg = GS.create_save_game_object(cls)
    before = [int(v) for v in sg.get_editor_property("day_status")]
    cur = list(before) + [_status_index(statuses.get("Day%02d" % (i + 1), "Locked")) for i in range(len(before), 14)]
    cur[day - 1] = STATUS.index(status)
    res = {"slot": SLOT, "existed": existed, "created": created, "day_status_before": before, "day_status_after": cur, "written": False}
    if dry:
        return res
    try:
        sg.set_editor_property("day_status", cur)
    except Exception:
        arr = unreal.Array(int)
        for v in cur:
            arr.append(v)
        sg.set_editor_property("day_status", arr)
    try:
        now = getattr(unreal.MathLibrary, "utc_now", None) or unreal.MathLibrary.now
        sg.set_editor_property("saved_at", now())
    except Exception:
        res["saved_at"] = "not_set"
    res["written"] = bool(GS.save_game_to_slot(sg, SLOT, USER))
    return res


@shovel_tool(
    name="challenge_gamepass_set_status",
    description="Set the Status of one DT_GamePass day (rows Day01..Day14; Locked / InProgress / Done / Blocked) - the "
                "in-game Tab board rebuilds from the table - and mirror the enum index into the save slot's DayStatus "
                "array. JSON export -> edit -> fill with a 14-row guard, column read-back verification and rollback; "
                "saves the asset unless save=false; dry_run reports previous/new without writing.",
    params={
        "day": {"type": "integer", "required": True, "description": "Calendar day 1..14 (row Day%02d)."},
        "status": {"type": "string", "required": True, "enum": ["Locked", "InProgress", "Done", "Blocked"], "description": "New EChallengeDayStatus."},
        "table": {"type": "string", "default": "/Game/Challenge/Data/DT_GamePass", "description": "DataTable asset path."},
        "save": {"type": "boolean", "default": True, "description": "Save the DataTable asset after a verified write."},
        "mirror_to_save_slot": {"type": "boolean", "default": True, "description": "Also write DayStatus[day-1] into Saved/SaveGames/ChallengeSlot.sav (created when absent)."},
        "dry_run": {"type": "boolean", "default": False, "description": "Report previous/new values; write neither the table nor the slot."},
    },
)
def challenge_gamepass_set_status(p):
    DTL = unreal.DataTableFunctionLibrary
    day, status, dry = int(p["day"]), str(p["status"]), bool(p.get("dry_run", False))
    if not 1 <= day <= 14:
        raise ValueError("day must be 1..14, got %d" % day)
    if status not in STATUS:
        raise ValueError("status must be one of %s, got %r" % (STATUS, status))
    path = str(p.get("table") or "/Game/Challenge/Data/DT_GamePass")
    dt = unreal.EditorAssetLibrary.load_asset(path)
    if dt is None:
        raise RuntimeError("could not load %s (missing, or the editor is in PIE: EditorAssetLibrary refuses in play mode)" % path)
    if not isinstance(dt, unreal.DataTable):
        raise RuntimeError("not a DataTable: %s" % path)

    def live():
        names = [str(x) for x in DTL.get_data_table_row_names(dt)]
        return names, dict(zip(names, [str(v) for v in DTL.get_data_table_column_as_string(dt, "Status")]))

    row_name = "Day%02d" % day
    names0, _ = live()
    text, source = _export_rows(dt, DTL)
    rows = json.loads(text)
    if not isinstance(rows, list) or len(rows) != len(names0) or len(rows) != 14:
        raise RuntimeError("refusing to fill: parsed %s rows, the table has %d, expected 14"
                           % (len(rows) if isinstance(rows, list) else "?", len(names0)))
    row = next((r for r in rows if str(r.get("Name")) == row_name), None)
    if row is None:
        raise RuntimeError("row %s missing; rows: %s" % (row_name, [r.get("Name") for r in rows]))
    prev = str(row.get("Status", ""))
    changed = _norm(prev) != _norm(status)
    row["Status"] = ("EChallengeDayStatus::" + status) if "::" in prev else status
    out = {"table": path, "row": row_name, "day": day, "previous": prev, "status": status, "status_index": STATUS.index(status),
           "changed": changed, "source": source, "rows": len(rows), "dry_run": dry,
           "filled": False, "fill_ok": None, "verified": None, "saved": None, "save_slot": None}
    if changed and not dry:
        dt.modify()
        out["fill_ok"] = bool(DTL.fill_data_table_from_json_string(dt, json.dumps(rows)))
        out["filled"] = True
        names, statuses = live()
        out["verified"] = len(names) == 14 and _norm(statuses.get(row_name, "")) == _norm(status)
        if not out["verified"]:
            try:
                DTL.fill_data_table_from_json_string(dt, text)  # roll back to the exported rows - never leave it empty
            except Exception:
                pass
            raise RuntimeError("fill left %d rows with %s=%r; the exported JSON was re-filled" % (len(names), row_name, statuses.get(row_name)))
        if bool(p.get("save", True)):
            out["saved"] = bool(unreal.EditorAssetLibrary.save_loaded_asset(dt, False))
    names, statuses = live()
    out["statuses"] = statuses
    if bool(p.get("mirror_to_save_slot", True)):
        out["save_slot"] = _mirror(day, status, statuses, dry)
    return out
