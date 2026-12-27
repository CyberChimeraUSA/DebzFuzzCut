# DebzFuzzCut
Reverse engineering, runtime analysis, and fuzzing application

Table of Contents
=================

 - [Overview](#overview)
 - [Build](#build)
 - [Configuration](#configuration)
 - [Running](#running)
 - [Results](#results)
 - [Tests](#tests)
 - [Documentation](#documentation)
 - [Roadmap](#roadmap)

Overview
========


Build
========
* Windows Visual Studio
  * Open root directory, presets should import
  * Build 'normally' 
* Windows-Debug (CLI) 
  * cmake --preset windows-debug 
  * cmake --build --preset windows-debug 
* Windows-Release (CLI) 
  * cmake --preset windows-release 
  * cmake --build --preset windows-release

Note: Everything should be under the DebzFuzzCut\out\build directory

Configuration
========
Reference [Configuration](docs/configuration.md) to setup applications configuration. Samples provided. 

Running
========
* Windows-CLI: .\DebzFuzzCut.exe `Type` `Path-To-Profile config` `Path-To-System config`
   * Example: .\DebzFuzzCut.exe CLI configWindows.json configSystem.json
 
* Windows Visual Studio: Add configuration to `launch.vs.json` in root directory 
![LaunchSettings](./docs/images/launch.vs.json.png)


Results
========
Reference [Database](docs/database.md) to interpret results. 

Tests
========
* Build DebzFuzzCut\Projects\CodeUnderTestV2 project first. This generates test executables used by integration tests.
* Build Tests (if not built already) 
* Run Tests (run under visual studio or DebzFuzzCut\out\build\{pre-set}\Tests directory)

Documentation
========

Roadmap
========
See [ROADMAP.md](ROADMAP.md)
