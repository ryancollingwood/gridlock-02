"""Host loading delays apply to discrete state as well as positions, without excusing corruption."""
import unittest

from net_compare import state_error


class StateTiming(unittest.TestCase):
    def setUp(self):
        self.old = (100, 0, 1, 0)
        self.new = (200, 2, 1, 1)
        self.track = [(i / 10, (0, 0, 0), self.old if i <= 10 else self.new) for i in range(101)]
        self.keys = [e[0] for e in self.track]

    def test_recorded_loading_delay(self):
        self.assertTrue(state_error(self.track, self.keys, 1.8, self.old, []))
        self.assertFalse(state_error(self.track, self.keys, 1.8, self.old, [(1.1, 0.9)]))

    def test_state_catches_up(self):
        self.assertTrue(state_error(self.track, self.keys, 9.0, self.old, [(1.1, 0.9)]))
        self.assertFalse(state_error(self.track, self.keys, 9.0, self.new, [(1.1, 0.9)]))

    def test_loading_does_not_excuse_wrong_values(self):
        for wrong in [(999, 0, 1, 0), (100, 5, 1, 0), (100, 0, 1, 7)]:
            with self.subTest(state=wrong):
                self.assertTrue(state_error(self.track, self.keys, 1.8, wrong, [(1.1, 0.9)]))


if __name__ == "__main__":
    unittest.main()
