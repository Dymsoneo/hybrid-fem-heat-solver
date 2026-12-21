# Furnace experiment — calibration record

## Experimental setup

- Date: 2026-12-18.
- Sample: cylindrical AX30 magnesium alloy; radius 15 mm, height 60 mm.
- Horizontal arrangement in a through-type furnace; both openings were uncovered.
- Furnace controller setpoint: 300 °C.
- Furnace temperature measured by the Arduino Uno R3 / MAX6675 module (nominal acquisition frequency 2 Hz).
- Sample center temperature recorded manually at nominal 10 s intervals using a separate thermocouple and a stopwatch.
- Analysis window: 0–2400 s; 240 valid center-temperature readings at their recorded timestamps. No resampling of the experimental center readings.
- Original Realtime session: `raw_data/session_008`. The session extended beyond the comparison window and ended after Arduino disconnection. The source session remains unmodified.

## Numerical setup

- Baseline E01: Realtime, pure magnesium, initial temperature 26 °C, density 1760 kg/m³, mesh 5 radial × 20 axial elements, Picard tolerance 0.001, maximum 20 iterations.
- Lateral surface: constant or temperature-dependent HTC; both end surfaces insulated.
- E02–E12: Accurate replay of the same acquisition. Refer to the archived configuration of each run for exact numerical parameters.
- E03–E12: AZ31 thermophysical data used as a proxy for AX30, not a measured AX30 material card.
- Source: Lee et al., *Thermal Conductivity of Magnesium Alloys in the Temperature Range from −125 °C to 400 °C*, International Journal of Thermophysics 34 (2013), 2343–2350, Table 2. DOI: https://doi.org/10.1007/s10765-011-1145-1

## Comparison method

The calculated center temperature is interpolated at the original experimental timestamps. Error is defined as simulated minus measured center temperature. Metrics: MAE, RMSE, maximum absolute error and mean signed error (bias). All use the same 240 points.

Working targets (not a formal validation standard): MAE ≤ 4 °C, RMSE ≤ 5 °C, maximum absolute error ≤ 10 °C and absolute bias ≤ 2 °C.

## Recorded results

HTC in W/(m² K); errors in °C. These values are transcribed from the run summaries. Recomputed values are exported by `summarize.py`.

| Run | Material | HTC | MAE | RMSE | Max abs. error | Bias |
|---|---|---:|---:|---:|---:|---:|
| E01 | Pure Mg | 30 | 38.048 | 39.701 | 51.148 | 38.048 |
| E02 | Pure Mg | 30 | 38.048 | 39.701 | 51.149 | 38.048 |
| E03 | AZ31 proxy | 30 | 39.979 | 41.746 | 54.094 | 39.979 |
| E04 | AZ31 proxy | 25 | 31.068 | 33.057 | 42.533 | 31.068 |
| E05 | AZ31 proxy | 20 | 19.592 | 21.826 | 28.280 | 18.426 |
| E06 | AZ31 proxy | 15 | 11.090 | 12.577 | 21.496 | −0.335 |
| E07 | AZ31 proxy | 14 | 11.307 | 13.697 | 25.516 | −5.155 |
| E08 | AZ31 proxy | 16 | 11.846 | 13.073 | 20.582 | 4.076 |
| E09 | AZ31 proxy | 25 → 8 | 2.141 | 2.516 | 5.747 | 2.043 |
| E10 | AZ31 proxy | 25 → 10 | 6.498 | 7.147 | 11.728 | 6.463 |
| E11 | AZ31 proxy | 25 → 12 | 10.664 | 11.609 | 16.839 | 10.649 |
| E12 | AZ31 proxy | 25 → 7 | 0.838 | 1.068 | 2.925 | −0.241 |

Selected calibrated variant: E12. Lateral HTC table:

| Surface temperature [°C] | HTC [W/(m² K)] |
|---:|---:|
| 25 | 25 |
| 240 | 7 |
| 300 | 7 |

## Scope and limitations to document

- AZ31 is used as a proxy for AX30.
- Radiation, contact heat transfer and spatial furnace temperature variations are not resolved explicitly.
- Start synchronization and manual sample-center measurements have uncertainty.
- The furnace temperature changes around minute 17; the cause is unconfirmed.
- HTC is an effective calibrated boundary parameter. Calibration and evaluation use the same experiment; no independent validation of its transferability is claimed.

## Reproduction

From the repository root:

```powershell
python validation/furnace_experiment/summarize.py
```

Outputs: `processed_data/experiment_summary.csv` and `plots/summary_temperature.png`, `plots/summary_error.png`, `plots/summary_rmse.png`.

Preserve the original acquisition, measured center temperatures, per-run simulation files, configuration, material and HTC tables. Document any verified transcription corrections separately.
