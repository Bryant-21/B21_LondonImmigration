# London Immigration

The companion for [BACUP](https://github.com/Bryant-21/bacup)'s Fallout: London conversion. You need your own Fallout: London
install: BACUP converts it, and this makes London live next to the Commonwealth. It does nothing on its own.

## Requirements

- Fallout 4 Old Gen 1.10.163, Next Gen 1.10.984 or the latest Anniversary Edition (1.11.x).
- F4SE and Address Library, for your version of the game.
- [Fusion Framework](https://github.com/Bryant-21/fusion-framework-fo4) 4.1.0 or later.
- Extended Dialogue Interface (XDI), with `XDI.esm` turned on. London's talks have more answers than the base game can show.
- BACUP's Fallout: London conversion.

Workshop Framework is optional but recommended, for London food in settlements.

## What it does

* London start - London's whole opening, then Fallout 4's main quest.
* Another start or an old save - You still get the opening items, and the Vagabonds wait at the train crash.
* Commonwealth quests don't fire while you're in London.
* London's factions keep their relations, and its companions react to what you do.
* London food counts in settlements with Workshop Framework.
* Fixes a couple of broken London workshop scenes.

There are no settings.

## Building from source

Needs Visual Studio with C++23 and [xmake](https://xmake.io). Clone with submodules, then:

```
xmake f -p windows -a x64 -m releasedbg -y
xmake build B21_LondonImmigration
```

The DLL and the translation tables are staged in `F4SE/Plugins`.

How AI tools were used: [AI_CONTRIBUTIONS.md](AI_CONTRIBUTIONS.md).

## License

Copyright (C) 2026 Bryant21

GPL-3.0, see [LICENSE](LICENSE).
