# Furnace Experiment

## Objective

The objective of this study is to evaluate the developed
hybrid FEM simulation and measurement system under
laboratory conditions and investigate the influence of
selected model parameters on the agreement between
numerical and experimental results.

## Experimental setup

The experiment was conducted on 18 December 2026 using
a cylindrical magnesium alloy sample and a laboratory
through-type furnace.

- Sample material: AX30 magnesium alloy
- Sample diameter: 30 mm
- Sample height: 60 mm
- Sample density used in the model: 1760 kg/m³
- Initial temperature: 26°C
- Furnace temperature setpoint: 300°C
- Experiment duration: 2400 s
- Furnace temperature acquisition frequency: 2 Hz (nominal)
- Center temperature measurement interval: 10 s

The sample was placed horizontally inside the furnace.
Both furnace openings remained uncovered.

The furnace temperature was recorded automatically using
the Arduino-based acquisition system. The center temperature
was measured independently using a separate thermocouple
and recorded manually.

The experiment and simulation were synchronized manually
using a stopwatch.

## Baseline simulation

The initial simulation was performed in realtime mode.

| Parameter | Value |
|---|---|
| Material model | Pure magnesium |
| Radial elements | 5 |
| Axial elements | 20 |
| Lateral surface HTC | 30 W/(m² K) |
| Top surface | Insulated |
| Bottom surface | Insulated |
| Picard tolerance | 0.001 |
| Maximum Picard iterations | 20 |

The session was terminated by disconnecting the Arduino.
Only the first 2400 seconds are considered in the
experimental comparison.

The original measurement files remain unchanged.

## Baseline results

| Metric | Value |
|---|---:|
| MAE | 38.048°C |
| RMSE | 39.701°C |
| Maximum absolute error | 51.148°C |
| Mean signed error | +38.048°C |

The numerical model predicts faster heating than observed
experimentally. The temperature error initially increases
and subsequently decreases as the simulated temperature
approaches the furnace temperature.

Despite the quantitative differences, both temperature
curves exhibit a similar general heating trend.

## Target agreement criteria

The following values are adopted as project-specific
targets rather than standardized acceptance criteria.

| Metric | Target |
|---|---:|
| MAE | <= 4°C |
| RMSE | <= 5°C |
| Maximum absolute error | <= 10°C |
| Absolute mean signed error | <= 2°C |

## Further investigation

- Evaluate the baseline model in accurate mode.
- Investigate the influence of material properties.
- Identify an effective heat transfer coefficient.
- Consider temperature-dependent HTC if necessary.
- Investigate alternative boundary conditions if necessary.
- Compare measured furnace temperature with a constant
  furnace temperature assumption.

## Limitations

- Manual synchronization of independent measurement systems.
- Manual recording of the sample center temperature.
- Approximation of AX30 thermal properties.
- Axisymmetric approximation of the heating process.
- Simplified boundary conditions.
- Uncertainty in the thermocouple position.

Parameter identification and assessment of the resulting
agreement are based on the same experimental dataset.
Therefore, the calibrated model is not independently
validated.

## Status

- [x] Laboratory experiment
- [x] Raw data collection
- [x] Baseline comparison
- [x] Definition of target criteria
- [ ] Material sensitivity study
- [ ] HTC identification
- [ ] Final model comparison