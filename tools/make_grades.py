"""Render GRADES.md from grades.csv (stdlib only).

Usage: python tools/make_grades.py
"""
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FINAL_GRADE = "In progress"
CANVAS_CURRENT = "89.95%"  # Canvas "current score" (graded items only)

# Canvas assignment-group weights (% of the final grade).
WEIGHTS = {
    "Assignments": "2% (A1) + 5.6% each (A2, A3, A4, A6, A7)",
    "Homework Exercises": "12%",
    "Quizzes": "8%",
    "Exams": "15% each",
    "Projects": "10% each (+2% P2 extra credit)",
    "Verifications": "0% (ungraded check-ins)",
}


def pct(score, out_of):
    """Percent as a float, or None when the item has no score yet."""
    if not score or not out_of or float(out_of) == 0:
        return None
    return 100.0 * float(score) / float(out_of)


def main():
    with open(ROOT / "grades.csv", newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    order = []
    for r in rows:
        if r["category"] not in order:
            order.append(r["category"])

    out = ["# Grades — CS 3650 Computer Systems (Fall 2026)", ""]
    out.append("Generated from [`grades.csv`](grades.csv) by "
               "[`tools/make_grades.py`](tools/make_grades.py). Do not edit by hand.")
    out.append("")
    out.append("## Summary")
    out.append("")
    out.append("| Category | Weight | Graded | Average |")
    out.append("|---|---|---|---|")
    for cat in order:
        items = [r for r in rows if r["category"] == cat]
        vals = [p for p in (pct(r["score"], r["out_of"]) for r in items) if p is not None]
        avg = f"{sum(vals) / len(vals):.1f}%" if vals else "—"
        out.append(f"| {cat} | {WEIGHTS.get(cat, '')} | {len(vals)}/{len(items)} | {avg} |")
    out.append("")
    out.append("## All items")
    out.append("")
    out.append("| Category | Item | Score | Out of | % | Source |")
    out.append("|---|---|---|---|---|---|")
    for r in rows:
        name = f"[{r['item']}]({r['folder']})" if r["folder"] else r["item"]
        p = pct(r["score"], r["out_of"])
        out.append(f"| {r['category']} | {name} | {r['score'] or '—'} | {r['out_of']} | "
                   f"{f'{p:.1f}' if p is not None else '—'} | {r['source']} |")
    out.append("")
    out.append(f"**Final grade:** {FINAL_GRADE} (Canvas current score: {CANVAS_CURRENT}).")
    out.append("")
    out.append("Notes: scores marked Gradescope were entered manually from Gradescope "
               "(none for this course; every score here comes from Canvas). "
               "No slip days were charged on Canvas.")
    out.append("")
    (ROOT / "GRADES.md").write_text("\n".join(out), encoding="utf-8")


if __name__ == "__main__":
    main()
