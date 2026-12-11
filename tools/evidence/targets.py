#!/usr/bin/env python3 -I
"""The shared target list for coverage work: one entry per frontier gate (a reached caller whose call to an unreached
callee never ran, see frontier.py), plus one entry per source file for the unreached functions that have no gate
(reached only through tables or pointers). Agents pick work from it, claim it, and record the outcome, so nobody
re-derives the same call chain or retries a dead end someone already found.

Usage (the ledger defaults to $EVID_TARGETS or scratch/replay-coverage/targets/targets.json):
  targets.py build <frontier dir> [--callgraph callgraph.json]   rebuild from a new frontier.py run; keeps every
                                                                    entry's status, owner, route and notes
  targets.py list [--status open|claimed|reached|dead|all] [--area RX] [--class RX] [--owner NAME] [--top N]
  targets.py show ID
  targets.py claim ID... --by NAME          mark as being worked on (refused if someone else holds it)
  targets.py release ID... --by NAME
  targets.py reached ID... --route NAME     a route now reaches it (the next build confirms or reopens it)
  targets.py dead ID... --reason TEXT       unreachable, with why (a dead branch, hardware a replay can't fake, ...)
  targets.py note ID TEXT                   append a finding (what was tried, what state it needs)

IDs: "gate:<caller>><callee>" or "file:<source path>"; any unique substring of an ID works too.

Writes <ledger dir>/TARGETS.md next to the JSON after every change: open work ranked by functions unlocked.
build: a gate that is gone from the new frontier has been reached (status reached, route kept); a gate marked reached
that is still in the frontier is reopened with a note, since the route did not reach it after all.
"""
import argparse, collections, contextlib, datetime, fcntl, json, os, re, sys

DEFAULT = os.environ.get("EVID_TARGETS", os.path.join(os.environ.get("EVID_SCRATCH", os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "scratch", "replay-coverage"))), "targets", "targets.json"))


def now():
    return datetime.datetime.now().isoformat(timespec="seconds")


@contextlib.contextmanager
def ledger(path, write=True):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)  # two agents may edit at once
        data = json.load(open(path)) if os.path.exists(path) else {"targets": {}}
        yield data
        if write:
            tmp = path + ".tmp"
            json.dump(data, open(tmp, "w"), indent=1, sort_keys=True)
            os.replace(tmp, path)
            write_md(data, os.path.join(os.path.dirname(path), "TARGETS.md"))


def area_of(path):
    p = path.split("/")
    return "/".join(p[:3]) if len(p) > 3 and p[1] == "fragments" else path


def build(data, frontier_dir, cg_path):
    fr = json.load(open(os.path.join(frontier_dir, "frontier.json")))
    cg = json.load(open(cg_path))["functions"]
    proposals = {}
    pp = os.path.join(frontier_dir, "proposals.json")
    if os.path.exists(pp):
        for p in json.load(open(pp)):
            caller, _, callee = (p.get("gate") or "").partition(" -> ")  # "caller -> callee"
            proposals["gate:%s>%s" % (caller, callee)] = p.get("set")
    fresh = {}
    for g in fr["gates"]:
        tid = "gate:%s>%s" % (g["caller"], g["callee"])
        f = (cg.get(g["callee"]) or {}).get("file", "?")
        c = g.get("condition") or {}
        fresh[tid] = {"kind": "gate", "caller": g["caller"], "callee": g["callee"], "via": g.get("kind"),
                      "file": f, "caller_file": (cg.get(g["caller"]) or {}).get("file", "?"),
                      "line": c.get("line") or g.get("call_line"), "condition": c.get("text"),
                      "never": c.get("never"), "class": g.get("class"), "unlocks": g.get("unlocks", 1),
                      "proposal": proposals.get(tid)}
    by_file = collections.defaultdict(list)
    for fn in fr["no_gate"]:
        by_file[(cg.get(fn) or {}).get("file", "?")].append(fn)
    for f, fns in by_file.items():
        fresh["file:" + f] = {"kind": "file", "file": f, "functions": sorted(fns), "unlocks": len(fns),
                              "class": "no gate (tables or pointers)"}
    old = data["targets"]
    keep = ("status", "owner", "route", "notes", "reason", "updated")
    out = {}
    for tid, t in fresh.items():
        prev = old.get(tid, {})
        t.update({k: prev[k] for k in keep if k in prev})
        t.setdefault("status", "open")
        t.setdefault("notes", [])
        if t["status"] == "reached":  # still in the frontier: the route did not get there
            t["notes"].append("%s reopened: still unreached in %s (route %s)" % (now(), frontier_dir, t.get("route")))
            t["status"] = "open"
        out[tid] = t
    for tid, prev in old.items():
        if tid in out:
            continue
        if prev.get("kind") == "file":
            continue  # its functions were all reached or moved behind a gate
        if prev.get("status") != "dead":
            prev["status"] = "reached"
            prev.setdefault("route", "?")
        prev["notes"] = prev.get("notes", []) + ["%s gone from the frontier in %s" % (now(), frontier_dir)]
        out[tid] = prev
    data["targets"] = out
    data["frontier"] = os.path.abspath(frontier_dir)
    data["built"] = now()
    data["totals"] = {"gates": len(fr["gates"]), "no_gate": len(fr["no_gate"]), "unreached": len(fr["unreached"])}


def find(data, key):
    if key in data["targets"]:
        return key
    hits = [t for t in data["targets"] if key in t]
    if len(hits) != 1:
        sys.exit("%s: %s" % (key, "no target" if not hits else "ambiguous: " + ", ".join(hits[:8])))
    return hits[0]


def line(tid, t):
    s = "%-5d %-8s %s" % (t["unlocks"], t["status"] + ("(" + t["owner"] + ")" if t.get("owner") else ""), tid)
    if t["kind"] == "gate":
        s += "  [%s] %s:%s  never %s: %s" % (t.get("class"), t.get("caller_file"), t.get("line"), t.get("never"),
                                            t.get("condition"))
    return s


def write_md(data, path):
    T = data["targets"]
    st = collections.Counter(t["status"] for t in T.values())
    open_unl = sum(t["unlocks"] for t in T.values() if t["status"] in ("open", "claimed"))
    dead_unl = sum(t["unlocks"] for t in T.values() if t["status"] == "dead")
    o = ["# Coverage targets", "",
         "Built %s from `%s`. %s." % (data.get("built"), data.get("frontier"),
                                      ", ".join("%d %s" % (n, s) for s, n in sorted(st.items()))),
         "Functions behind open or claimed targets: %d; behind dead ones: %d." % (open_unl, dead_unl), "",
         "Use `tools/evidence/targets.py` to claim, record and list; don't edit this file.", ""]
    areas = collections.defaultdict(lambda: [0, 0, 0])
    for t in T.values():
        a = areas[area_of(t["file"])]
        if t["status"] in ("open", "claimed"):
            a[0] += t["unlocks"]
            a[1] += 1
        elif t["status"] == "dead":
            a[2] += t["unlocks"]
    o += ["## Open work by area", "", "| area | functions behind open targets | targets | dead |", "|---|---|---|---|"]
    for a, (u, n, d) in sorted(areas.items(), key=lambda x: -x[1][0]):
        if u or d:
            o.append("| %s | %d | %d | %d |" % (a, u, n, d))
    for status in ("claimed", "open", "dead"):
        rows = sorted(((tid, t) for tid, t in T.items() if t["status"] == status), key=lambda x: -x[1]["unlocks"])
        if not rows:
            continue
        o += ["", "## %s (%d)" % (status, len(rows)), ""]
        for tid, t in rows[:300]:
            extra = ""
            if t["kind"] == "gate":
                extra = " — `%s` (%s:%s, never %s) [%s]" % (t.get("condition"), t.get("caller_file"), t.get("line"),
                                                          t.get("never"), t.get("class"))
                if t.get("proposal"):
                    extra += " — try `--set %s`" % t["proposal"]
            if t.get("owner"):
                extra += " — **%s**" % t["owner"]
            if t.get("reason"):
                extra += " — %s" % t["reason"]
            o.append("- %d `%s`%s" % (t["unlocks"], tid, extra))
        if len(rows) > 300:
            o.append("- … %d more (`targets.py list --status %s`)" % (len(rows) - 300, status))
    open(path, "w").write("\n".join(o) + "\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ledger", default=DEFAULT)
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build"); b.add_argument("frontier"); b.add_argument(
        "--callgraph", default=os.path.join(os.environ.get("EVID_SCRATCH", os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "scratch", "replay-coverage"))), "callgraph.json"))
    l = sub.add_parser("list")
    l.add_argument("--status", default="open"); l.add_argument("--area"); l.add_argument("--class", dest="cls")
    l.add_argument("--owner"); l.add_argument("--top", type=int, default=40)
    s = sub.add_parser("show"); s.add_argument("id")
    for name in ("claim", "release"):
        p = sub.add_parser(name); p.add_argument("ids", nargs="+"); p.add_argument("--by", required=True)
    r = sub.add_parser("reached"); r.add_argument("ids", nargs="+"); r.add_argument("--route", required=True)
    d = sub.add_parser("dead"); d.add_argument("ids", nargs="+"); d.add_argument("--reason", required=True)
    n = sub.add_parser("note"); n.add_argument("id"); n.add_argument("text")
    a = ap.parse_args()

    readonly = a.cmd in ("list", "show")
    with ledger(a.ledger, write=not readonly) as data:
        if a.cmd == "build":
            build(data, a.frontier, a.callgraph)
            st = collections.Counter(t["status"] for t in data["targets"].values())
            print("%d targets: %s" % (len(data["targets"]), dict(st)))
            return
        T = data["targets"]
        if a.cmd == "list":
            rows = [(tid, t) for tid, t in T.items()
                    if (a.status == "all" or t["status"] == a.status)
                    and (not a.area or re.search(a.area, t["file"]) or re.search(a.area, t.get("caller_file", "")))
                    and (not a.cls or re.search(a.cls, t.get("class") or ""))
                    and (not a.owner or t.get("owner") == a.owner)]
            rows.sort(key=lambda x: -x[1]["unlocks"])
            for tid, t in rows[:a.top]:
                print(line(tid, t))
            print("(%d of %d shown; %d functions behind them)" % (min(a.top, len(rows)), len(rows),
                                                                  sum(t["unlocks"] for _, t in rows)))
            return
        if a.cmd == "show":
            tid = find(data, a.id)
            print(json.dumps({tid: T[tid]}, indent=1))
            return
        if a.cmd == "note":
            # A note is harmless, so a key that matches several targets (a function name) notes them all.
            tids = [a.id] if a.id in T else [t for t in T if a.id in t]
            if not tids:
                sys.exit("%s: no target" % a.id)
            for tid in tids:
                T[tid]["notes"].append("%s %s" % (now(), a.text))
                T[tid]["updated"] = now()
                print("%s: noted" % tid)
            return
        for key in a.ids:
            tid = find(data, key)
            t = T[tid]
            if a.cmd == "claim":
                if t["status"] == "claimed" and t.get("owner") not in (None, a.by):
                    print("%s: held by %s, skipped" % (tid, t["owner"]))
                    continue
                if t["status"] in ("dead", "reached"):
                    print("%s: already %s (%s), skipped" % (tid, t["status"], t.get("reason") or t.get("route")))
                    continue
                t["status"], t["owner"] = "claimed", a.by
            elif a.cmd == "release":
                if t.get("owner") == a.by and t["status"] == "claimed":
                    t["status"] = "open"
                    t.pop("owner", None)
            elif a.cmd == "reached":
                t["status"], t["route"] = "reached", a.route
                t.pop("owner", None)
            elif a.cmd == "dead":
                t["status"], t["reason"] = "dead", a.reason
                t.pop("owner", None)
            t["updated"] = now()
            print("%s: %s" % (tid, t["status"]))


if __name__ == "__main__":
    main()
