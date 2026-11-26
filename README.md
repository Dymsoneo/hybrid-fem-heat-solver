# Hybrid FEM Heat Solver

A hybrid numerical and measurement system for transient heat conduction analysis in cylindrical metal samples.

The project is developed as part of an engineering thesis focused on modelling and monitoring the heating process of magnesium alloy billets prior to extrusion.

The system combines a custom Finite Element Method (FEM) solver with temperature measurements acquired using an Arduino-based data acquisition system.

---

## Project Objectives

- Predict transient temperature distribution inside a cylindrical sample.
- Incorporate measured furnace temperature into numerical simulations.
- Support temperature estimation during the heating process in real time.
- Enable accurate offline simulation using previously recorded measurements.
- Verify the numerical implementation and assess its accuracy through laboratory experiments.

---

## Physical and Numerical Model

The solver models transient heat conduction in an axisymmetric domain:

$$
\rho c_p(T)\frac{\partial T}{\partial t}
= \nabla \cdot \left(k(T)\nabla T\right)
$$

where:

- $T$ – temperature
- $\rho$ – material density
- $c_p(T)$ – temperature-dependent specific heat capacity
- $k(T)$ – temperature-dependent thermal conductivity

The numerical formulation includes:

- Two-dimensional axisymmetric FEM formulation.
- Four-node quadrilateral elements (Q4).
- Structured mesh generation.
- Gaussian numerical integration.
- Implicit backward Euler time integration.
- Picard iteration for nonlinear material properties and boundary conditions.
- Temperature-dependent material property evaluation at integration points.

Boundary conditions can be configured independently for the outer cylindrical surface, top surface and bottom surface:

- Insulated boundary.
- Constant heat transfer coefficient.
- Temperature-dependent heat transfer coefficient defined by tabulated data.

The effective heat transfer coefficient can represent the combined influence of convection and radiation.

---

## Simulation Modes

### Realtime Mode

The solver receives temperature measurements from an Arduino-based acquisition system and performs FEM calculations using the measured time intervals.

Features:

- Serial communication with Arduino.
- Synchronization with Arduino measurement timestamps.
- Measurement sequence validation.
- Computational performance monitoring.
- Real-time factor and deadline monitoring.
- Raw measurement data recording.
- Manual experiment termination.

### Accurate Mode

The solver performs offline simulations using previously recorded temperature measurements.

Features:

- Measurement data replay.
- Configurable maximum internal FEM time step.
- Automatic subdivision of measurement intervals.
- Linear interpolation of furnace temperature.
- Independent spatial and temporal discretization.
- Simulation result export at original measurement timestamps.

---

## Data Acquisition

The measurement system consists of:

- Arduino UNO.
- MAX6675 thermocouple interface.
- K-type thermocouple.
- USB serial communication.

The transmitted measurement data include a sample identifier, Arduino timestamp and measured temperature.

---

## Configuration

Simulation parameters are defined using external configuration files.

Configurable parameters include:

- Simulation mode.
- Sample geometry.
- Mesh density.
- Material density and thermal properties.
- Initial temperature.
- Boundary conditions.
- Picard iteration tolerance and iteration limit.
- Serial communication parameters.
- Measurement input file.
- Maximum internal FEM time step.

---

## Session Management and Output

Each simulation creates a separate session directory containing the relevant output files.

| File | Description |
|---|---|
| `simulation.csv` | Simulated center, minimum and maximum temperatures |
| `acquisition.csv` | Raw experimental measurements in Realtime mode |
| `performance.csv` | Computational performance in Realtime mode |
| `picard_diagnostics.csv` | Nonlinear convergence diagnostics for individual FEM steps |
| `session_info.txt` | Simulation configuration, metadata and completion status |

---

## Numerical Verification

The numerical implementation has been investigated through the following studies:

- Comparison with SolidWorks Simulation.
- Comparison with an analytical transient radial heat conduction solution.
- Spatial mesh convergence.
- Temporal convergence.
- Linear and nonlinear material model comparison.
- Temperature-dependent heat transfer coefficient study.
- Picard tolerance sensitivity.
- Picard convergence diagnostics.
- Realtime and Accurate simulation comparison.
- Computational performance analysis.
- Data acquisition timing analysis.

Further numerical verification includes energy balance assessment.

---

## Experimental Validation

Experimental validation is planned using a laboratory furnace and a cylindrical magnesium alloy sample.

The proposed experimental procedure includes:

- Measurement of furnace temperature.
- Independent measurement of temperature inside the sample.
- Numerical prediction of the internal temperature.
- Assessment of effective heat transfer boundary conditions.
- Comparison of numerical predictions with experimental measurements.

The experimental setup, material properties and measurement procedure are subject to further laboratory consultation.

---

## Repository Structure

```text
hybrid-fem-heat-solver/
├── arduino/       # Arduino acquisition software
├── config/        # Simulation configuration files
├── data/          # Material, boundary and measurement data
├── results/       # Simulation output
├── src/           # C++ solver implementation
├── validation/    # Numerical verification and performance studies
├── src.sln        # Visual Studio solution
└── README.md
```

---

## Technologies

- C++17
- Microsoft Visual Studio
- Finite Element Method
- Arduino
- Python for result analysis and visualization

---

## Build Instructions

1. Clone the repository.
2. Open `src.sln` in Visual Studio.
3. Select the **Release x64** configuration.
4. Build the solution.
5. Run the executable from a directory containing the required configuration and input data.

A portable Windows x64 release can be built using static runtime linking.

---

## Running the Solver

### Accurate Simulation

```powershell
.\HybridFEMHeatSolver.exe --config config/accurate.cfg
```

### Realtime Simulation

```powershell
.\HybridFEMHeatSolver.exe --config config/realtime.cfg
```

---

## Project Status

### Completed

- [x] Axisymmetric transient FEM solver.
- [x] Nonlinear thermal material model.
- [x] Configurable thermal boundary conditions.
- [x] Arduino data acquisition integration.
- [x] Realtime and Accurate simulation modes.
- [x] Session management and CSV output.
- [x] Numerical benchmark and convergence studies.
- [x] Computational performance diagnostics.
- [x] Picard convergence diagnostics.
- [x] Portable Windows release.

### Next Steps

- [ ] Energy balance verification.
- [ ] Final pre-experiment system testing.
- [ ] Laboratory experiment preparation.
- [ ] Material property identification.
- [ ] Effective heat transfer coefficient assessment.
- [ ] Experimental validation.
- [ ] Final analysis and engineering thesis documentation.

---