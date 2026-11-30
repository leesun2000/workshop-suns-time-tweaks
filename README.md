# Sun's Time Tweaks

Steam Workshop / Tesmio API 4 plugin for **Workers & Resources: Soviet Republic 1.2.0.9**.

Citizen workday, station wait, vehicle ride, and travel soft-cap. Optional Party HQ research mandates. Loads under **TesmioLoader** or **Republic Mod Loader** (one loader at a time).

## Layout

| Path | Role |
|------|------|
| `plugins/suntime.dll` + `suntime.ini` | Plugin |
| `plugins/suntime.rml.json` | RML metadata |
| `plugins/mandate_fragment.ini` | HQ research nodes (also embedded in the DLL) |
| `vfs/media_soviet/research/*.png` | Mandate icons |
| `workshopconfig.ini` / `previewimage.png` | Steam Workshop upload (English default) |
| `descriptions/*.txt` | Steam Workshop language tabs (english, russian, german, polish, schinese) |
| `screenshots/` | Extra Workshop gallery images (upload via Steam Add/edit images) |
| `plugins/suntime.cpp` + `suntime_i18n.inl` | Source (comment-stripped) |
| `LICENSE` | GPL-3.0 |

## Install

1. Subscribe via Workshop, or copy `plugins/` into your loader plugins folder.
2. Enable **suntime** in TesmioLoader or RML.
3. Launch through that loader, not plain Steam Play.
4. If HQ icons are missing, copy `vfs/` into the loader vfs (`tesmioloader\vfs` or `rml\vfs`).

Edit `suntime.ini` for hour targets, `always_on`, and `lore_friendly`.

## Conflicts

Do not run alongside Workshop Wait Time or other citizen-timer plugins (`workday12`, `waittimes`).

## Build

Needs a local TesmioLoader tree with `tesmio_plugin.h` / API headers on the include path. Compile `plugins/suntime.cpp` as a `/LD` DLL the same way other Tesmio plugins are built (`build.bat` in the loader repo).

## Steam Workshop

Item: https://steamcommunity.com/sharedfiles/filedetails/?id=3848369206  

Live edit/update folder (WRSR WIP):  
`C:\SteamLibrary\steamapps\common\SovietRepublic\media_soviet\workshop_wip\3848369206`  

Keep that folder in sync with this repo, then update the item from the in-game Workshop UI.

Steam language tabs: paste each `descriptions/<lang>.txt` into the matching Workshop description language (english / russian / german / polish / schinese). Gallery: upload `screenshots/*.png` via Add/edit images & videos.

## Credits / license

Pattern-scan patching that survives game updates adapted from [Wait Time](https://steamcommunity.com/sharedfiles/filedetails/?id=3835507564) by **jerry_awesome** (GPL-3.0). Do not run both plugins together.

GPL-3.0. Requires TesmioLoader by MaxLegend (GPL-3.0) or Republic Mod Loader with Tesmio compatibility.

Repo: https://github.com/leesun2000/workshop-suns-time-tweaks
