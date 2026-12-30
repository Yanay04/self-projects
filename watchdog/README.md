# Watchdog

A Linux watchdog library in C that keeps a program alive.
The program and a separate watchdog process monitor each other with
`SIGUSR1` heartbeats. If one of them dies, the other brings it back.

## Features
- Two-way monitoring: the watchdog is protected too
- Restarts the program with its original command-line arguments
- Small API: `WDStart` and `WDStop`
- Thread- and process-safe logger

## How it works
1. `WDStart` starts a monitoring thread and a watchdog process.
2. The two sides complete a handshake.
3. Each side sends `SIGUSR1` heartbeats and counts the missed ones.
4. After too many misses, the surviving side recreates the other.
5. `WDStop` shuts both down and restores the previous `SIGUSR1` handler.

## Usage

```c
#include "watch_dog.h"

int main(int argc, char* argv[])
{
    /* handshake timeout: 3 ticks, max missed heartbeats: 3, tick: 1 sec */
    if (WD_SUCCESS != WDStart(argc, argv, 3, 3, 1, "watch_dog.log"))
    {
        return 1;
    }

    /* protected code */

    return (WD_SUCCESS == WDStop()) ? 0 : 1;
}
```

`SIGUSR1` is reserved while protection is active. The program must run
from a directory that contains `bin/WD`.

## Build and test

```bash
make all          # builds bin/libWD_client.so and bin/WD
make black_box    # builds and runs the black-box tests
make clean
```

## Layout
| Path | Content |
|---|---|
| `include/`, `src/` | Watchdog API, client, watchdog process, logger |
| `../ds/` | Scheduler and data structures it builds against |
| `test/` | Black-box tests |
