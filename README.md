# DebzFuzzCut
Reverse engineering, runtime analysis, and fuzzing application

Table of Contents
=================

 - [Overview](#overview)
 - [Build](#build)
 - [Configuration](#configuration)
 - [Running](#running)
 - [Results](#results)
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

Configuration
========
Reference [Configuration](docs/configuration.md) to setup applications configuration. Samples provided. 

Running
========

Results
========
Reference [Database](docs/database.md) to interpret results. 

Documentation
========

Roadmap
========
See [ROADMAP.md](ROADMAP.md)
