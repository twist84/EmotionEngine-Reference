"""Synthetic controls for hazard projections, not instruction execution."""
import unittest

from compare_zword_effects import compare, project
from compare_zword_operands import CONTEXT


def operand(raw, access, kind="gpr"):
    return {"name": "test", "kind": kind, "raw": raw, "access": access,
            "width": 5, "effective_width": 0}


def observation(name, operands, reads, writes, fixed=1, spelling=None):
    native = {"word": 2, "fixed_fields": fixed, **dict.fromkeys(CONTEXT, 0),
              "instruction": {"raw": 2, "mnemonic": name, "identity": "synthetic", "domain": "r5900",
                              "status": "recognized", "support_status": "unknown", "operands": operands,
                              "implicit_operands": "", "effect_hints": ""}}
    peer = {"word": 2, "observed": {"text": spelling or name, "reads": reads, "writes": writes,
                                     "delayed_write": None, "operation": "Opaque"}}
    return native, peer


class EffectProjection(unittest.TestCase):
    def test_zero_and_merge(self):
        args = observation("lwl", [operand(0, "read"), operand(5, "read_write")], 32, 32)
        self.assertEqual(compare(*args)["comparison"], "explicit_mask_match")
        self.assertEqual(project({"mnemonic": "add", "operands": [operand(0, "write")]})["potential_writes"], 0)

    def test_implicit_link(self):
        for name in ("jal", "bltzal", "bgezal", "bltzall", "bgezall"):
            row = compare(*observation(name, [], 0, 1 << 31))
            self.assertEqual(row["comparison"], "potential_write_projection")
            self.assertEqual(row["native"]["implicit_link_writes"], 1 << 31)
            self.assertFalse(row["explicit_mask_equal"])

    def test_conditional(self):
        row = compare(*observation("movz", [operand(3, "conditional_write"), operand(2, "read")], 4, 8))
        self.assertEqual(row["native"]["conditional_writes"], 8)
        self.assertEqual(row["native"]["explicit_writes"], 0)
        self.assertTrue(row["potential_mask_equal"])

    def test_changed_masks(self):
        for reads, writes in ((0, 8), (4, 0), (5, 8), (4, 9)):
            row = compare(*observation("add", [operand(2, "read"), operand(3, "write")], reads, writes))
            self.assertEqual(row["comparison"], "different_hazard_mask")

    def test_scope(self):
        row = compare(*observation("add_s", [operand(2, "read", "fpr")], 0, 0, spelling="add.s"))
        self.assertTrue(row["potential_mask_equal"])
        self.assertIn("implicit_non_gpr_state", row["uncompared"])
        self.assertEqual(row["native"]["operand_fields"][0]["width"], 5)
        self.assertEqual(compare(*observation("add", [], 0, 0, fixed=2))["comparison"],
                         "outside_or_unreviewed_fixed_fields")
        self.assertEqual(compare(*observation("add", [], 0, 0, spelling="sub"))["comparison"], "different_mnemonic")
        native, peer = observation("add", [], 0, 0)
        peer["observed"] = None
        self.assertIsNone(compare(native, peer)["native"])

    def test_malformed(self):
        for raw, access in ((32, "read"), (True, "read"), (3, "unknown")):
            with self.assertRaises(ValueError):
                compare(*observation("add", [operand(raw, access)], 0, 0))
        with self.assertRaises(ValueError):
            compare(*observation("add", [], -1, 0))
        native, peer = observation("add", [], 0, 0)
        peer["word"] = 3
        with self.assertRaises(ValueError):
            compare(native, peer)


if __name__ == "__main__":
    unittest.main()
