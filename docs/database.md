# Database
Results from runs are stored in a local Sqlite database.

## Tables-Summary
* `Spine`: Root table
* `Results`: Stores results information, executive granularity   
* `Binaries`: Stores loaded binaries and supplemental information
* `ThreadMetadata`: Stores thread creation information
* `MapThreads`: Stores disassembly, instruction order and counts, and a variety of other information
* `RegisterSnapshot`: Stores register snapshots
* `WindowsDataStructures`: Stores Windows data structures (Currently only the PEB). 

![Tables](./images/tables.png)

## Tables-Details
### Spine

Columns

![Tables](./images/tables.spine.png)

Example output

![Tables](./images/tables.spine.output.png)

### Results

Columns

![Tables](./images/tables.results.png)

Example output

![Tables](./images/tables.results.output.png)

### Binaries

Columns

![Tables](./images/tables.binaries.png)

Example output

![Tables](./images/tables.binaries.output.png)

### ThreadMetadata

Columns

![Tables](./images/tables.threadmetadata.png)

Example output

![Tables](./images/tables.threadmetadata.output.png)

### MapThreads

Columns

![Tables](./images/tables.mapthreads.png)

Example output

![Tables](./images/tables.mapthreads.output.png)

### RegisterSnapshot

Columns

![Tables](./images/tables.registersnapshots.png)

Example output

![Tables](./images/tables.registersnapshots.output.png)

### WindowsDataStructures

Columns

![Tables](./images/tables.windowsdatastructures.png)

Example output

![Tables](./images/tables.windowsdatastructures.output.png)

