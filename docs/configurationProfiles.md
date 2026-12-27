# Profile Configuration

A run file describes which programs to launch and what to do with them.

## Structure

```
(root)
├── executives[]          one entry per target program
│   └── executive
│       ├── executablePath, executableCliArgs, executiveName
│       ├── managers[]    what to do with the target
│       │   └── profile   (type, timespan, threadValues)
│       └── startOptions
└── operations            run-wide settings
```

## `operations`

| Key | Type | Required | Description |
|-----|------|----------|-------------|
| `operations.type` | string | yes | Operation mode. Allowed values: `RECON` (More to come.....). |

## `executives[].executive`

| Key | Type | Required | Description |
|-----|------|----------|-------------|
| `executiveName` | string | yes | Friendly name shown in logs and output. |
| `executablePath` | path | yes | Program to launch. Relative paths are resolved against working directory. On Windows, escape backslashes in JSON (`\\`) or use forward slashes. |
| `executableCliArgs` | string | no | Arguments passed to the program, as a single string. |
| `managers` | array | yes | Managers applied to this program. See below. |
| `startOptions` | object | no | Launch behavior. See below. |

## `managers[].profile`

| Key | Type | Description |
|-----|------|-------------|
| `type` | string | Profile type. Determines which `threadValues` apply. Allowed: `RECON_MAP_THREADS` (More to come.....). |
| `timespan` | integer | `-1` or `n > 0`. Maximum duration: `-1` means no limit. Minimum duration: `1` means one second   |
| `threadValues` | object | Settings for thread profiles (below). |

### `threadValues` (for `RECON_MAP_THREADS`)

| Key | Type | Description |
|-----|------|-------------|
| `startLocation` | string | Where tracing begins. `INIT` or an `imported function`. `INIT` would be system breakpoint on main thread or entry point of a new thread   |
| `stepsToTake` | string | Steps to execute. `-1` or `n > 0`. Maximum duration: `-1` means run until exit or killed. Minimum duration: `1` means one step  |
| `threadsToProcess` | string | Threads to trace (disassemble). `-1` or `n > 0`. `-1` will trace all threads created by process, `1` will trace main thread (first thread created), `2` will trace second thread created, and so on...   | 
| `takeRegSnapshot` | string | `"true"` or `"false"`. Capture register state at each step. |

## `startOptions`

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `clearDbgFlag` | bool | `false` | Clear the debugger-present flag in the target at launch (Windows-Only so far). |
| `startParamaters` | string | "" | Numeric for flags passed in CreateProcess (Windows-Only so far).|
| `storePeb` | bool | `false` | Store a copy of the process environment block (Windows-Only). |


## `sample`
Sample configurations contains a valid example (if CodeUnderTestV2 projects are built) that can be used as a starting point or supplied directly.

* [configProfile.recon.infinite.sample.json](samples/configProfile.recon.infinite.sample.json)
  * Disassembles and snapshots registers all threads from entry until process is killed.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.functionstart.sample.json](samples/configProfile.recon.functionstart.sample.json)
  * Disassembles and snapshots registers all threads from the function symbol until process is killed.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.functionstart.finitetime.sample.json](samples/configProfile.recon.functionstart.finitetime.sample.json)
  * Disassembles and snapshots registers all threads from the function symbol for 60 seconds.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.functionstart.finitesteps.sample.json](samples/configProfile.recon.functionstart.finitesteps.sample.json)
  * Disassembles and snapshots registers all threads from the function symbol for 10 steps/traps only.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.infinite.singlethread.sample.json](samples/configProfile.recon.infinite.singlethread.sample.json)
  * Disassembles and snapshots registers for second thread that was spawned.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.infinite.mixedthreads.sample.json](samples/configProfile.recon.infinite.mixedthreads.sample.json)
  * Disassembles and snapshots registers for first, second, and third thread that were spawned.
  * Clears debug flag from PEB and stores PEB in a table.
* [configProfile.recon.multiple.sample.json](samples/configProfile.recon.multiple.sample.json)
  * Disassembles and snapshots registers for multiple executables at once.
  * Clears debug flag from PEB and stores PEB in a table.


