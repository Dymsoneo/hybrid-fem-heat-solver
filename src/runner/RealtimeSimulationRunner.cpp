#include "RealtimeSimulationRunner.h"

#include <chrono>

#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <cstdint>
#include <conio.h>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <fstream>

#include "../io/SerialReader.h"
#include "../io/SimulationLogger.h"
#include "../solver/TimeIntegrator.h"
#include "../io/RealtimePerformanceLogger.h"
#include "../io/ExperimentLogger.h"
#include "../io/SessionManager.h"
#include "../io/SessionMetadata.h"





void RealtimeSimulationRunner::run(const std::string& portName, int baudRate, const Mesh& mesh, const UniversalElement& ue, const MaterialModel& material, const BoundaryConditionManager& boundaryConditions,
    const SimulationConfig& config, const std::vector<double>& initialTemperature, int centerNodeId, int maxSteps, const AppConfig& app, const std::string& configPath)
{
    if (maxSteps <= 0)
    {
        throw std::runtime_error("Max steps must be greater than 0");
    }

    if (centerNodeId < 0 ||
        static_cast<size_t>(centerNodeId) >= initialTemperature.size())
    {
        throw std::runtime_error("Invalid center node ID");
    }

    SerialReader serialReader;
    serialReader.open(portName, baudRate);

    std::cout << "\nArduino connected.\n";
    std::cout << "Press ENTER to start the experiment...\n";

    std::cin.get();

    serialReader.clearInputBuffer();

    std::cout << "Experiment started.\n";
    std::cout << "Press Q to stop after the current step.\n\n";

    ConsoleReporter::printHeader("REALTIME", config.radialElements, config.axialElements, portName, baudRate);


    const auto sessionDir = SessionManager::createSessionDirectory();

	SessionMetadata::writeInitial(sessionDir, app, configPath);
    int completedSteps = 0;
    double currentTime = 0.0;
    bool stoppedByUser = false;

    std::vector<double> currentTemperature = initialTemperature;

    try {


        

        SimulationLogger logger((sessionDir / "simulation.csv").string());

        RealtimePerformanceLogger performanceLogger((sessionDir / "performance.csv").string());

        ExperimentLogger experimentLogger((sessionDir / "acquisition.csv").string(), ExperimentLogFormat::Acquisition);

        std::cout << "Session directory: " << sessionDir.string() << '\n';


        std::ofstream picardLog(sessionDir / "picard_diagnostics.csv");

        if (!picardLog.is_open())
        {
            throw std::runtime_error("Failed to open Picard diagnostics file.");
        }

        picardLog << "fem_step,time_s,dt_s,picard_iterations,picard_final_error,picard_converged\n";

        picardLog << std::setprecision(17);

        MeasurementSample previousSample = serialReader.readSample();
        experimentLogger.logSample(previousSample);



        double initialTMin = *std::min_element(currentTemperature.begin(), currentTemperature.end());

        double initialTMax = *std::max_element(currentTemperature.begin(), currentTemperature.end());

        logger.logStep(currentTime, previousSample.temperatureC, currentTemperature[centerNodeId], initialTMin, initialTMax);

        std::cout << "Initial furnace temperature: " << previousSample.temperatureC << " C\n";

        std::cout << '\n';
        ConsoleReporter::printStepHeader();

        for (int step = 1; step <= maxSteps; ++step)
        {

            if (_kbhit())
            {
                const int key = _getch();

                if (key == 'q' || key == 'Q')
                {
                    stoppedByUser = true;
                    std::cout << "\nExperiment stopped by user.\n";
                    break;
                }
            }

            MeasurementSample sample = serialReader.readSample();
            experimentLogger.logSample(sample);

            if (sample.sampleId != previousSample.sampleId + 1)
            {
                throw std::runtime_error(
                    "Missing or out-of-order measurement sample");
            }

            const std::uint32_t deltaMs = sample.arduinoTimeMs - previousSample.arduinoTimeMs;

            const double dt = deltaMs / 1000.0;

            if (dt <= 0.0 || dt > 2.0)
            {
                throw std::runtime_error(
                    "Invalid measurement time interval");
            }

            const double furnaceTemperature = sample.temperatureC;

            const auto startTime = std::chrono::steady_clock::now();

            auto stepResult = TimeIntegrator::stepNonLinearWithHTC(mesh, ue, material, currentTemperature, dt, boundaryConditions, furnaceTemperature, config.maxPicardIterations, config.picardTolerance);

            const auto endTime = std::chrono::steady_clock::now();

            const double computeTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

            const double computeTimeSeconds = computeTimeMs / 1000.0;

            const double realtimeFactor = computeTimeSeconds > 0.0 ? dt / computeTimeSeconds : 0.0;

            const bool deadlineMissed = computeTimeSeconds > dt;

            currentTemperature = std::move(stepResult.temperature);
            currentTime += dt;

            const double tMin = *std::min_element(currentTemperature.begin(), currentTemperature.end());

            const double tMax = *std::max_element(currentTemperature.begin(), currentTemperature.end());

            logger.logStep(currentTime, furnaceTemperature, currentTemperature[centerNodeId], tMin, tMax);

            performanceLogger.logStep(step, currentTime, computeTimeMs, stepResult.stats.iterations, realtimeFactor, deadlineMissed);

            picardLog << step << "," << currentTime << "," << dt << "," << stepResult.stats.iterations << "," 
                << stepResult.stats.finalError << "," << (stepResult.stats.converged ? 1 : 0) << "\n";

            if (!picardLog)
            {
                throw std::runtime_error(
                    "Failed to write Picard diagnostics.");
            }

            ConsoleReporter::printStep(step, currentTime, furnaceTemperature, currentTemperature[centerNodeId], realtimeFactor, deadlineMissed);

            previousSample = sample;

            completedSteps = step;
        }

        SessionMetadata::writeFinal(sessionDir, stoppedByUser ? "stopped" : "completed", completedSteps, currentTime);
	}
	catch (const std::exception& e)
	{
        try
        {
            SessionMetadata::writeFinal(sessionDir, "failed", completedSteps, currentTime);
        }
        catch (const std::exception& metadataError)
        {
            std::cerr << "Warning: Could not update session metadata: " << metadataError.what() << '\n';
        }

        throw;
	}
    ConsoleReporter::printSummary(stoppedByUser ? "STOPPED" : "COMPLETED", completedSteps, currentTime, currentTemperature[centerNodeId], sessionDir.string());
}
