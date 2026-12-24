"""Builds docs/research/evidence-register.md from evidence-register.json. Edit the JSON, then run this script."""
import json
from pathlib import Path

RESEARCH = Path(__file__).resolve().parent.parent / "docs" / "research"
SECTIONS = {"HYP": "Hypertrophy", "STR": "Strength", "DET": "Detraining and muscle memory", "CON": "Concurrent training",
            "END": "Energy and body weight", "NUT": "Nutrition", "SLP": "Sleep", "FAT": "Fatigue", "INJ": "Injury and tissue",
            "CAR": "Cardiovascular", "HEA": "Health and environment", "AAS": "Anabolic-androgenic steroids", "SUP": "Supplements",
            "PSY": "Psychology", "ANT": "Anthropometry and genetics", "BIO": "Biomechanics", "MET": "Methodology"}
HEAD = """# FORMA evidence register

Version {version}, {date}. {n} sources. This file is generated from `evidence-register.json` by `tools/build_register.py`; edit the JSON, not this file.

Titles, authors, journals, years and DOIs were taken directly from PubMed. No entry was marked as retracted when it was retrieved.

**Please note:** most sources have only been read at abstract level. The *Read as* column says which. The full text must be read before a number enters the code. "See source" means the detail is not in the abstract and has not been extracted yet.

| Grade | Meaning in this project |
|---|---|
| A | Meta-analysis, consensus, guideline or established method with consistent results |
| B | Fairly strong study or review with clear limitations |
| C | Small sample, early data or results that are not yet uniform |

The grades are an internal judgement inspired by GRADE (MET-01), not a formal GRADE assessment.
"""


def link(e):
    if e["doi"]:
        safe = e["doi"].replace("<", "%3C").replace(">", "%3E")
        return f"[{e['doi']}](https://doi.org/{safe})"
    return f"DOI not listed in PubMed; [PMID {e['pmid']}](https://pubmed.ncbi.nlm.nih.gov/{e['pmid']}/)"


def build(reg):
    out = [HEAD.format(version=reg["version"], date=reg["date"], n=len(reg["entries"]))]
    for key, title in SECTIONS.items():
        out += [f"## {title}", "", "| ID | Source | Grade | Design and population | Finding used | Limitations | Used for | Read as |",
                "|---|---|---|---|---|---|---|---|"]
        for e in sorted((e for e in reg["entries"] if e["id"][:3] == key), key=lambda e: e["id"]):
            pop = "" if e["population"] == "-" else "; " + e["population"]
            out.append(f"| {e['id']} | {e['authors']} ({e['year']}). {e['title']}. *{e['journal']}*. {link(e)} | {e['grade']} "
                       f"| {e['design']}{pop} | {e['finding']} | {e['limitations']} | {e['used_for']} | {e['access']} |")
        out.append("")
    return "\n".join(out)


if __name__ == "__main__":
    reg = json.loads((RESEARCH / "evidence-register.json").read_text(encoding="utf8"))
    unknown = {e["id"] for e in reg["entries"] if e["id"][:3] not in SECTIONS}
    assert not unknown, f"no section for {unknown}"
    (RESEARCH / "evidence-register.md").write_text(build(reg), encoding="utf8", newline="\n")
    print(f"{len(reg['entries'])} sources written to evidence-register.md")
