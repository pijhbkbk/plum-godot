"""Exercise the two GPU token patterns in isolation, using synthetic field values only."""

import re
import unittest

_GPU_DEVICE = re.compile(r"(?!(?-i:(?<=\btargetin)gPurgeAmount\b))gpu|metal|mtldevice|command[ _-]*buffer", re.I)
_GPU_WORD = re.compile(
    r"(?-i:\bdefaultInterval\b)|"
    r"(?<![a-z])(?:default|chang(?:e[ds]?|ing)|preset)(?![a-z])"
    r"|(hang|hung|fault|error|reset|restart|fail|time.?out|timed out|crash|"
    r"device[ _-]*(?:(?:is|was|has been)[ _-]+)?(?:lost|loss|removed)\b)",
    re.I | re.S,
)


def has_device_and_symptom(*fields: str) -> bool:
    has_device = any(_GPU_DEVICE.search(field) for field in fields)
    has_symptom = any(match[1] for field in fields for match in _GPU_WORD.finditer(field))
    return has_device and has_symptom


class GpuFieldTests(unittest.TestCase):
    def test_metadata_alone(self) -> None:
        self.assertFalse(has_device_and_symptom("targetingPurgeAmount=1, defaultInterval=5"))
        self.assertFalse(has_device_and_symptom("targetingPurgeAmount", "defaultInterval"))
        self.assertFalse(has_device_and_symptom("GPU", "defaultInterval"))
        self.assertFalse(has_device_and_symptom("targetingPurgeAmount", "fault"))

    def test_other_tokens_in_same_message(self) -> None:
        metadata = "targetingPurgeAmount=1, defaultInterval=5"
        for signal in ("GPUFault", "GPUReset", "fault from GPU", "Metal device removed", "GPU\nerror"):
            with self.subTest(signal=signal):
                self.assertTrue(has_device_and_symptom(metadata + " " + signal))
                self.assertTrue(has_device_and_symptom(signal + " " + metadata))

    def test_unknown_compounds_remain_eligible(self) -> None:
        self.assertTrue(has_device_and_symptom("prefixTargetingPurgeAmount", "fault"))
        self.assertTrue(has_device_and_symptom("targetingPurgeAmountExtra", "fault"))
        self.assertTrue(has_device_and_symptom("GPU", "defaultIntervalExtra"))
        self.assertTrue(has_device_and_symptom("GPU", "DefaultInterval"))

    def test_no_token_joins_or_truncation(self) -> None:
        self.assertFalse(has_device_and_symptom("GP", "U fault"))
        self.assertFalse(has_device_and_symptom("GPU fa", "ult"))
        self.assertTrue(has_device_and_symptom("IOGPU", "page fault"))
        self.assertTrue(has_device_and_symptom("defaultInterval " + "x" * 30000 + " GPU fault"))


if __name__ == "__main__":
    unittest.main()
