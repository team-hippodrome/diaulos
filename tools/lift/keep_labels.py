#!/usr/bin/env python3 -I
"""Keeps the lifter's data splits when a newer decomp's map drops or moves labels.

    tools/lift/keep_labels.py <syms.json> <older syms.json>

The decomp's data migration turns labelled .data into function-scope statics (their names leave the link map) and
names new labels inside old objects. The lifter splits and types storage at map symbols, so either change re-cuts
storage the port's declarations were written against: a vanished label merges its data into the previous symbol's
storage, typed as that symbol (a word table can end up lifted as bytes), and a new label cuts off the tail of a typed
object. Deslop PRs keep the ROM byte-identical, so every address is the same in both maps: this keeps the older map's
symbols as the defining set; a name only the newer map has is kept when it sits at an address the older map already
cuts at, and left out otherwise (a D_<address> name the port's code uses still splits there). Rewrites <syms.json>."""
import json, sys

new, old = json.load(open(sys.argv[1])), json.load(open(sys.argv[2]))
kept = dropped = 0
absolute = set(old["absolute"]["provided"]) | set(new["absolute"]["provided"])
for img, v in new.items():
    if img not in old:
        continue
    od, op = dict(old[img]["defined"]), old[img]["provided"]
    # a label the newer map renamed (same address, new name) takes the new name
    new_at = {}
    for n, a in v["defined"].items():
        new_at.setdefault(a, []).append(n)
    # a name the newer map gives to another address (GeoNode_CreateScale was 0x80038A70, now 0x80038704) follows the
    # newer map; its old address is cut under the name it has now
    moved = {n: a for n, a in od.items() if v["defined"].get(n, a) != a}
    for n in moved:
        del od[n]
    vanished = [(n, a) for n, a in od.items() if n not in v["defined"]]
    for n, a in vanished + list(moved.items()):
        if a in new_at:
            fresh = [m for m in new_at[a] if m not in od]
            if fresh:
                if n not in moved:
                    del od[n]
                od[fresh[0]] = a
    for n, a in moved.items():
        if a not in od.values():
            od["D_%08X" % a] = a  # nothing has this address in the newer map: the cut stays
        print(f"{n} moved: {a:#x} -> {v['defined'][n]:#x}")
    bounds = set(od.values()) | set(op.values())
    prov = dict(op)
    for n, a in od.items():
        prov.setdefault(n, a)  # a renamed label's new name too: gen_lift.py looks names up in "provided"
    inside, split = {}, {}
    for name, addr in list(v["provided"].items()) + list(v["defined"].items()):
        if name in prov or name in od:
            continue
        if addr in bounds:
            prov[name] = addr  # a new name for an address the older map already cut at
        else:
            dropped += 1       # a new cut: left out (port code naming a D_<address> still splits there)
            if name in v["provided"] and "D_%08X" % addr in absolute:
                inside[name] = addr
            elif name in v["provided"] and not name.startswith("D_"):
                split[name] = addr
    kept += sum(1 for n in od if n not in v["defined"])
    v["defined"] = dict(od)
    v["provided"] = prov
    # The decomp's name for an address the older map assigns outright (D_841951D1 = 0x841951d1): like that D_ name, it
    # becomes an alias inside the storage around it and cuts nothing.
    new["absolute"]["provided"].update(inside)
    # The decomp's name for any other new cut: gen_lift.py cuts there if the port names it, like a D_<address> name.
    v["split"] = split
json.dump(new, open(sys.argv[1], "w"))
print(f"older map's cuts kept ({kept} labels the newer map lacks); {dropped} new cuts left out")
