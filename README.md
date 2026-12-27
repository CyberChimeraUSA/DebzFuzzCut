# DebzFuzzCut
Reverse engineering, runtime analysis, and fuzzing application.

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
Reverse engineering, runtime analysis, and fuzzing application (future feature) that is currently supported on Windows. The output is currently written to a SQLite database ([Results](#results)). The intention of the SQLite database is to store results of one to several runs and copy them elsewhere. The initial release supports disassembly and register snapshotting. More advanced features are in the works and will be added in future releases ([Roadmap](#roadmap)).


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

*Note:*
* *Everything should be under the DebzFuzzCut\out\build directory*
* *Dependencies will be pulled and built, defined here DebzFuzzCut\CMakeLists.txt*

Configuration
========
Reference [Configuration](docs/configuration.md) to setup applications configuration. Samples provided. 

Running
========
*Note: runId in configSystem.json needs to be unique each run*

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
