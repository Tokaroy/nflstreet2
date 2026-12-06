import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import progress


class PartialSdkUnits(unittest.TestCase):
    """A partly linked SDK unit keeps its whole sdk.json extents; progress credits only its linked
    ranges and shows the rest as the file's candidate range (AGENTS.md:32)."""

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "config/GN7E69-rev0").mkdir(parents=True)
        self.sdk = [{"name": "src/dolphin/gx/GXPerf.c", "source": "src/dolphin/gx/GXPerf.c", "library": "GX",
                     "evidence": "e", "sections": [
                         {"section": ".text", "start": "0x80001000", "end": "0x80001100", "evidence": "e"},
                         {"section": ".data", "start": "0x80002000", "end": "0x80002040", "evidence": "e"}]},
                    {"name": "src/dolphin/os/OS.c", "source": "src/dolphin/os/OS.c", "library": "OS",
                     "evidence": "e", "sections": [
                         {"section": ".text", "start": "0x80001100", "end": "0x80001200", "evidence": "e"}]}]
        self.measured = [{"source": "src/dolphin/gx/GXPerf.c", "sections": [
                              {"start": "0x80001000", "end": "0x800010C0"},
                              {"start": "0x80002000", "end": "0x80002030"}]},
                         {"source": "src/dolphin/os/OS.c", "sections": [
                              {"start": "0x80001100", "end": "0x80001180"}]}]

    def register(self, *sources):
        (self.root / "config/GN7E69-rev0/comparisons.json").write_text(
            json.dumps({"units": [{"source": source} for source in sources]}))

    def test_registered_partial_unit_is_split_at_its_linked_ranges(self):
        self.register("src/dolphin/gx/GXPerf.c")
        result = progress.partial_sdk_units(self.sdk, self.measured, self.root)
        by_name = {unit["name"]: unit for unit in result}
        self.assertEqual([(e["start"], e["end"]) for e in by_name["src/dolphin/gx/GXPerf.c"]["sections"]],
                         [("0x80001000", "0x800010C0"), ("0x80002000", "0x80002030")])
        candidate = by_name["Candidate / src/dolphin/gx/GXPerf.c"]
        self.assertTrue(candidate["candidate"])
        self.assertNotIn("source", candidate)
        self.assertEqual([(e["start"], e["end"]) for e in candidate["sections"]],
                         [("0x800010C0", "0x80001100"), ("0x80002030", "0x80002040")])
        # A unit without registered comparisons keeps its whole extents (and stays partly linked).
        self.assertIs(by_name["src/dolphin/os/OS.c"], self.sdk[1])

    def test_unregistered_or_unlinked_units_are_unchanged(self):
        self.register()
        self.assertEqual(progress.partial_sdk_units(self.sdk, self.measured, self.root), self.sdk)
        self.register("src/dolphin/gx/GXPerf.c")
        self.assertEqual(progress.partial_sdk_units(self.sdk, [], self.root), self.sdk)

    def test_wholly_linked_unit_is_unchanged(self):
        self.register("src/dolphin/os/OS.c")
        measured = [{"source": "src/dolphin/os/OS.c", "sections": [{"start": "0x80001100", "end": "0x80001200"}]}]
        self.assertEqual(progress.partial_sdk_units(self.sdk, measured, self.root), self.sdk)


if __name__ == "__main__":
    unittest.main()
