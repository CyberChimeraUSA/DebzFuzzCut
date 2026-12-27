# Database
Results from runs are stored in a local Sqlite database.

## Tables 
* `Spine`: Root table
* `Results`: Stores results information, executive granularity   
* `Binaries`: Stores loaded binaries and supplemental information
* `ThreadMetadata`: Stores thread creation information
* `MapThreads`: Stores disassembly, instruction order and counts, and a variety of other information
* `RegisterSnapshot`: Stores register snapshots
* `WindowsDataStructures`: Stores Windows data structures (Currently only the PEB). 

![Tables](./images/tables.png)
