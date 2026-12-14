"""Run python Design/check_story.py to check narrative constraints without Unreal."""
from pathlib import Path
import json
import re

root = Path(__file__).resolve().parent


def read(name):
    return json.loads((root / (name + ".json")).read_text(encoding="ascii"))


def check_line(t, limit):
    assert t.strip() == t and 0 < len(t) <= limit and t.isprintable(), t


def check_three(lines, limit):
    assert len(lines) == 3
    for line in lines:
        check_line(line, limit)


def check_story():
    prologues = read("origins")
    main = read("continuation")
    inserts = read("interludes")
    origin_echoes = read("origin_echoes")
    echoes = read("echoes")
    returns = read("payoffs")
    meetings = read("encounters")
    assert len(meetings) == 8 and all(s["act"] == 1 for s in meetings)
    assert len(prologues) == len(origin_echoes) == 7
    assert [s["act"] for s in main] == [3, 3, 3, 4, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7, 8]
    assert [s["act"] for s in inserts] == [4, 5, 5, 6, 7]
    assert len(returns) == 8
    for lines in returns:
        check_three(lines, 116)
    for group, notes in zip(prologues, origin_echoes):
        assert len(group) == len(notes) == 4
        assert all(s["act"] == 1 for s in group)
        for note in notes:
            check_three(note, 90)
    assert len({e["to"] for e in echoes}) == len(echoes)
    for e in echoes:
        assert 0 <= e["from"] < e["to"] < len(main)
        check_three(e["lines"], 90)
    scenes = main + inserts + [scene for route in prologues for scene in route]
    assert len({s["title"] for s in scenes + meetings}) == len(scenes) + len(meetings)
    for scene in scenes + meetings:
        check_line(scene["body"], 215)
        if scene["act"] <= 3:
            assert not re.search(r"\bJesus\b", json.dumps(scene), re.I), scene["title"]
        assert len({option["label"] for option in scene["options"]}) == 3
        for option in scene["options"]:
            check_line(option["label"], 48)
            check_line(option["result"], 125)
            for key, cap, floor in (("faction", 7, 0), ("delta", 2, -2), ("honor", 1, -1)):
                v = option[key]
                assert type(v) is int and floor <= v <= cap
    assert all(x["delta"] == x["honor"] == 0 for x in main[-1]["options"])
    for doc in [*root.glob("*.md"), root.parent / "STORY.md"]:
        for link in re.findall(r"\]\(([^)]+)\)", doc.read_text(encoding="utf8")):
            if not link.startswith(("http:", "https:", "#")):
                assert (doc.parent / link.split("#", 1)[0]).exists(), (doc, link)
    print(f"Verified {len(scenes)} scenes, {len(meetings)} encounters, {len(echoes) * 3} later callbacks, "
          f"{len(origin_echoes) * 12} prologue callbacks, {len(returns) * 3} reunions, "
          "disclosure timing, unscored final answers and local reference links.")


if __name__ == "__main__":
    check_story()
