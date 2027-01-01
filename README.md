# Decoy: Horde Protocol

A first-person zombie survival game for macOS, made with Unreal Engine 5.9 and C++.
Three rounds: the street, the freight yard and the quarantine camp. It runs offline.

## Get the project

The large files use Git LFS, so install that first. Without it the maps and models arrive as small text files.

```bash
brew install git-lfs
git lfs install
git clone https://github.com/Monish-2704-Raja/DecoyHorde.git
```

## Open it

You need Unreal Engine 5.9 and Xcode.

1. Open `DecoyHorde.uproject`. Answer **Yes** if Unreal asks to rebuild the missing module.
2. Open the map `Content/Decoy/Maps/L_Street` and press Play.

The other maps are `L_Depot` (round 2) and `L_Camp` (round 3).

## Controls

| Key | Action |
|---|---|
| W A S D, mouse | Move and look |
| Left mouse button | Shoot |
| R | Reload |
| Shift | Sprint (loud) |
| C | Crouch (quiet) |
| E | Use a car alarm or a generator |
| 1 2 3 4, mouse wheel | Pistol, shotgun, rifle, machine gun |
| H | Show hearing and smell ranges |

## Where things are

- `Source/DecoyHorde/Decoy`: the game code
- `Content/Decoy`: maps, models, materials, sounds and Blueprints
- `Tools/AssetBuild`: the scripts that made the assets
- `ASSETS.md`: every asset with its source and licence

Some content comes from Epic Games under the Unreal Engine EULA. Keep this repository private.
