# scaleform_gc

> [!CAUTION]
> This project is incomplete and not ready for general use.

In Valve games, the Game Coordinator (GC) is a backend service most notably responsible for matchmaking and inventory management (like loadouts and skins). This project redirects the GC traffic to a custom, in-process implementation, eliminating the need for a separate GC server.

## Features

- **Inventory:** Editing, Equipping, Case, Stickers, Souvenir, StatTrak, Name Tags, Music Kits and the in-game store
- **Multiplayer:** Lobbies, dedicated servers and a functional server browser
- Steam P2P networking for inventory data
- Live inventory editing via a WebSocket server
- [Multi-version support](docs/versions.md) (experimental)
- Works without full Steam API emulation

Missing inventory features are planned. Operation-related features are not currently planned. Matchmaking is not planned, as a proper implementation would require a centralized server, which this project intentionally avoids.

## Installation

1. Download the required game build by running these commands in the Steam console (`steam://open/console`):

   ```bash
   Client
   download_depot 730 731 8557734092855680077
   download_depot 730 732 8776882849998287945
   
   Dedicated Server
   download_depot 730 731 8557734092855680077
   download_depot 740 740 3186638747385351689
   ```

2. Copy the contents of both downloaded depots (`steamapps/content/app_730/depot_731` and `depot_732`) into one folder.
3. Download the latest version from the [Releases](../../releases) section and extract it into the game directory
4. Launch the game. If you get the annoying VAC message box, launch the game with the -steam argument

## Bug reports and support

Report bugs by opening an issue and following the instructions. If the issue doesn't appear to be strictly GC related, verify that it doesn't happen on a clean game (no csgo_gc installed).

For support, ideas, and general discussion, use [Discussions](https://github.com/mikkokko/csgo_gc/discussions).

## Building

Requires Git, vcpkg, CMake 3.20+, and a compiler with C++20 support. See [the continuous build workflow](.github/workflows/build.yml) for details.

## License

[2-Clause BSD](LICENSE)

## Credits
* **Mikko Kokko** - Author
* **Theeto** - Code reused from the predecessor project, unusual loot lists
