"""Tests for the data checker. Run: python -m unittest tools/test_build_data.py"""
import copy
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_data as bd  # noqa: E402

REG = {"HYP-01": "abstract", "END-01": "full text (partial)"}
OK = {"id": "rate_x", "value": 1.0, "unit": "kg", "min": 0.5, "max": 2.0, "label": "Evidence", "source": ["END-01"], "reason": ""}


def check(**change):
    p = copy.deepcopy(OK)
    p.update(change)
    return bd.check_parameter([p], REG)


class ParameterTests(unittest.TestCase):
    def test_valid(self):
        self.assertEqual(check(), [])

    def test_without_source(self):
        self.assertIn("needs a source", check(source=[])[0])

    def test_estimate_without_source(self):
        self.assertIn("needs a source", check(label="Estimate", source=[], reason="x")[0])

    def test_unknown_source(self):
        self.assertIn("is not in the register", check(source=["ABC-99"])[0])

    def test_assumption_without_reason(self):
        self.assertIn("needs a reason", check(label="Assumption", source=[], reason=" ")[0])

    def test_wrong_label(self):
        self.assertIn("label", check(label="Fact")[0])

    def test_out_of_range(self):
        self.assertIn("outside", check(value=3.0)[0])

    def test_not_a_number(self):
        for x in (float("nan"), float("inf"), "1", True, None):
            self.assertTrue(check(value=x), x)

    def test_without_unit(self):
        self.assertIn("unit", check(unit="")[0])

    def test_id_is_not_a_cpp_name(self):
        self.assertIn("id", check(id="rate-x")[0])

    def test_duplicate_id(self):
        self.assertIn("duplicate", bd.check_parameter([OK, OK], REG)[0])

    def test_missing_or_unknown_key(self):
        p = copy.deepcopy(OK)
        del p["max"]
        self.assertIn("key", bd.check_parameter([p], REG)[0])
        self.assertIn("key", check(remark="x")[0])

    def test_evidence_from_abstracts_must_be_marked(self):
        self.assertIn("number_in_abstract", check(source=["HYP-01"])[0])
        self.assertEqual(check(source=["HYP-01"], number_in_abstract=True), [])

    def test_real_data_is_valid(self):
        self.assertEqual(bd.check_all(bd.read_all(bd.ROOT)), [])


if __name__ == "__main__":
    unittest.main()
