"""Acceptance tests for the clip manifest audio/clips.csv (BB-8602).

Each test runs the criterion's own shell command from the repo root.
"""
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def run(cmd):
    out = subprocess.run(
        cmd, shell=True, cwd=ROOT, capture_output=True, text=True
    ).stdout
    return out.strip()


class ClipManifest(unittest.TestCase):
    def test_manifest_exists(self):
        self.assertTrue((ROOT / "audio" / "clips.csv").is_file())

    def test_eight_to_ten_recordings(self):
        n = run("tail -n +2 audio/clips.csv | wc -l")
        self.assertTrue(n.isdigit(), n)
        self.assertTrue(8 <= int(n) <= 10, n)

    def test_no_no_derivatives_licence(self):
        self.assertTrue((ROOT / "audio" / "clips.csv").is_file())
        self.assertEqual(run("cut -d, -f4 audio/clips.csv | grep -c -- '-nd'"), "0")

    def test_kept_seconds_fit_eight_minutes(self):
        self.assertEqual(
            run("awk -F, 'NR>1{t+=$6-$5} END{print (t<=480)}' audio/clips.csv"), "1"
        )

    def test_each_clip_is_10_to_20_seconds(self):
        self.assertTrue((ROOT / "audio" / "clips.csv").is_file())
        self.assertEqual(
            run(
                "awk -F, 'NR>1&&($6-$5<10||$6-$5>20){b++} END{print b+0}' audio/clips.csv"
            ),
            "0",
        )

    def test_header_exact_rows_complete_no_repeat_species(self):
        self.assertEqual(
            run(
                "awk -F, 'NR==1{h=($0==\"species,xc_id,recordist,licence,start_s,end_s\")} "
                "NR>1{if(NF!=6||$1==\"\"||$2==\"\"||$3==\"\"||$4==\"\")b++; if(s[$1]++)b++} "
                "END{print (h&&b==0)}' audio/clips.csv"
            ),
            "1",
        )


if __name__ == "__main__":
    unittest.main()
