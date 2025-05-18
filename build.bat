@echo off
:: AlgoEdge Build Script for Windows
echo ===================================================
echo           AlgoEdge Build Script for Windows
echo ===================================================

:: Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake is not found in your PATH.
    echo Please install CMake from https://cmake.org/download/
    exit /b 1
)

:: Create build directory if it doesn't exist
if not exist build mkdir build

:: Navigate to build directory
cd build

:: Configure with CMake
echo.
echo Configuring with CMake...
cmake ..

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: CMake configuration failed.
    exit /b 1
)

:: Build the project
echo.
echo Building AlgoEdge...
cmake --build . --config Release

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: Build failed.
    exit /b 1
)

echo.
echo ===================================================
echo          Build completed successfully!
echo ===================================================
echo.
echo You can now run the examples from the build/examples/Release directory.
echo Example usage: examples\Release\simple_strategy.exe ..\examples\sample_data.csv
echo.

cd ..
