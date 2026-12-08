"""Original parser controls; no peer execution or hardware claim."""
import unittest

from compare_zword_operands import compare


def operand(name, kind, raw, immediate=None, unit="", component=None, bias=0, update=""):
    return {"name": name, "kind": kind, "raw": raw, "immediate": immediate,
            "unit": unit, "component": component, "bias": bias, "address_update": update}


def observation(word, name, operands, text, domain="r5900", mask=None, target=None, peer_target=None, fixed=1):
    native = {"word": word, "fixed_fields": fixed, "instruction": {"mnemonic": name, "domain": domain,
              "operands": operands, "destination_mask": mask, "target": target}}
    peer = {"observed": None if text is None else {"text": text, "target": peer_target}}
    return compare(native, peer)


class OperandComparison(unittest.TestCase):
    def test_register_order(self):
        ops = [operand("rd", "gpr", 3), operand("rs", "gpr", 1), operand("rt", "gpr", 2)]
        self.assertEqual(observation(0x00221820, "add", ops, "add $v1, $at, $v0")[0], "numeric_match")
        self.assertEqual(observation(0x00221820, "add", ops, "add $v1, $v0, $at")[0], "different_register")
        self.assertEqual(observation(0x00221820, "add", ops, "add $v1, $f1, $v0")[0], "unparsed_operand")

    def test_immediate(self):
        ops = [operand("it", "vi", 3), operand("is", "vi", 1), operand("immediate", "signed_immediate", 31, -1)]
        self.assertEqual(observation(0x4a030ff2, "viaddi", ops, "viaddi $vi3, $vi1, -1", "cop2_macro")[0], "numeric_match")
        self.assertEqual(observation(0x4a030ff2, "viaddi", ops, "viaddi $vi3, $vi1, 31", "cop2_macro")[0], "different_immediate")
        ops = [operand("rs", "gpr", 0), operand("immediate", "unsigned_immediate", 65535, 65535)]
        self.assertEqual(observation(0x0418ffff, "mtsab", ops, "mtsab $zero, -1")[0], "encoded_value_policy")

    def test_address(self):
        ops = [operand("rt", "gpr", 2), operand("rs", "gpr", 1), operand("offset", "signed_immediate", 65532, -4)]
        self.assertEqual(observation(0x8c22fffc, "lw", ops, "lw $v0, -4($at)")[0], "numeric_match")
        self.assertEqual(observation(0x8c22fffc, "lw", ops, "lw $v0, -4($v1)")[0], "different_register")
        ops = [operand("target", "unsigned_immediate", 1, 1, "4-byte word")]
        self.assertEqual(observation(0x08000001, "j", ops, "j 0x4", target=4, peer_target=4)[0], "numeric_match")
        self.assertEqual(observation(0x08000001, "j", ops, "j 0x4", target=4, peer_target=1)[0], "different_observed_target")
        ops = [operand("micro_address", "unsigned_immediate", 1, 1, "8-byte instruction pair")]
        self.assertIn("micro_byte_address", observation(0x4a000078, "vcallms", ops, "vcallms 0x8", "cop2_macro")[1])
        self.assertEqual(observation(0x4a000078, "vcallms", ops, "vcallms 0x1", "cop2_macro")[0], "different_immediate")

    def test_mask_component_and_interlock(self):
        ops = [operand("fd", "vf", 1), operand("fs", "vf", 2), operand("ft", "vf", 3, component="x")]
        self.assertEqual(observation(0x4b831040, "vaddx", ops, "vaddx.xy $vf1xy, $vf2xy, $vf3x", "cop2_macro", 12)[0], "normalized_projection")
        self.assertEqual(observation(0x4b831040, "vaddx", ops, "vaddx.xz $vf1xz, $vf2xz, $vf3x", "cop2_macro", 12)[0], "different_mask")
        self.assertEqual(observation(0x4b831040, "vaddx", ops, "vaddx.xy $vf1xy, $vf2xy, $vf3y", "cop2_macro", 12)[0], "different_component_rendering")
        ops = [operand("rt", "gpr", 2), operand("cop_reg", "vf", 0)]
        self.assertEqual(observation(0x48220000, "qmfc2", ops, "qmfc2.i $v0, $vf0")[0], "different_interlock")

    def test_exclusions(self):
        self.assertEqual(observation(0x4a0303bd, "vsqrt", [], None)[0], "native_only")
        self.assertEqual(observation(0x4a2303bd, "vsqrt", [], "vsqrt", fixed=2)[0], "outside_or_unreviewed_fixed_fields")
        self.assertEqual(observation(1, None, [], None)[0], "neither")


if __name__ == "__main__":
    unittest.main()
