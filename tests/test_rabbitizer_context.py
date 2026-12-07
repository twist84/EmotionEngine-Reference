"""Synthetic comparator controls, independent of peer execution."""
import tempfile
import unittest
from pathlib import Path

from compare_rabbitizer_context import compare, relation, load_context, CONSTRAINTS, FLAGS

class ContextTests(unittest.TestCase):
    def test_alias_scope(self):
        self.assertEqual(relation("46000000", "add_s", "add.s"), "cop1_spelling")
        self.assertEqual(relation("46000004", "sqrt_s", "c1"), "different_name")
        self.assertEqual(relation("00000000", "sll", "nop"), "zero_word_alias")
        self.assertEqual(relation("00000040", "sll", "nop"), "different_name")
        self.assertEqual(relation("70000030", "pmfhl", "pmfhl.lw"), "explicit_aggregate")

    def test_malformed_context(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "context.tsv"
            path.write_text("00000000\t000000000000000\n", encoding="ascii")
            self.assertEqual(len(load_context(path, False)), 1)
            path.write_text("00000000\t000000000000000\n00000000\t-\n", encoding="ascii")
            with self.assertRaises(ValueError):
                load_context(path, False)
            path.write_text("00000000\t2\n", encoding="ascii")
            with self.assertRaises(ValueError):
                load_context(path, False)

    def test_effect_disagreement_and_constraint_gate(self):
        w = "4a2003ff"
        native = {w: dict(name="viswr", status=1, primary=1, vi=1)}
        peer = {w: dict(name="viswr.x", implemented=True, valid=True)}
        context = {w: dict(constraints=dict.fromkeys(CONSTRAINTS, 0),
                           flow=0, likely=False, link=False, hints=["masked_memory_write"],
                           operands=[])}
        flags = {w: dict.fromkeys(FLAGS, False)}
        flags[w]["load"] = True
        result = compare(native, peer, context, flags)
        self.assertEqual(result["effect_comparisons"], {"memory_direction_different": 1})
        context[w]["constraints"]["vu_operand"] = 2
        result = compare(native, peer, context, flags)
        self.assertEqual(result["effect_comparisons"], {})
        self.assertEqual(result["contextual_constraints"], {"vu_operand_2_peer_valid_1": 1})
        with self.assertRaises(ValueError):
            compare(native, peer, context, {})

if __name__ == "__main__":
    unittest.main()
