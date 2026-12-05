# Sun's Time Tweaks

Steam Workshop / Tesmio API 4 plugin for **Workers & Resources: Soviet Republic 1.2.0.9**.

Citizen workday, station wait, vehicle ride, and travel soft-cap. Optional Party HQ research mandates. Loads under **TesmioLoader**, **Republic Mod Loader (RML)**, or **Glorious Republic Mod Loader (GRML)** — **one loader at a time**.

## Layout

| Path | Role |
|------|------|
| `plugins/suntime.dll` + `suntime.ini` | Plugin |
| `plugins/suntime.rml.json` | RML / GRML metadata |
| `plugins/suntime.ui.yaml` | GRML launcher + F9 settings schema |
| `plugins/mandate_fragment.ini` | HQ research nodes (also embedded in the DLL) |
| `vfs/media_soviet/research/*.png` | Mandate icons |
| `workshopconfig.ini` / `previewimage.png` | Steam Workshop upload (English default) |
| `descriptions/*.txt` | Steam Workshop language tabs |
| `screenshots/` | Extra Workshop gallery images |
| `plugins/suntime.cpp` + `suntime_i18n.inl` | Source (comment-stripped) |
| `LICENSE` | GPL-3.0 |

## Install

1. Subscribe via Workshop, or copy `plugins/` into your loader plugins folder.
2. Enable **suntime** in TesmioLoader, RML, or GRML (not more than one loader; not Workshop+WIP together).
3. Launch through that loader, not plain Steam Play.
4. If HQ icons are missing under Tesmio/RML, ensure mandate PNGs are available to the overlay (`vfs/` → loader vfs, or let the plugin copy into its VFS on Start). GRML uses a private `suntime_vfs` beside the DLL (**1.6.0+**).

Edit `suntime.ini` (or GRML F9 / launcher UI) for hour targets, `always_on`, and `lore_friendly`. Changes apply on next Start.

## Conflicts

Do not run alongside Workshop Wait Time or other citizen-timer plugins (`workday12`, `waittimes`).

## Build

Needs a local TesmioLoader tree with `tesmio_plugin.h` / API headers on the include path. Compile `plugins/suntime.cpp` as a `/LD` DLL with **`/utf-8`** (or `/source-charset:utf-8`) — without it, non-English mandate `L"..."` strings mojibake on Western code-page hosts.

## Steam Workshop

Item: https://steamcommunity.com/sharedfiles/filedetails/?id=3848369206  

Live edit/update folder (WRSR WIP):  
`C:\SteamLibrary\steamapps\common\SovietRepublic\media_soviet\workshop_wip\3848369206`  

## Credits / license

Pattern-scan patching that survives game updates adapted from [Wait Time](https://steamcommunity.com/sharedfiles/filedetails/?id=3835507564) by **jerry_awesome** (GPL-3.0). Do not run both plugins together.

GPL-3.0. Requires TesmioLoader by MaxLegend (GPL-3.0), or RML/GRML with Tesmio compatibility.

Repo: https://github.com/leesun2000/workshop-suns-time-tweaks
