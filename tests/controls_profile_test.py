# SPDX-License-Identifier: MIT
"""Exercise ESPHome final validation without compiling or opening any connection."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class RadioProfileTest(unittest.TestCase):
    def validate(self, old='', new='', *, channel='0x00', override=''):
        with tempfile.TemporaryDirectory(prefix="rodin-controls-config-") as temp:
            path = Path(temp)
            rx = (ROOT / 'rodin-rx.yaml').read_text()
            self.assertIn(old, rx)
            (path / 'rx.yaml').write_text(rx.replace(old, new, 1))
            (path / 'probe.yaml').write_text(
                f"substitutions:\n  rodin_component_source:\n    type: local\n    path: {ROOT / 'components'}\n"
                + (f"  rodin_active_chan: '{channel}'\n" if channel is not None else '')
                + "packages:\n  reception: !include rx.yaml\n"
                f"  commandes: !include {ROOT / 'rodin-controls.yaml'}\n"
                + override
            )
            return subprocess.run([os.environ.get('ESPHOME', 'esphome'), 'config', path / 'probe.yaml'],
                                  capture_output=True, text=True, check=False)

    def test_require_boost_lock_contract(self):
        def compile_guard(*flags):
            return subprocess.run(['c++', '-std=c++17', '-x', 'c++', '-fsyntax-only',
                                   '-DUSE_RODIN_REQUIRE_SHARED_BOOST_GATE', *flags, '-'],
                                  input='#include "components/rodin_controls/tx_gate.h"\n',
                                  cwd=ROOT, capture_output=True, text=True, check=False)
        missing = compile_guard()
        self.assertNotEqual(missing.returncode, 0)
        self.assertIn('Boost must use the shared Rodin TX gate', missing.stderr)
        self.assertEqual(compile_guard('-DUSE_RODIN_BOOST_SHARED_GATE').returncode, 0)

    def test_reference_profile(self):
        for channel in ('0x00', '63'):
            result = self.validate(channel=channel)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_no_passive_chan_fallback(self):
        result = self.validate(channel=None)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('rodin_active_chan', result.stdout + result.stderr)

    def test_active_sync_contract(self):
        for override in ('sync_mode: 15/16', 'sync_mode: None', 'sync0: 0x00'):
            with self.subTest(override=override):
                result = self.validate(channel='0x12', override=f'cc1101:\n  {override}\n')
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('rodin_controls requires', result.stdout + result.stderr)

    def test_invalid_chan(self):
        self.assertNotEqual(self.validate(channel='64').returncode, 0)

    def test_reject_other_radio_profiles(self):
        for original, wrong in [('868.3352MHz', '433.92MHz'), ('9596', '96000'),
                                ('2-FSK', 'ASK/OOK'), ('76.172kHz', '12kHz'),
                                ('406.25kHz', '203kHz'), ('packet_mode: true', 'packet_mode: true\n  manchester: true'),
                                ('sync1: 0x2D', 'sync1: 0x2E'),
                                ('whitening: false', 'whitening: true')]:
            with self.subTest(wrong=wrong):
                result = self.validate(original, wrong)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('rodin_controls requires', result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
