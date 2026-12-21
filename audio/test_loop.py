"""The loop cutter in audio/prepare_clips.py: no click at the join, and the join falls where the bird is quiet."""
import array
import math
import unittest

from prepare_clips import BLOCK_SAMPLES, MAX_GAP_S, RATE, keeps_song, make_loop, shorten_gaps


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

    def test_a_loop_with_the_song_in_it_is_kept(self):
        self.assertTrue(keeps_song(self.loop, self.source))

    def test_a_loop_of_only_the_gap_between_songs_is_refused(self):
        self.assertFalse(keeps_song(self.source[RATE:3 * RATE], self.source))

    def test_a_long_silence_is_cut_to_the_limit_and_short_ones_are_left(self):
        song, hush = self.source[:RATE], self.source[RATE:3 * RATE]
        self.assertEqual(len(shorten_gaps(song + hush * 6 + song)), (2 + MAX_GAP_S) * RATE)
        self.assertEqual(shorten_gaps(self.source), self.source)


if __name__ == "__main__":
    unittest.main()
