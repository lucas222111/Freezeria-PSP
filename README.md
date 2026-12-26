# Freezeria for PSP - Alpha 9.5

An unofficial homebrew port of Papa's Freezeria for the PSP, including the original 32 MB PSP-1000.

**[Build the game in your browser](https://lucas222111.github.io/Freezeria-PSP/)**

## Changes

- **Alpha 9.5** Cups sit in the recessed holders in both layouts. Hover over a free mixer to raise its whisk. Occupied mixers stay down, as in Flash.

- **Alpha 9.4** Press Select while pouring to finish with the toppings already on the sundae. The bins open and close using the original Flash frames.
- **Alpha 9.3** Use the stick to move a cup from the waiting belt to a mixer, between mixers or onto the green belt. Release to drop it.
- **Alpha 9.2** Move the stick to drag a ticket onto the green holder, then release. X places the ticket automatically.
- **Alpha 9.1** Hold Square and move the stick left or right to pick a ticket, then down to pull it closer. Release to hang it. The D-pad also works.

## What you need

Use your own copy of the original Flash game. The file name is papasfreezeria_v2.swf, Google is your friend. Export all resources with JPEXS Free Flash Decompiler at 100% scale. Keep the original filenames and directory structure. The builder expects PNG frames for sprites and buttons, SVG shapes, TTF fonts, MP3 sounds and ActionScript source.

Choose the parent folder or a ZIP containing these eight folders.

```text
buttons/    fonts/    images/    scripts/
shapes/     sounds/   sprites/   texts/
```

Keep `scripts/_assets/assets.swf` inside the export. Extra folders are fine. A raw SWF alone won't work. Different Flash revisions or export settings can produce incompatible symbol IDs or animation tables.

Use a recent desktop browser and leave the tab open until the ZIP is ready. Your files are processed locally. No compiler, PSP SDK, additional screenshot or account is required.

## Install

Unzip the download and copy its PSP folder to the root of your Memory Stick.

```text
PSP/GAME/Freezeria/
  EBOOT.PBP
  shop.dat
  intro.dat
```

Replace all three files together when updating. Keep existing .sav and .bak files. On a homebrew-enabled PSP, open **Game > Memory Stick**. In PPSSPP, open the extracted EBOOT with both data files beside it.

## Controls

- X selects, pours and serves. Circle goes back or boosts an upgraded blender.
- L and R switch stations. Square switches tickets. Start pauses.
- Use the D-pad to choose ingredients. Hold X and sweep left and right at the topping station.
- Press Triangle at the title screen for the alternate handheld layout. Both layouts use the Flash export.

## How it works

The site runs the Python asset packer in a Web Worker using Pyodide, NumPy and Pillow. It uses resvg for vector shapes and mpg123-decoder for audio. The worker reads the exported scripts as text, builds the textures, sound samples, animation tables and game data, then fills an asset-free PSP program template and creates the PBP and ZIP. The C runtime is precompiled. The game icon, media and data tables come from your local export.

The port adapts Flash controls and animation to a 480 by 272 screen and 30 Hz simulation. Some effects, timing and scoring differ from Flash. Test builds have been checked in PPSSPP's PSP-1000 mode.

## Development

To serve the website locally, install Node.js and Python 3, then run these commands at the repository root.

```sh
npm ci --ignore-scripts
python3 tools/site.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory dist
```

Open http://127.0.0.1:8000/. The staging script copies an explicit file list and verifies the two Pyodide wheels against the pinned distribution. GitHub Pages publishes only the resulting site. No Flash export is needed to deploy.

To rebuild the empty template after editing the C runtime, install a PSPDEV toolchain, set `PSPDEV` to its root, install NumPy and run `python3 tools/build.py`. This writes `web/engine.zip` with a blank data section and PSP metadata. The build checks every table offset against `web/layout.json`. That file describes the supported export layout. Keep all game exports and playable builds out of commits.

Papa's Freezeria belongs to Flipline Studios. This is an independent fan project.
