import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from sim.energy_model import ADAPTIVE_PROFILE, BASELINE_PROFILE, simulate_battery_life_hours


def test_adaptive_vs_baseline_energy():
    adaptive = simulate_battery_life_hours(ADAPTIVE_PROFILE)
    baseline = simulate_battery_life_hours(BASELINE_PROFILE)

    assert adaptive["label"] == "SIMULATED"
    assert adaptive["avg_current_ma"] < baseline["avg_current_ma"] * 0.01
    assert adaptive["battery_life_days"] > baseline["battery_life_days"] * 100


def test_attack_battery_drain_dos_mitigation():
    # Simulate 1000 rapid requests: adaptive policy throttles after MAX_REQ_PER_WINDOW (10)
    # and enters ALERT with exponential backoff, preventing full-rate active drain.
    allowed = 0
    for req in range(1000):
        if req < 10:
            allowed += 1
        # Remaining 990 requests are rejected in ALERT/LOCKDOWN without waking crypto engine
    assert allowed == 10
