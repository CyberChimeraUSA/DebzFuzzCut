# System Configuration

The engine reads system configuration at startup. The file path is the CLI 3rd argument. Filename can be 'anything', but file contents need to be valid Json. 

## `sample`
Sample configuration contains a valid example that can be used as a starting point or supplied directly.

[configSystem.sample.json](samples/configSystem.sample.json)

## `database`

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `database.dropOnRestart` | bool | `false` | If `true`, existing tables are dropped on startup and the database starts empty. **Destroys previous run data.** |
| `database.databasePath` | path | `EngineDatabase.db` | SQLite database file. Relative paths are resolved against the working directory. |
| `database.runId` | integer | 0 | Identifier stored with every record from this run. Use a unique value per run to tell results apart. |

## `logs`

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `logs.clearOldLogs` | bool | `false` | Delete existing log files at startup. |
| `logs.flushRate` | integer | `1` | How often logs are flushed to disk, in seconds. |
| `logs.logDirectory` | path | `""` | Directory for log files. |
| `logs.logLevel` | string | `info` | One of `trace`, `debug`, `info`, `warn`, `error`, `critical`, `off`. |
| `logs.maxFiles` | integer | `3` | Number of rotated log files to keep. |
| `logs.maxFileSizeMB` | integer | `5` | Size in MB at which a log file rotates. |

Total log disk usage is bounded by roughly `maxFiles × maxFileSizeMB`.
