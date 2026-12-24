# koi::network — TcpListener + DualNetworkManager

C++20 / Boost.Asio TCP listener that works with both motherboard Ethernet and Wi-Fi on Linux (Arch and similar).

This package implements the header you showed and adds a practical dual-NIC helper.

## Key facts

- At the socket level Ethernet (`en*`, `eth*`) and Wi-Fi (`wl*`) are just different network interfaces.
- Binding to `0.0.0.0:port` accepts connections arriving on **any** interface (Ethernet + Wi-Fi + loopback).
- You do **not** need separate `TcpListener` classes for wired vs wireless.
- Optional `SO_BINDTODEVICE` pinning is provided for cases where you want traffic restricted to one NIC (requires `CAP_NET_RAW` or root).

No hardware register writes, no guessed pinouts, no bare-metal PHY code. Everything is OS-level networking.

## Files

```
koi_network/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── TcpListener.hpp          # matches your original declaration (+ tiny acceptor() accessor)
│   └── DualNetworkManager.hpp
└── src/
    ├── TcpListener.cpp
    ├── DualNetworkManager.cpp
    └── main.cpp                 # demo that lists interfaces and listens on port 8080
```

## Build (Arch Linux)

```bash
sudo pacman -S boost cmake gcc
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Run

```bash
./build/koi_server          # default port 8080
./build/koi_server 9000     # custom port
```

Example output:

```
Interfaces:
  lo -> 127.0.0.1 [LO]
  enp3s0 -> 192.168.1.10 [ETH]
  wlp2s0 -> 192.168.1.20 [WIFI]

[DualNet] listening on 0.0.0.0:8080  (Ethernet + Wi-Fi + loopback)
Server running. Press Ctrl-C to stop.
```

## Using DualNetworkManager

```cpp
boost::asio::io_context io;
koi::network::DualNetworkManager net(io, 8080);

// List interfaces
for (const auto &i : net.enumerate()) { ... }

// Most common: accept on every interface
net.start_all();

// Or pin to a specific NIC (needs privileges)
net.start_interface("enp3s0");

// Or simple priority sketch (Ethernet preferred, then Wi-Fi)
net.start_failover();

io.run();
```

## Notes on the original header

- The public surface of `TcpListener` is exactly what your screenshot declared, plus a small non-breaking `acceptor()` accessor so `DualNetworkManager` can apply `SO_BINDTODEVICE` when requested.
- Copy constructor / assignment remain deleted.
- `do_accept()` recursively re-arms the async accept loop while the acceptor is open.

## Limitations (honest)

- This is host OS networking, not AST2500 BMC firmware or bare-metal driver code.
- The RJ45 management jack on the reference A30X board is documented only as “connector appearance observed”; no electrical nets were traced.
- Wi-Fi classification is by Linux interface name prefix only.
- Full link-state monitoring / automatic failover would need additional netlink or ethtool integration; the current `start_failover()` is a one-shot preference at start-up.

## License

Use freely with your Jowiphon / koi project. No warranty.
