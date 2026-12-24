"""Checks data/ and turns it into a C++ header. A single number without a source or label fails the build.

Usage: python tools/build_data.py          (check only)
       python tools/build_data.py OUTPUT/  (check, then write OUTPUT/forma/data_gen.hpp)
"""
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LABELS = ("Evidence", "Estimate", "Assumption", "Simplification")
REQUIRED = {"id", "value", "unit", "min", "max", "label", "source", "reason"}
OPTIONAL = {"number_in_abstract"}
NAME = re.compile(r"^[a-z][a-z0-9_]*$")


def number(x):
    return isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x)


def check_base(name, x, reg):
    """The same label and source rules for parameters, lifts and mechanisms."""
    error = []
    if x["label"] not in LABELS:
        error.append(f"{name}: unknown label '{x['label']}'")
    if x["label"] in ("Evidence", "Estimate") and not x["source"]:
        error.append(f"{name}: label {x['label']} needs a source")
    if x["label"] in ("Assumption", "Simplification") and not x["reason"].strip():
        error.append(f"{name}: label {x['label']} needs a reason")
    error += [f"{name}: source {s} is not in the register" for s in x["source"] if s not in reg]
    return error


def check_parameter(items, reg):
    error, seen = [], set()
    for p in items:
        name = str(p.get("id", "?"))
        missing, unknown = REQUIRED - p.keys(), p.keys() - REQUIRED - OPTIONAL
        if missing or unknown:
            error.append(f"{name}: missing keys {sorted(missing)}, unknown keys {sorted(unknown)}")
            continue
        if not NAME.match(name):
            error.append(f"{name}: id must be lowercase letters, digits and underscores")
        if name in seen:
            error.append(f"{name}: duplicate id")
        seen.add(name)
        if not all(number(p[k]) for k in ("value", "min", "max")):
            error.append(f"{name}: value, min and max must be finite numbers")
        elif not p["min"] <= p["value"] <= p["max"]:
            error.append(f"{name}: value {p['value']} outside {p['min']}..{p['max']}")
        if not str(p["unit"]).strip():
            error.append(f"{name}: empty unit (write '1' for ratios)")
        base = check_base(name, p, reg)
        error += base
        if not base and p["label"] == "Evidence" and not p.get("number_in_abstract") \
                and all(reg[s] == "abstract" for s in p["source"]):
            error.append(f"{name}: every source was read as an abstract only; set number_in_abstract if the number is printed there")
    return error


def check_content(muscle, lift, mechanism, reg):
    error = []
    muscle_ids = [o["id"] for o in muscle["muscle"]]
    if len(muscle_ids) != 21 or len(set(muscle_ids)) != 21:
        error.append(f"muscles: there must be 21 unique groups, found {len(set(muscle_ids))}")
    for o in muscle["muscle"]:
        if o["region"] not in ("upper", "middle", "lower") or not (number(o["share"]) and o["share"] > 0):
            error.append(f"muscle {o['id']}: invalid region or share")
    total = sum(o["share"] for o in muscle["muscle"])
    if not 0.90 <= total <= 1.0:
        error.append(f"muscles: shares add up to {total:.3f}, must be 0.90 to 1.00")
    error += check_base("muscle", muscle, reg)
    for g in lift["lift"]:
        error += check_base(f"lift {g['id']}", g, reg)
        role = g["primary"] + g["assist"]
        error += [f"lift {g['id']}: unknown muscle {o}" for o in role if o not in muscle_ids]
        if not g["primary"] or len(set(role)) != len(role):
            error.append(f"lift {g['id']}: no prime movers, or a muscle is listed twice")
        if g["curve"] not in ("general", "bench", "legpress") or not (number(g["coefficient"]) and g["coefficient"] > 0):
            error.append(f"lift {g['id']}: invalid curve or coefficient")
    for m in mechanism["mechanism"]:
        error += check_base(f"mechanism {m['id']}", m, reg)
        if not m["explanation"].strip():
            error.append(f"mechanism {m['id']}: empty explanation")
    for name, items in (("lift", lift["lift"]), ("mechanism", mechanism["mechanism"])):
        if len({x["id"] for x in items}) != len(items):
            error.append(f"{name}: duplicate id")
    return error


def read_all(root):
    def read(p):
        return json.loads(p.read_text(encoding="utf8"))
    par = []
    for b in sorted((root / "data/params").glob("*.json")):
        par += [dict(p, _group=b.stem) for p in read(b)["parameter"]]
    content = root / "data/content"
    reg = {e["id"]: e["access"] for e in read(root / "docs/research/evidence-register.json")["entries"]}
    return {"parameter": par, "muscle": read(content / "muscles.json"), "lift": read(content / "lifts.json"),
            "mechanism": read(content / "mechanisms.json"), "register": reg}


def check_all(d):
    par = [{k: v for k, v in p.items() if k != "_group"} for p in d["parameter"]]
    return check_parameter(par, d["register"]) + check_content(d["muscle"], d["lift"], d["mechanism"], d["register"])


def text(s):
    """C++ literal; json.dumps produces escapes that are also valid in C++ for ASCII text."""
    return json.dumps(str(s), ensure_ascii=True)


def make_header(d):
    P, O, G, M = d["parameter"], d["muscle"]["muscle"], d["lift"]["lift"], d["mechanism"]["mechanism"]
    full_texts = {s for s, a in d["register"].items() if a != "abstract"}
    b = ["// GENERATED BY tools/build_data.py. DO NOT EDIT BY HAND.", "#pragma once", "#include <array>", "",
         "namespace forma {", "", "enum class Label { Evidence, Estimate, Assumption, Simplification };", "", "struct Params {"]
    b += [f"    double {p['id']} = {float(p['value'])!r};  // {p['unit']}; {p['label']}" for p in P]
    b += ["};", "", "struct ParamInfo {",
          "    const char* id; const char* group; const char* unit; double min; double max; Label label;",
          "    const char* source; const char* reason; bool full_text; double Params::*member;", "};",
          f"inline constexpr std::array<ParamInfo, {len(P)}> kParamInfo{{{{"]
    for p in P:
        full = "true" if any(s in full_texts for s in p["source"]) else "false"
        b.append(f"    {{{text(p['id'])}, {text(p['_group'])}, {text(p['unit'])}, {float(p['min'])!r}, {float(p['max'])!r}, "
                 f"Label::{p['label']}, {text(', '.join(p['source']))}, {text(p['reason'])}, {full}, &Params::{p['id']}}},")
    b += ["}};", "", "enum class Muscle {" + ", ".join(o["id"] for o in O) + "};", f"inline constexpr int kMuscleCount = {len(O)};",
          "enum class Region { upper, middle, lower };",
          "struct MuscleInfo { const char* id; const char* name; Region region; double share; };",
          "inline constexpr std::array<MuscleInfo, kMuscleCount> kMuscle{{"]
    b += [f"    {{{text(o['id'])}, {text(o['name'])}, Region::{o['region']}, {float(o['share'])!r}}}," for o in O]
    b += ["}};", "", "enum class RepCurve { general, bench, legpress };",
          "enum class Lift {" + ", ".join(g["id"] for g in G) + "};", f"inline constexpr int kLiftCount = {len(G)};",
          "/// role: 2 = prime mover, 1 = assisting muscle, 0 = not involved",
          "struct LiftInfo { const char* id; const char* name; double coefficient; double body_share;",
          "                     RepCurve curve; Region region; std::array<int, kMuscleCount> role; };",
          "inline constexpr std::array<LiftInfo, kLiftCount> kLift{{"]
    for g in G:
        role = ", ".join("2" if o["id"] in g["primary"] else "1" if o["id"] in g["assist"] else "0" for o in O)
        b.append(f"    {{{text(g['id'])}, {text(g['name'])}, {float(g['coefficient'])!r}, {float(g['body_share'])!r}, "
                 f"RepCurve::{g['curve']}, Region::{g['region']}, {{{role}}}}},")
    b += ["}};", "", "enum class Mechanism {" + ", ".join(m["id"] for m in M) + "};", f"inline constexpr int kMechanismCount = {len(M)};",
          "struct MechanismInfo { const char* id; Label label; const char* source; const char* explanation; };",
          "inline constexpr std::array<MechanismInfo, kMechanismCount> kMechanism{{"]
    b += [f"    {{{text(m['id'])}, Label::{m['label']}, {text(', '.join(m['source']))}, {text(m['explanation'])}}}," for m in M]
    b += ["}};", "", "}  // namespace forma", ""]
    return "\n".join(b)


def main(arg):
    d = read_all(ROOT)
    error = check_all(d)
    if error:
        print("DATA REJECTED:\n  " + "\n  ".join(error), file=sys.stderr)
        return 1
    if arg:
        target = Path(arg[0]) / "forma" / "data_gen.hpp"
        target.parent.mkdir(parents=True, exist_ok=True)
        header = make_header(d)
        if not target.exists() or target.read_text(encoding="ascii") != header:
            target.write_text(header, encoding="ascii", newline="\n")
    print(f"valid data: {len(d['parameter'])} parameters, {len(d['lift']['lift'])} lifts, {len(d['mechanism']['mechanism'])} mechanisms")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
