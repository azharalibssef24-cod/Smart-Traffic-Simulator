"""Integration tests against the compiled C executable."""
import json
import subprocess
import sys
import unittest

EXECUTABLE = sys.argv.pop(1)

class BackendTests(unittest.TestCase):
    def run_commands(self, commands):
        result = subprocess.run([EXECUTABLE, "--json"], input="\n".join(commands) + "\n",
                                text=True, capture_output=True, timeout=20)
        self.assertEqual(result.returncode, 0, result.stderr)
        return [json.loads(line) for line in result.stdout.splitlines()]

    def test_complete_runs_and_signal_safety(self):
        for count in [1, 24, 200]:
            with self.subTest(count=count):
                events = self.run_commands([f"START {count} 42"] + ["STEP"] * 350 + ["QUIT"])
                started = events[0]
                self.assertEqual(len(set(started["pids"])), 4)
                self.assertTrue(all(pid > 0 for pid in started["pids"]))
                seen = set()
                for event in events:
                    self.assertEqual(sum(event["queues"]) + event["processed"], count)
                    self.assertEqual(event["waiting"], sum(event["queues"]))
                    self.assertEqual(event["resources"], [2, 1, 1])
                    self.assertTrue(all(0 <= queue <= 50 for queue in event["queues"]))
                    signals = event["signals"]
                    self.assertFalse(signals[0] == 2 and signals[2] == 2)
                    for direction, vehicle in enumerate(event["crossed"]):
                        if vehicle:
                            self.assertEqual(signals[direction], 2)
                            self.assertNotIn(vehicle, seen)
                            seen.add(vehicle)
                completed = [event for event in events if event["event"] == "completed"]
                self.assertEqual(len(completed), 1)
                self.assertEqual(completed[0]["processed"], count)
                self.assertEqual(completed[0]["signals"], [0, 0, 0, 0])
                self.assertEqual(len(seen), count)

    def test_stop_restart_and_eof(self):
        events = self.run_commands(["START 20 1", "STEP", "STOP", "STEP", "START 3 2"])
        self.assertEqual([e["event"] for e in events], ["started", "step", "stopped", "idle", "started"])
        self.assertFalse(events[2]["running"])
        self.assertEqual(events[-1]["processed"], 0)
        self.assertEqual(sum(events[-1]["queues"]), 3)

    def test_invalid_commands(self):
        events = self.run_commands(["START 0 1", "START 201 1", "START abc", "BOGUS", "QUIT"])
        self.assertTrue(all(e["event"] == "error" for e in events))
        self.assertEqual(len(events), 4)

    def test_seed_reproducibility(self):
        first = self.run_commands(["START 24 123", "QUIT"])[0]
        second = self.run_commands(["START 24 123", "QUIT"])[0]
        self.assertEqual(first["queues"], second["queues"])

    def test_gui_commands_and_vehicle_metadata(self):
        events = self.run_commands(["START 24 42", "STATUS", "SAFETY", "RUN", "QUIT"])
        started, status, safety = events[:3]
        self.assertEqual(status["event"], "status")
        self.assertEqual(status["tick"], 0)
        self.assertEqual(started["queuePreview"], status["queuePreview"])
        self.assertEqual(safety, {"event": "safety", "emptySafe": True, "contestedSafe": False})
        valid_types = {"car", "bus", "truck", "ambulance", "motorcycle"}
        for event in [started, status, *events[3:]]:
            for queue, preview in zip(event["queues"], event["queuePreview"]):
                self.assertEqual(len(preview), min(queue, 5))
                self.assertTrue(all(vehicle["type"] in valid_types for vehicle in preview))
            for vehicle, kind in zip(event["crossed"], event["crossingTypes"]):
                self.assertTrue(kind in valid_types if vehicle else kind == "")
        self.assertEqual(events[-1]["event"], "completed")
        self.assertEqual(events[-1]["processed"], 24)

    def test_ambulances_cross_first_within_each_direction(self):
        events = self.run_commands(["START 200 42", "RUN", "QUIT"])
        crossings = [[] for _ in range(4)]
        for event in events:
            for direction, (vehicle, kind) in enumerate(zip(event["crossed"], event["crossingTypes"])):
                if vehicle:
                    self.assertEqual(event["signals"][direction], 2)
                    crossings[direction].append((vehicle, kind))
        self.assertEqual(sum(map(len, crossings)), 200)
        for direction in crossings:
            self.assertEqual(direction, sorted(direction, key=lambda item: (item[1] != "ambulance", item[0])))
        self.assertTrue(any(
            ambulance_id > regular_id
            for direction in crossings
            for ambulance_id, kind in direction if kind == "ambulance"
            for regular_id, other_kind in direction if other_kind != "ambulance"
        ), "Expected a later ambulance to cross ahead of an earlier regular vehicle")

    def test_terminal_run_and_safety_demo(self):
        result = subprocess.run(
            [EXECUTABLE], input="START 24 42\nSTATUS\nSAFETY\nRUN\nQUIT\n",
            text=True, capture_output=True, timeout=20)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("worker PID", result.stdout)
        self.assertIn("Free resources:", result.stdout)
        self.assertIn("crossed 24/24", result.stdout)
        self.assertIn("empty intersection SAFE", result.stderr)
        self.assertIn("contested allocation UNSAFE", result.stderr)

if __name__ == "__main__":
    unittest.main(verbosity=2)

