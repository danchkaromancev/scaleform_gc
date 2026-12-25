# scaleform_gc

> [!CAUTION]
> This project is incomplete and not ready for general use.

In Valve games, the Game Coordinator (GC) is a backend service most notably responsible for matchmaking and inventory management (like loadouts and skins). This project redirects the GC traffic to a custom, in-process implementation, eliminating the need for a separate GC server.

## Features

- **Inventory:** Editing, equipping, case opening, stickers, stattrak, storage units, name tags and the in-game store
- **Multiplayer:** Lobbies, dedicated servers and a functional server browser
- Steam P2P networking for inventory data
- Live inventory editing via a WebSocket server
- Works without full Steam API emulation

Operation-related features are not currently planned. Matchmaking is not planned, as a proper implementation would require a centralized server, which this project intentionally avoids.

## Installation (Windows)

### 1. Download the game depots

The game files used by this setup are downloaded through the Steam console. The selected depots are AppID `730`, Depot `731` (shared game files) and Depot `732` (Windows binaries).

1. Make sure the Steam client is running and you are signed in.
2. Open the Steam console by entering `steam://open/console` in the Windows Run dialog (`Win + R`).
3. Run these commands in the Steam console, one at a time:

   ```text
   download_depot 730 731 4482516589843985308
   download_depot 730 732 4547300528300298501
   ```


4. Wait for each depot download to finish. Steam prints the download location in the console when it completes. By default, the files are saved under:

   ```text
   <Steam folder>\steamapps\content\app_730\depot_731
   <Steam folder>\steamapps\content\app_730\depot_732
   ```

5. Create a clean game folder. Copy the contents of both depot folders into that same folder, preserving the directory structure. Merge folders when prompted and allow the Windows depot files to be added to the shared files.

### 2. Install scaleform_gc

1. Download the Windows build of `scaleform_gc` from the repository's Releases page.
2. Open the game folder created in the previous step.
3. Back up the existing launcher executables before replacing them (for example, `csgo.exe` and `srcds.exe`, if present).
4. Extract the `scaleform_gc` archive into the game folder and replace files when prompted.

### 3. Launch

Launch the game from the game folder. If the VAC warning message appears, try launching the game with the `-steam` argument.

## Inventory editing

### Realtime editing

The GC exposes a local WebSocket API for inventory editors. An editor can read the inventory and send changes while the game is running. Changes appear in-game immediately and are saved to inventory.txt. In-game inventory changes are also sent to the connected editor.

A web-based realtime editor is available [here](https://github.com/mikkokko/csgo_invedit). The default `inventory_editor_origin` in `csgo_gc/config.txt` allows connections from its site. To use another editor, set it to the `Origin` that editor provides.

### Offline editing

See [available GUI editors](https://github.com/mikkokko/csgo_gc/issues/82). There is also a guide for editing inventory.txt by hand [here](https://gist.github.com/dricotec/1ae3deb06c42012970c00df914348e76) if you want to do that for some reason.

## Configuration

See [csgo_gc/config.txt](examples/config.txt) for available options.

## Bug reports and support

Report bugs by opening an issue and following the instructions. If the issue doesn't appear to be strictly GC related, verify that it doesn't happen on a clean game (no `scaleform_gc` installed).

For support, ideas, and general discussion, use [Discussions](https://github.com/mikkokko/csgo_gc/discussions).

## Building

Requires Git, vcpkg, CMake 3.20+, and a compiler with C++20 support. See [the continuous build workflow](.github/workflows/build.yml) for details.

## License

[2-Clause BSD](LICENSE)

## Authors

* **Mikko Kokko** - Original project author
* **Lime5568** - Author and maintainer of this fork
* **Theeto** - Code reused from the predecessor project, unusual loot lists