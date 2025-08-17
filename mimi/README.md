# Mimi Chat Module

This is a minimal, self-contained chat module extracted from the qTox project. It provides the core functionality for peer-to-peer, encrypted chat using the Tox protocol.

## How to Build

To build the example application, you will need to have Qt6 and `toxcore` installed on your system. You can then build the project using CMake:

```bash
mkdir build
cd build
cmake ..
make
```

This will create an executable named `mimi-chat` in the `build` directory.

## How it Works

The chat module is built on top of the `toxcore` library, which handles the low-level details of the Tox protocol.

### Peer Discovery

Peer discovery is the process of finding other users on the Tox network. It works as follows:

1.  **Bootstrap Nodes:** When the application starts, it connects to one or more "bootstrap nodes". These are hardcoded servers (listed in `res/nodes.json`) that are known to be part of the Tox network.
2.  **DHT:** The bootstrap nodes introduce the client to the Tox Distributed Hash Table (DHT). The DHT is a decentralized network of nodes that stores information about other users.
3.  **Finding Friends:** Once connected to the DHT, the client can look up other users by their Tox ID (a public key).

The `Core::bootstrapDht()` function in `core/core.cpp` is responsible for initiating this process.

### P2P Connections

Once a friend is found on the DHT, `toxcore` attempts to establish a direct peer-to-peer (P2P) connection with them. This is done using a technique called "hole punching", which allows two clients behind NATs to connect to each other. If a direct connection cannot be established, `toxcore` will fall back to relaying traffic through a TCP relay node.

## How to Use

To use this module in your own project, you will need to:

1.  **Include the `mimi` directory** in your project.
2.  **Link against Qt6 and `toxcore`.**
3.  **Create an instance of the `Core` class.** This is the main class that manages the `toxcore` instance. You will need to provide it with a list of bootstrap nodes.
4.  **Use the `ChatForm` widget** to display a chat window. You will need to provide it with a `Chat` object, which represents a conversation with a friend.
5.  **Connect to the signals and slots** of the `Core` object to receive notifications about new messages, friend requests, etc.
