from dataclasses import dataclass

@dataclass
class PowerProfile:
    name: str
    active_ma: float
    sleep_ua: float
    wake_latency_us: float
    op_duration_ms: float
    voltage_v: float = 3.3

# Simulated profiles based on STM32U575 datasheet typical values (SIMULATED)
ADAPTIVE_PROFILE = PowerProfile(
    name="Adaptive (STM32U5 STOP2 + Batched Crypto)",
    active_ma=4.8,
    sleep_ua=4.2,
    wake_latency_us=12.0,
    op_duration_ms=2.5,
)

BASELINE_PROFILE = PowerProfile(
    name="Always-On Non-Adaptive Baseline",
    active_ma=4.8,
    sleep_ua=4800.0,  # Always-on active/idle
    wake_latency_us=0.0,
    op_duration_ms=2.5,
)

def simulate_battery_life_hours(
    profile: PowerProfile,
    battery_mah: float = 240.0,  # CR2032 coin cell
    ops_per_hour: int = 12,
) -> dict:
    op_time_h_per_hour = (ops_per_hour * profile.op_duration_ms) / 3_600_000.0
    sleep_time_h_per_hour = 1.0 - op_time_h_per_hour

    avg_current_ma = (
        op_time_h_per_hour * profile.active_ma
        + sleep_time_h_per_hour * (profile.sleep_ua / 1000.0)
    )
    energy_per_op_uj = (
        profile.voltage_v * (profile.active_ma / 1000.0) * (profile.op_duration_ms / 1000.0) * 1e6
    )
    life_hours = battery_mah / avg_current_ma

    return {
        "label": "SIMULATED",
        "profile": profile.name,
        "avg_current_ma": round(avg_current_ma, 5),
        "energy_per_op_uj": round(energy_per_op_uj, 2),
        "wake_latency_us": profile.wake_latency_us,
        "battery_life_hours": round(life_hours, 1),
        "battery_life_days": round(life_hours / 24.0, 1),
    }

if __name__ == "__main__":
    print("Adaptive:", simulate_battery_life_hours(ADAPTIVE_PROFILE))
    print("Baseline:", simulate_battery_life_hours(BASELINE_PROFILE))
