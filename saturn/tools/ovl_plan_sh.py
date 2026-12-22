#!/usr/bin/env python3
"""ovl_plan_sh.py - the PS1's overlay planner (ps1/tools/ovl_plan.py) on SH-2 objects (docs/SATURN.md, S3b).

    ovl_plan_sh.py [ovl_plan.py options] OBJ...

ovl_plan.py decides from the relocations which sections are calls and which take an address (an address that
escapes may be called later by anyone, so its function stays resident). On MIPS the two are different relocations
(R_MIPS_26 for a jal; HI16/LO16/32 for an address). On the SH-2 both are an R_SH_DIR32 in a literal pool, so the
compiler is asked instead: saturn/Makefile `ovl-report` builds an analysis copy of the core with the same flags plus
-fdump-ipa-cgraph, whose call graph lists, per file, the functions whose address the file takes ("Referring: ...
(addr)"). So an R_SH_DIR32 in a code section to a function is

  * a call (given to ovl_plan.py as R_MIPS_26) unless that file takes the function's address,
  * an address (R_MIPS_32: it escapes, as on MIPS) when it does (a clone such as foo.constprop.0 counts as foo).

An R_SH_DIR32 in a data section is an address (R_MIPS_32), as on MIPS. The objects are the game's own (same flags).
Everything else (the groups, guards, holds, strings, scenes) is ovl_plan.py's own, unchanged. Stdlib only.
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "ps1", "tools"))
import ovl_plan as ovl  # noqa: E402


# MIPS puts small data in .sdata (-G8), and ovl_plan.py names one such table: the house's save chunk, which the
# resident save code calls at any time (it stays resident: .sdata is never an overlay kind). Same name here.
SDATA = {".rodata.doomo_save_ext_home": ".sdata.doomo_save_ext_home"}


def addr_taken(obj):
    """the functions whose address the object's file takes in its code (-fdump-ipa-cgraph, next to the object);
    an address in a data table is the table's relocation, not this"""
    stem = obj[:-2] if obj.endswith(".o") else obj
    dumps = [d for d in os.listdir(os.path.dirname(obj) or ".")
             if d.startswith(os.path.basename(stem) + ".") and d.endswith(".cgraph")]
    if not dumps:
        raise SystemExit("ovl_plan_sh: no call graph dump for %s (build it with saturn/Makefile ovl-report)" % obj)
    taken = set()
    for d in dumps:
        kind, refs, node = {}, [], None          # an address taken by a function (a table's entries are data)
        for line in open(os.path.join(os.path.dirname(obj), d), encoding="utf-8", errors="replace"):
            m = re.match(r"(\S+)/(\d+) \(", line)
            if m:
                node = m.group(1) + "/" + m.group(2)
            elif node and line.startswith("  Type:"):
                kind[node] = line.split()[1]
            elif node and line.startswith("  Referring:"):
                refs += [(node, r) for r in re.findall(r"(\S+/\d+) \(addr\)", line)]
        for target, by in refs:
            if kind.get(by) == "function":
                taken.add(target.rsplit("/", 1)[0])
    return taken


class ShObj(ovl.Obj):
    def __init__(self, path, readelf):
        self.path = path
        self.secs = {}
        self.syms = []
        self.rels = collections.defaultdict(list)
        out = ovl.run([readelf, "-S", "-s", "-r", "-W", path])
        secpos = {}
        raw = collections.defaultdict(list)       # section -> [(offset, type, sym, addend)]
        mode = cur = None
        for line in out.splitlines():
            if line.startswith("Section Headers:"):
                mode = "S"; continue
            if line.startswith("Symbol table"):
                mode = "s"; continue
            if line.startswith("Relocation section"):
                mode = "r"
                cur = re.search(r"'\.rela?(\S*)'", line).group(1)
                cur = SDATA.get(cur, cur)
                continue
            if mode == "S":
                m = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+(\S*)",
                             line)
                if m:
                    name = SDATA.get(m.group(2), m.group(2))
                    self.secs[int(m.group(1))] = (name, int(m.group(4), 16), "A" in m.group(5))
                    secpos[m.group(2)] = int(m.group(3), 16)
            elif mode == "s":
                m = re.match(r"\s*(\d+):\s+([0-9a-f]+)\s+\d+\s+(\w+)\s+(\w+)\s+\w+\s+(\w+)\s*(\S*)", line)
                if m:
                    ndx = int(m.group(5)) if m.group(5).isdigit() else m.group(5)
                    name = m.group(6)
                    if name.startswith("_") and m.group(3) != "SECTION":
                        name = name[1:]           # sh-elf puts a '_' before every C name
                    self.syms.append((name, ndx, m.group(4), m.group(3), int(m.group(2), 16)))
            elif mode == "r":
                m = re.match(r"([0-9a-f]+)\s+[0-9a-f]+\s+(R_SH_\w+)(?:\s+[0-9a-f]+\s+(\S+)\s*([+-])\s*([0-9a-f]+))?",
                             line)
                if m:
                    add = int(m.group(5), 16) if m.group(5) else 0
                    if m.group(4) == "-":
                        add = -add
                    sym = m.group(3)
                    if sym and sym.startswith("_"):
                        sym = sym[1:]
                    raw[cur].append((int(m.group(1), 16), m.group(2), sym, add))
        taken = addr_taken(path)
        for sec, lst in raw.items():
            text = sec.startswith(".text")
            for o, t, sym, a in lst:
                if t != "R_SH_DIR32" or not sym:
                    continue
                fn = sym[len(".text."):] if sym.startswith(".text.") else sym
                fn = re.sub(r"\.(constprop|isra|part|cold|lto_priv)\.\d+.*$", "", fn)
                call = text and fn not in taken
                self.rels[sec].append(("R_MIPS_26" if call else "R_MIPS_32", sym))
        self.secname = {i: s[0] for i, s in self.secs.items()}
        self.symsec = {}
        self.globals = {}
        self.weak = set()
        for name, ndx, bind, typ, val in self.syms:
            if not isinstance(ndx, int) or ndx == 0:
                continue
            sec = self.secname.get(ndx)
            if sec is None:
                continue
            if typ == "SECTION":
                self.symsec.setdefault(sec, sec)
            if name:
                self.symsec.setdefault(name, sec)
                if bind in ("GLOBAL", "WEAK"):
                    self.globals[name] = sec
                    if bind == "WEAK":
                        self.weak.add(name)


def saturn_tables():
    """ovl_plan.py's PS1-only tables: the PS1 platform files it names are not in a Saturn build"""
    ovl.BORROW = ()                  # the PS1 world renderer's .bss lent to the house, creator and studio groups
    # (BORROW_GROUPS stays: the house parts (PARTS) are planned in those groups; with nothing lent, they borrow 0 B)
    ovl.PLAT_GROUPS = {}             # ps1/src/model.c joins the combat group
    ovl.GUARDED = ()                 # the PS1 3D view's guarded call into model.c


SLOT = 0x00200000                    # the overlay slot: the start of the low work RAM (saturn.ld)


def saturn_ld(ps1_ld, out):
    """saturn.ld's overlay slot (INCLUDEd first, so these sections are matched before saturn.ld's own patterns), made
    from the OVERLAY statement of the PS1 script that ovl_plan.py wrote for the same plan"""
    lines = open(ps1_ld).read().splitlines()
    i = next(k for k, l in enumerate(lines) if l.strip().startswith("OVERLAY __ovl_slot"))
    j = next(k for k in range(i, len(lines)) if lines[k].strip() == "} > APP_RAM")
    tail = [l for l in lines[j + 1:] if "SP3:" in l]
    L = ["/* generated by saturn/tools/ovl_plan_sh.py from ps1/tools/ovl_plan.py's plan - do not edit.",
         " * The scene overlay slot in the low work RAM (docs/SATURN.md S3b): every group is linked at the same address;",
         " * saturn/src/overlay.c reads the one a scene needs from OVL.BIN (saturn/tools/ovl_pack_sat.py). The load",
         " * addresses are outside RAM and the boot image leaves the groups out (tools/objcopy_boot.sh). */",
         "__ovl_slot = 0x%08X;" % SLOT,
         "OVERLAY __ovl_slot : NOCROSSREFS AT (0x30000000) {"]
    L += [l.replace("\t\t", "    ", 1) for l in lines[i + 1:j]]
    L.append("}")
    L += [l.strip() for l in tail]
    L.append("/* whole sectors: the CD reads 2048-byte units into the slot */")
    L.append(". = __ovl_slot + ((. - __ovl_slot + 2047) & ~2047);")
    L.append("__ovl_slot_end = .;")
    with open(out, "w") as f:
        f.write("\n".join(L) + "\n")


if __name__ == "__main__":
    ovl.Obj = ShObj
    saturn_tables()
    args = sys.argv[:]
    sat_ld = None
    if "--sat-ld" in args:                # write saturn.ld's slot (via --out-ld's PS1 script, kept next to it)
        k = args.index("--sat-ld")
        sat_ld = args[k + 1]
        del args[k:k + 2]
        args[1:1] = ["--out-ld", sat_ld + ".ps1"]
    rc = ovl.main(args)
    if rc == 0 and sat_ld:
        saturn_ld(sat_ld + ".ps1", sat_ld)
    sys.exit(rc)
