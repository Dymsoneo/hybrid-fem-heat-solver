from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

# Paths
BASE = Path(__file__).resolve().parent

RAW = BASE / "raw_data"
PROCESSED = BASE / "processed_data"
PLOTS = BASE / "plots"

PROCESSED.mkdir(exist_ok=True)
PLOTS.mkdir(exist_ok=True)

# Experiment parameters
EXPERIMENT_DURATION = 2400.0

SIMULATION_NAME = "E12_az31_hvar_25_7"

SIMULATION_FILE = (
    BASE / "simulations" / SIMULATION_NAME / "simulation.csv"
)
# Load raw data
acquisition = pd.read_csv(
    RAW / "session_008" / "acquisition.csv"
)

measurement = pd.read_csv(
    RAW / "experiment_measurement_center.csv"
)

simulation = pd.read_csv(SIMULATION_FILE)

# Prepare acquisition data
acquisition_time = (
    acquisition["arduino_time_ms"]
    - acquisition["arduino_time_ms"].iloc[0]
) / 1000.0

acquisition = acquisition.loc[
    acquisition_time.between(0, EXPERIMENT_DURATION)
].copy()

acquisition.to_csv(
    PROCESSED / "acquisition.csv",
    index=False
)

# Prepare experimental center temperatures
measurement = measurement[
    ["time_s", "central_temp"]
].dropna()

measurement = measurement.loc[
    measurement["time_s"].between(
        0, EXPERIMENT_DURATION
    )
].copy()

measurement.to_csv(
    PROCESSED / "center_measurements.csv",
    index=False
)

# Restrict simulation to experimental duration
simulation = simulation.loc[
    simulation["time_s"].between(
        0, EXPERIMENT_DURATION
    )
].copy()

# Validate simulation timestamps
sim_time = simulation["time_s"].to_numpy()

if len(sim_time) < 2:
    raise ValueError("Insufficient simulation data.")

if not np.all(np.diff(sim_time) > 0):
    raise ValueError(
        "Simulation timestamps must be strictly increasing."
    )

measurement_time = measurement["time_s"].to_numpy()

if (
    measurement_time.min() < sim_time.min()
    or measurement_time.max() > sim_time.max()
):
    raise ValueError(
        "Simulation does not cover all experimental timestamps."
    )



# Interpolate simulation at measurement timestamps
measured = measurement["central_temp"].to_numpy()

simulated = np.interp(
    measurement_time,
    sim_time,
    simulation["center_simulated_c"]
)

# Calculate errors
error = simulated - measured

mae = np.mean(np.abs(error))
rmse = np.sqrt(np.mean(error ** 2))
max_error = np.max(np.abs(error))
bias = np.mean(error)

# Export comparison
comparison = pd.DataFrame({
    "time_s": measurement_time,
    "measured_c": measured,
    "simulated_c": simulated,
    "error_c": error
})

comparison.to_csv(
    PROCESSED / f"{SIMULATION_NAME}_comparison.csv",
    index=False
)

# Print summary
print("\nExperiment comparison")
print("---------------------")
print(f"Simulation: {SIMULATION_NAME}")
print(f"Measurements: {len(measured)}")
print(f"MAE: {mae:.3f} C")
print(f"RMSE: {rmse:.3f} C")
print(f"Max absolute error: {max_error:.3f} C")
print(f"Mean signed error: {bias:.3f} C")

# Temperature comparison
fig, ax = plt.subplots(figsize=(10, 5))

ax.plot(
    sim_time / 60,
    simulation["furnace_temperature_c"],
    label="Measured furnace temperature",
    color="gray",
    alpha=0.7
)

ax.plot(
    sim_time / 60,
    simulation["center_simulated_c"],
    label="Simulated center temperature",
    color="royalblue"
)

ax.plot(
    measurement_time / 60,
    measured,
    ".",
    label="Measured center temperature",
    color="darkorange",
    markersize=3
)

ax.set_xlabel("Time [min]")
ax.set_ylabel("Temperature [°C]")
ax.set_title("Experimental and numerical temperature comparison")
ax.grid(alpha=0.3)
ax.legend()

fig.tight_layout()
fig.savefig(
    PLOTS / f"{SIMULATION_NAME}_temperature.png",
    dpi=300
)

# Temperature error
fig, ax = plt.subplots(figsize=(10, 4))

ax.plot(
    measurement_time / 60,
    error,
    color="firebrick"
)

ax.axhline(0, color="black", linewidth=1)

ax.set_xlabel("Time [min]")
ax.set_ylabel("Temperature error [°C]")
ax.set_title("Simulated minus measured center temperature")
ax.grid(alpha=0.3)

fig.tight_layout()
fig.savefig(
    PLOTS / f"{SIMULATION_NAME}_error.png",
    dpi=300
)

plt.show()