#include "ReplaySimulationRunner.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>

#include "../io/MeasurementReader.h"
#include "../io/SimulationLogger.h"
#include "../solver/TimeIntegrator.h"
#include "../io/ConsoleReporter.h"
#include "../fem/ElementMatrices.h"

void ReplaySimulationRunner::run(const std::string& measurementFile, const std::string& outputFile, const Mesh& mesh, const UniversalElement& ue, const MaterialModel& material, const BoundaryConditionManager& boundaryConditions, 
	const SimulationConfig& config, const std::vector<double>& initialTemperature, int centerNodeId, double maxTimeStep, ReplaySummary& summary)
{

    

	if (!std::isfinite(maxTimeStep) || maxTimeStep <= 0.0)
	{
		throw std::runtime_error("Maximum time step must be positive and finite.");
	}

    summary = ReplaySummary{};

	MeasurementReader reader(measurementFile);
	SimulationLogger logger(outputFile);

    const auto diagnosticsPath = std::filesystem::path(outputFile).parent_path() / "picard_diagnostics.csv";

    std::ofstream picardLog(diagnosticsPath);

    if (!picardLog.is_open())
    {
        throw std::runtime_error("Failed to open Picard diagnostics file: " + diagnosticsPath.string());
    }

    picardLog<< "fem_step,time_s,dt_s,picard_iterations,picard_final_error,picard_converged\n";

    picardLog << std::setprecision(17);

    const auto energyPath = std::filesystem::path(outputFile).parent_path() / "energy_diagnostics.csv";

    std::ofstream energyLog(energyPath);

    if (!energyLog.is_open())
    {
        throw std::runtime_error("Failed to open energy diagnostics file.");
    }

    energyLog << "fem_step,time_s,dt_s," << "internal_energy_change_j," << "boundary_energy_j," << "energy_residual_j," << "cumulative_internal_energy_j,"
        << "cumulative_boundary_energy_j," << "cumulative_residual_j," << "cumulative_relative_error_pct\n";

    energyLog << std::setprecision(17);

    double cumulativeInternalEnergy = 0.0;
    double cumulativeBoundaryEnergy = 0.0;
    double cumulativeAbsoluteBoundaryEnergy = 0.0;

	std::vector<double> currentTemperature = initialTemperature;

	if (!reader.hasNext())
	{
		throw std::runtime_error("No measurement data found.");
	}

    ConsoleReporter::printHeader("ACCURATE", config.radialElements, config.axialElements);

    std::cout << "Maximum internal FEM dt: " << maxTimeStep << " s\n";
    std::cout << "Measurement file: " << measurementFile << "\n\n";

	MeasurementSample initialSample = reader.next();

    summary.finalCenterTemperature = currentTemperature[centerNodeId];

	double initalTMin = *std::min_element(currentTemperature.begin(), currentTemperature.end());
	double initalTMax = *std::max_element(currentTemperature.begin(), currentTemperature.end());

	logger.logStep(initialSample.timeSeconds, initialSample.furnaceTemperature, currentTemperature[centerNodeId], initalTMin, initalTMax);



    MeasurementSample previousSample = initialSample;

    ConsoleReporter::printAccurateStepHeader();

    while (reader.hasNext())
    {
        MeasurementSample sample = reader.next();

        // Time interval between consecutive measurements
        const double interval = sample.timeSeconds - previousSample.timeSeconds;

        if (!std::isfinite(interval) || interval <= 0.0)
        {
            throw std::runtime_error("Measurement timestamps must be strictly increasing.");
        }

        // Number of internal FEM steps
        const int substeps = static_cast<int>(std::ceil(interval / maxTimeStep));

       

        const double dt = interval / substeps;

        for (int i = 1; i <= substeps; ++i)
        {
            // Linear interpolation of furnace temperature
            const double alpha = static_cast<double>(i) / substeps;

            const double furnaceTemperature = previousSample.furnaceTemperature + alpha * (sample.furnaceTemperature - previousSample.furnaceTemperature);

            auto stepResult = TimeIntegrator::stepNonLinearWithHTC(mesh, ue, material, currentTemperature, dt, 
                boundaryConditions, furnaceTemperature, config.maxPicardIterations, config.picardTolerance);

            double internalEnergyChange = 0.0;
            double boundaryHeatFlow = 0.0;

            for (const Element& element : mesh.elements)
            {
                internalEnergyChange += ElementMatrices::computeInternalEnergyChange(element, mesh, ue, material, 
                    currentTemperature, stepResult.temperature);

                boundaryHeatFlow += ElementMatrices::computeBoundaryHeatFlow(element, mesh, ue, boundaryConditions,
                    stepResult.temperature, furnaceTemperature);
            }

            const double boundaryEnergy = boundaryHeatFlow * dt;

            const double energyResidual = boundaryEnergy - internalEnergyChange;

            cumulativeInternalEnergy += internalEnergyChange;
            cumulativeBoundaryEnergy += boundaryEnergy;

            cumulativeAbsoluteBoundaryEnergy += std::abs(boundaryEnergy);

            const double cumulativeResidual = cumulativeBoundaryEnergy - cumulativeInternalEnergy;

            const double cumulativeRelativeError = cumulativeAbsoluteBoundaryEnergy > 1e-12 ? 100.0 * 
                std::abs(cumulativeResidual) / cumulativeAbsoluteBoundaryEnergy : 0.0;

            currentTemperature = std::move(stepResult.temperature);
            ++summary.femSteps;

            const double femTime = previousSample.timeSeconds + i * dt;

            energyLog << summary.femSteps << "," << femTime << "," << dt << "," << internalEnergyChange << "," << boundaryEnergy << "," << energyResidual 
                << "," << cumulativeInternalEnergy << "," << cumulativeBoundaryEnergy << "," << cumulativeResidual << "," << cumulativeRelativeError << "\n";

            if (!energyLog)
            {
                throw std::runtime_error("Failed to write energy diagnostics.");
            }

            picardLog << summary.femSteps << "," << femTime << "," << dt << "," << stepResult.stats.iterations << "," 
                << stepResult.stats.finalError << "," << (stepResult.stats.converged ? 1 : 0) << "\n";

            if (!picardLog)
            {
                throw std::runtime_error("Failed to write Picard diagnostics.");
            }
        }

        // Save results only at original measurement timestamps
        const double tMin = *std::min_element(currentTemperature.begin(), currentTemperature.end());

        const double tMax = *std::max_element(currentTemperature.begin(), currentTemperature.end());

        logger.logStep(sample.timeSeconds, sample.furnaceTemperature, currentTemperature[centerNodeId], tMin, tMax);

        ++summary.completedSteps;
        summary.simulationTime = sample.timeSeconds - initialSample.timeSeconds;

        summary.finalCenterTemperature = currentTemperature[centerNodeId];

        ConsoleReporter::printAccurateStep(summary.completedSteps, summary.simulationTime, sample.furnaceTemperature, currentTemperature[centerNodeId], substeps);

        previousSample = sample;
    }

	
}
