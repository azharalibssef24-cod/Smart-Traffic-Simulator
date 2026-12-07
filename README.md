# Smart Traffic Intersection Process Simulator

This Operating Systems project simulates a four-way intersection on Ubuntu Linux in VMware. The C backend runs in the terminal or through the optional C++ Qt 6 GUI.

## Open the project in Ubuntu

Extract `Smart-traffic-simulator.zip` and copy the extracted folder into your Ubuntu home directory. Open Terminal and run:

```bash
cd "$HOME/Smart-traffic-simulator"
ls
```

You should see `backend`, `gui`, `tests`, `Makefile`, and `CMakeLists.txt`. If you used VMware Shared Folders, run `ls /mnt/hgfs` to see the exact share name. Copy the extracted project folder into Ubuntu before building.

## Run the terminal version

```bash
sudo apt update
sudo apt install build-essential
make
./build/bin/traffic_backend
```

To compile directly with GCC instead of using `make`, run this from the same project folder:

```bash
mkdir -p build/bin
gcc -D_POSIX_C_SOURCE=200809L -Ibackend/include -O2 -g -Wall -Wextra -std=c11 -pthread -fopenmp backend/src/*.c -o build/bin/traffic_backend
./build/bin/traffic_backend
```

At the `traffic>` prompt, try:

```text
START 24 42
STATUS
STEP
SAFETY
RUN
QUIT
```

`START 24 42` generates 24 vehicles using seed 42. `STATUS` shows the current state, `STEP` advances one step, `SAFETY` shows two resource allocation examples, and `RUN` finishes the simulation. Use `STOP` to end the current run or `QUIT` to exit the program. The supported vehicle count is 1–200.

## Run the GUI

In the Ubuntu desktop, open Terminal in the project folder. The GUI build requires CMake 3.21 or later.

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev python3
make gui
./build-qt/bin/traffic_gui
```

1. Set the vehicle count. Enter a seed to repeat the same vehicle setup with the same count, or leave it blank for a random run. The activity log shows the seed used.
2. Set the **Playback interval**. At 1000 ms per step, playback advances once per second. A smaller value makes playback faster.
3. Click **Start simulation**. Use **Pause**, **Resume**, or **Single step** to follow the crossings. **Run to completion** finishes the run, and **Refresh status** reads the current state without advancing it.
4. Click **Banker's safety** to show an empty intersection with a safe allocation and a contested example with no safe completion order.

The road labels identify vehicle types: **C** car, **M** motorcycle, **T** truck, **B** bus, and **+** ambulance. The direction table displays queue counts, worker process IDs, and the next vehicle. Worker PIDs clear when the run finishes, while the activity log retains them.

## Demonstrate ambulance priority

Look for an ambulance and an ordinary vehicle waiting in the **same direction**. Pause and use **Single step** to follow their crossing order. The ambulance moves ahead of ordinary vehicles in its queue and crosses when its direction is green and resources are available. Vehicles with equal priority keep their arrival order. Ambulance priority keeps the normal traffic signal schedule.

## Run the tests

```bash
sudo apt install python3
make test
```

After building the GUI, run both the backend integration tests and the Qt smoke test:

```bash
ctest --test-dir build-qt --output-on-failure
```

The backend tests check simulation behavior, including ambulance crossing order. Python drives the automated tests. The simulator runs in C and the interface runs in C++.

## Project structure

| Path | Purpose |
| --- | --- |
| `backend/src/` | Simulation, traffic queues and signals, worker processes, synchronization, resource allocation, and statistics |
| `backend/include/` | C headers |
| `gui/` | Qt controls and intersection visualization |
| `tests/` | Automated backend test script |
| `Makefile` | Terminal build, tests, and GUI build shortcut |
| `CMakeLists.txt` | Qt build and test configuration |

The backend starts one worker process per direction and communicates with workers through pipes. POSIX threads perform concurrent tasks, mutexes protect shared state, and a semaphore limits simultaneous crossings. Banker's algorithm checks whether a resource allocation leaves a safe completion order. OpenMP aggregates the direction queue lengths. The GUI launches the same backend in JSON mode and displays its state.

## Common setup issues

- If CMake cannot find Qt 6, install `qt6-base-dev` and run `make gui` again.
- If Ubuntu reports that `dpkg` was interrupted, run `sudo dpkg --configure -a`, then retry the package installation.
- If `make` cannot find the requested target, use `ls` to check that you are inside the folder containing `Makefile`.
