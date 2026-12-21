"""Summarize the furnace experiment E01–E12 without altering raw data."""
from pathlib import Path

import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

BASE = Path(__file__).resolve().parent
RAW = BASE / "raw_data"
SIMULATIONS = BASE / "simulations"
PROCESSED = BASE / "processed_data"
PLOTS = BASE / "plots"
DURATION = 2400.0

# ID, mode, material, lateral HTC (W/(m² K)), variant folder.
RUNS = [
    ("E01", "Realtime", "Pure Mg", "30", None),
    ("E02", "Accurate", "Pure Mg", "30", "E02_pure_mg_h30"),
    ("E03", "Accurate", "AZ31 proxy", "30", "E03_az31_h30"),
    ("E04", "Accurate", "AZ31 proxy", "25", "E04_az31_h25"),
    ("E05", "Accurate", "AZ31 proxy", "20", "E05_az31_h20"),
    ("E06", "Accurate", "AZ31 proxy", "15", "E06_az31_h15"),
    ("E07", "Accurate", "AZ31 proxy", "14", "E07_az31_h14"),
    ("E08", "Accurate", "AZ31 proxy", "16", "E08_az31_h16"),
    ("E09", "Accurate", "AZ31 proxy", "25 -> 8", "E09_az31_hvar_25_8"),
    ("E10", "Accurate", "AZ31 proxy", "25 -> 10", "E10_az31_hvar_25_10"),
    ("E11", "Accurate", "AZ31 proxy", "25 -> 12", "E11_az31_hvar_25_12"),
    ("E12", "Accurate", "AZ31 proxy", "25 -> 7", "E12_az31_hvar_25_7"),
]
SELECTED = {
    "E01": ("E01 – Realtime baseline", "#777777", "--"),
    "E06": ("E06 – Constant HTC = 15", "#d18b27", "-."),
    "E12": ("E12 – Variable HTC (25 → 7)", "#1763ba", "-"),
}


def read_simulation(path):
    frame = pd.read_csv(path)
    cols = ["time_s", "center_simulated_c", "furnace_temperature_c"]
    values = frame[cols].to_numpy(dtype=float)
    if len(values) < 2 or not np.isfinite(values).all():
        raise ValueError(f"Invalid simulation data: {path}")
    if not np.all(np.diff(values[:, 0]) > 0):
        raise ValueError(f"Non-increasing simulation timestamps: {path}")
    return frame


def save(fig, name):
    fig.tight_layout()
    fig.savefig(PLOTS / f"{name}.png", dpi=300)
    plt.close(fig)


def main():
    measurement = pd.read_csv(RAW / "experiment_measurement_center.csv")
    measurement = measurement[["time_s", "central_temp"]].dropna()
    measurement = measurement.loc[measurement.time_s.between(0, DURATION)]
    measurement = measurement.sort_values("time_s")
    tm, measured = measurement.to_numpy(dtype=float).T
    if len(tm) != 240 or not np.isfinite(measured).all() or not np.all(np.diff(tm) > 0):
        raise ValueError("Expected 240 finite measurements at unique timestamps in [0, 2400] s.")
    if tm[0] != 0 or tm[-1] != DURATION:
        raise ValueError("Unexpected measurement time range.")

    records, simulations, errors = [], {}, {}
    for run, mode, material, htc, folder in RUNS:
        path = RAW / "session_008" / "simulation.csv" if folder is None else SIMULATIONS / folder / "simulation.csv"
        frame = read_simulation(path)
        # Interpolate at actual measurement timestamps; never extrapolate.
        t = frame.time_s.to_numpy()
        if tm[0] < t[0] or tm[-1] > t[-1]:
            raise ValueError(f"{run}: simulation does not cover measurement interval.")
        predicted = np.interp(tm, t, frame.center_simulated_c)
        error = predicted - measured
        errors[run] = error
        simulations[run] = frame.loc[frame.time_s.between(0, DURATION)]
        records.append({
            "simulation": run, "mode": mode, "material": material,
            "htc_w_m2k": htc, "measurements": len(tm),
            "mae_c": np.mean(np.abs(error)), "rmse_c": np.sqrt(np.mean(error**2)),
            "max_absolute_error_c": np.max(np.abs(error)), "bias_c": np.mean(error),
        })

    # Check against the previously recorded baseline before writing any output.
    expected = [38.048, 39.701, 51.148, 38.048]
    actual = [records[0][key] for key in
              ("mae_c", "rmse_c", "max_absolute_error_c", "bias_c")]
    if not np.allclose(actual, expected, rtol=0, atol=0.002):
        raise ValueError(f"E01 differs from the recorded baseline: {actual}. "
                         "Check input CSV versions and measurement transcription.")

    PROCESSED.mkdir(exist_ok=True)
    PLOTS.mkdir(exist_ok=True)
    summary = pd.DataFrame(records)
    summary.to_csv(PROCESSED / "experiment_summary.csv", index=False, float_format="%.6f")
    print(summary.to_string(index=False, float_format=lambda x: f"{x:.3f}"))

    # Selected temperature curves: immutable baseline + constant and variable HTC.
    fig, ax = plt.subplots(figsize=(10, 5))
    baseline = simulations["E01"]
    ax.plot(baseline.time_s / 60, baseline.furnace_temperature_c,
            color="#aaaaaa", lw=1.2, label="Measured furnace temperature")
    for run, (label, color, style) in SELECTED.items():
        frame = simulations[run]
        ax.plot(frame.time_s / 60, frame.center_simulated_c,
                color=color, linestyle=style, lw=1.7, label=label)
    ax.scatter(tm / 60, measured, s=12, color="#e88716",
               label="Measured center temperature", zorder=5)
    ax.set(xlabel="Time [min]", ylabel="Temperature [°C]", xlim=(0, 40))
    ax.grid(alpha=0.25)
    ax.legend()
    save(fig, "summary_temperature")

    # Signed error, evaluated at the same measurement timestamps.
    fig, ax = plt.subplots(figsize=(10, 4))
    for run, (label, color, style) in SELECTED.items():
        ax.plot(tm / 60, errors[run], color=color, linestyle=style, label=label)
    ax.axhline(0, color="black", lw=0.8)
    ax.set(xlabel="Time [min]", ylabel="Temperature error [°C]", xlim=(0, 40))
    ax.grid(alpha=0.25)
    ax.legend()
    save(fig, "summary_error")

    # All variants, in acquisition / test order, with E12 highlighted.
    fig, ax = plt.subplots(figsize=(10, 4))
    colors = ["#9da5ae"] * 2 + ["#6488b1"] * 6 + ["#59a78a"] * 3 + ["#177b54"]
    bars = ax.bar(summary.simulation, summary.rmse_c, color=colors)
    ax.bar_label(bars, fmt="%.2f", padding=3, fontsize=8)
    ax.axhline(5, color="#555555", linestyle="--", lw=0.9, label="Working target: 5°C")
    ax.set(xlabel="Simulation variant", ylabel="RMSE [°C]",
           ylim=(0, max(summary.rmse_c)*1.13))
    ax.grid(axis="y", alpha=0.25)
    ax.legend()
    save(fig, "summary_rmse")
    print("\nSaved experiment_summary.csv and three summary plots.")


if __name__ == "__main__":
    main()
