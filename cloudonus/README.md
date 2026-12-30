# CloudOnUs

A user-space block device for Linux, written in C++20. It serves an NBD
device from RAM, so you can format it and mount it like a regular disk.

The server is built on **CPF**, a generic event-driven framework that knows
nothing about disks. The block device is one application on top of it.

## CPF: the framework

`CPF<Key, Args>` turns events into tasks and runs them concurrently.

```mermaid
flowchart LR
    S[Input sources<br/>NBD / stdin / signals] -->|fd ready| C[CPF<br/>epoll loop]
    C -->|Key, Args| F[Factory]
    F -->|task| Q[Priority queue]
    Q --> T[Thread pool]
    P[Plugin directory] -->|inotify| L[SOLoader]
    L -->|dlopen| C
```

1. An **input source** exposes a file descriptor that CPF watches with `epoll`.
2. When it is ready, the source returns a `{Key, Args}` pair.
3. The **Factory** creates the task registered for that key.
4. The **thread pool** runs the tasks by priority.

To build something else on CPF, implement `IInputSource`, derive tasks from
`ICPFTask`, and register them with `ConfigInputSource` and `ConfigTask`.

## Life of a write request
1. The kernel sends a request on the NBD socket.
2. `NBDInputSource` reads it and bundles it with the storage and the driver.
3. CPF asks the Factory for the `WRITE` task.
4. A worker thread writes to `RamStorage` and replies to the kernel.

## Design patterns

| Pattern | Where | Why |
|---|---|---|
| Reactor | `CPF` | One thread waits on many inputs |
| Factory | `Factory` | New task types without changing CPF |
| Command | `ITask`, `ICPFTask` | A request becomes an object that can be queued |
| Observer | `Dispatcher`, `CallBack` | `DirMonitor` notifies `SOLoader` about plugins |
| Singleton | `Singleton<T>` | One Logger and one Factory, shared with plugins |
| RAII | `FDCloser`, `FunctionLog` | Resources and logs follow object lifetime |
| Dependency inversion | `IStorage`, `IDriverCommunicator` | Storage and driver can be replaced |

## Concurrency
- Thread pool that can pause, continue, resize and stop at runtime
- Waitable thread-safe priority queue
- `RamStorage`: parallel reads, exclusive writes
- The stop task has high priority, so it overtakes queued I/O

## Plug and play
Copy a `.so` file into the plugin directory while the server runs.
`DirMonitor` detects it with `inotify`, and `SOLoader` loads it with `dlopen`.

## Requirements
- Linux with the `nbd` kernel module
- A C++20 compiler (`g++`)
- `sudo` for access to `/dev/nbd*`

## Run

```bash
sudo modprobe nbd
make integration
```

This starts the server on `/dev/nbd0` with 128 MiB. In a second terminal:

```bash
sudo mkfs.ext4 /dev/nbd0
sudo mkdir -p /mnt/cloud
sudo mount /dev/nbd0 /mnt/cloud
```

Unmount before stopping the server, then press Enter or Ctrl+C.
Data is kept in RAM and is lost when the server stops.

## Tests

```bash
app/test/run_integration.sh      # end-to-end test (needs sudo)
make debug MODULE=thread_pool    # a single framework module test
```

## Layout
| Path | Content |
|---|---|
| `framework/` | CPF, thread pool, factory, plugin loading, logger |
| `concrete/` | NBD communicator and RAM storage |
| `app/` | Read and write tasks, sample plugin, integration test |
