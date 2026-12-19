"""The loop cutter in audio/prepare_clips.py: no click at the join, and the join falls where the bird is quiet."""
import array
import math
import unittest

from prepare_clips import BLOCK_SAMPLES, RATE, make_loop


def phrases(seconds):
    """A quiet hum with a loud 1 s phrase every 3 s, starting at 0 s: quiet from 1 to 3 s, 4 to 6 s, and so on."""
    return array.array("h", (
        round((12000 if (n / RATE) % 3 < 1 else 300) * math.sin(2 * math.pi * 1000.3 * n / RATE))
        for n in range(int(seconds * RATE))))


class Loop(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = phrases(30)
        cls.loop, cls.start, cls.length = make_loop(cls.source)

    def test_is_whole_blocks_and_uses_most_of_the_recording(self):
        self.assertEqual(len(self.loop), self.length)
        self.assertEqual(self.length % BLOCK_SAMPLES, 0)
        self.assertGreater(self.length / RATE, 15)

    def test_the_end_runs_on_into_the_start(self):
        # the sample after the loop's last one, in the recording, is the sample the loop starts on
        self.assertEqual(self.loop[0], self.source[self.start + self.length])
        self.assertEqual(self.loop[-1], self.source[self.start + self.length - 1])

    def test_the_join_is_in_a_quiet_gap(self):
        joined = [*self.loop[-RATE // 10:], *self.loop[:RATE]]
        self.assertLess(max(map(abs, joined)), 1000)


if __name__ == "__main__":
    unittest.main()
