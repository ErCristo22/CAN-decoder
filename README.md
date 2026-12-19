# CAN-decoder

A C and C++ decoder that reads CAN frames from a virtual car ([ICSim](https://github.com/zombieCraig/ICSim) on Linux SocketCAN) and prints the **speed**, **turn signals** and **door lock state**.

I found the message IDs and byte layouts myself by watching the bus with `cansniffer`, then wrote the decoders in C first and rewrote them in C++.

## Requirements

- Linux with SocketCAN (`vcan` kernel module) and `can-utils`
- ICSim
- `g++` with C++17 support and CMake 3.16 or newer
- Internet access on the first configure, because CMake downloads GoogleTest

```bash
sudo apt install build-essential cmake can-utils
```

## Signals

See docs/signals.md

## Setup

Create and start the virtual CAN interface:

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

If `vcan0` already exists, the second command fails harmlessly. Then start ICSim in two terminals (see its README):

```bash
./icsim vcan0
./controls vcan0
```

Click the controller window to send input: **Up** accelerates, **Left/Right** are the turn signals, and **Shift + A/B/X/Y** locks and unlocks doors.

## Build and run

### C++ version

```bash
cmake -S . -B build
cmake --build build
./build/decoder
```

### C version

```bash
gcc -Wall -Wextra c_version/decoder.c -o c_version/decoder
./c_version/decoder
```

### Tests

```bash
./build/decoder_tests        # or: ctest --test-dir build
```

To test with a message you send yourself:

```bash
cansend vcan0 188#03000000    # both turn signals
cansend vcan0 19B#00000F000000  # all doors locked
```

## Design

The code is split in two layers:

- **`decoder.hpp` / `decoder.cpp`** hold the decoding logic and no I/O. Each message type has one function that takes a `Frame` and returns a `std::optional`:

  ```cpp
  std::optional<TurnSignals> decode_turn_signals(const Frame& f);
  std::optional<DoorStates>  decode_doors(const Frame& f);
  std::optional<double>      decode_speed_kmh(const Frame& f);
  ```

  Each function checks the CAN ID, then the data length, then extracts the value. It returns `std::nullopt` for a wrong ID or a frame that is too short, so malformed input never reads bytes that aren't part of the message.

- **`main.cpp`** owns everything that touches the system: opening and binding the SocketCAN socket, converting the kernel's `can_frame` into a `Frame`, and printing. It prints only when a value **changes**, because the bus sends the same frame many times per second.

Keeping the decoders free of sockets and printing is what makes them easy to unit test: a test builds a `Frame` by hand and checks the result, with no CAN bus needed.

## Project layout

```
CAN-decoder/
├── CMakeLists.txt
├── c_version/       C implementation
├── src/             decoder.hpp, decoder.cpp, main.cpp
└── tests/           GoogleTest unit tests
```

## Debugging with sanitizers

To check for memory errors and undefined behavior, build in a separate folder:

```bash
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -D_GLIBCXX_ASSERTIONS"
cmake --build build-san
./build-san/decoder_tests
```

## Limitations

- Only classic CAN frames (up to 8 bytes) are handled, not CAN FD.
- The IDs and byte layouts are specific to ICSim, and a real car would differ.
- The last byte of many frames looks like a counter or checksum and is ignored.
