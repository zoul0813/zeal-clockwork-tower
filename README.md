# Clockwork Tower

The town clock has stopped. A small wind-up robot climbs the tower, finds the missing gears and starts it again.

A platformer for the [Zeal 8-bit Computer](https://zeal8bit.com/), written in C with [ZGDK](https://github.com/zoul0813/zeal-game-dev-kit).

> This is the `prototype` branch: the finished design, built quickly to prove that the game works. The tutorial version starts from an empty `main`.

## Play

| Key | Pad | |
| --- | --- | --- |
| Left, Right | D-pad | Run |
| Up, Down | D-pad | Climb |
| Space or Z | B | Jump (hold it to go higher) |
| Enter | Start | Start, pause |
| ' | Select | Give up, quit |

- The spring at the top left is your health and your clock. It runs down all the time, and getting hurt costs extra.
- Gears wind it a little, keys wind it a lot.
- Find six gears to start the machinery and open the door. There are three floors.
- Land on a beetle to break it.

## Build

You need the Zeal 8-bit OS sources, the Video Board SDK, [ZGDK](https://github.com/zoul0813/zeal-game-dev-kit) and [Zeal Archiver](https://github.com/zoul0813/zeal-archiver). The prototype was built inside the [ZDE](https://github.com/zoul0813/zeal-dev-environment) container image with `ZOS_PATH`, `ZVB_SDK_PATH`, `ZGDK_PATH` and `ZAR_PATH` pointing at those checkouts:

```sh
cmake -S . -B build
cmake --build build
```

Copy both files from `bin/` to the same folder on the Zeal, then run `./clockwork.bin`:

- `clockwork.bin`: the program
- `clockwork.zar`: every picture, map and song

The best time is saved next to them in `clockwork.sav`.

## Assets

`assets/` holds the sources: GIF pictures, Tiled maps (`.tmx`) and Zeal Music Tracker songs (`.zmt`). The build converts them with `gif2zeal` and `tiled2zeal` and packs them with `zar.py`.

Prototype only: `tools/make_*.py` generated these assets, and `tools/playtest/` plays the real build in `zeal-headless`.
