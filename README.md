# Clockwork Tower

The town clock has stopped. A small wind-up robot climbs the tower, finds the missing gears and starts it again.

We build this platformer for the [Zeal 8-bit Computer](https://zeal8bit.com/) in C, with the [Zeal Game Dev Kit](https://github.com/zoul0813/zeal-game-dev-kit), one episode at a time.

![Title screen](screenshots/title.png) ![Floor 1, The Workshop](screenshots/floor1.png)

## Watch

Start with episode 1, [Meet Clockwork Tower](https://www.youtube.com/watch?v=ANvcJHpbozM), a tour of the finished game.

## Play

Download [clockwork-tower.zip](https://github.com/zoul0813/zeal-clockwork-tower/releases/latest/download/clockwork-tower.zip) and copy `clockwork.bin` and `clockwork.zar` into the same folder on your Zeal. You need the Video Board and Zeal 8-bit OS. Go to that folder and run:

```sh
./clockwork.bin
```

Find six gears on each floor to open its door, and don't let the spring run down. Your best time is saved in `clockwork.sav`, in the same folder.

### Controls

| Action | Keyboard | SNES pad |
|---|---|---|
| Start, pause | Enter | Start |
| Walk | Left / Right | D-pad |
| Climb a ladder | Up / Down | D-pad |
| Jump (hold to go higher) | Space or Z | B |
| Quit | `'` or Right Shift | Select |

Quit takes you to the title screen. Quit there to return to Zeal OS.

## Code along

Every episode has a starting point and a finished version. To begin episode 2:

```sh
git switch -c my-ep02 ep-02-start
```

Commit your own work as you go. If you get stuck, compare it with ours:

```sh
git diff ep-02-finish
```

Each start holds everything from the episode before, plus any new files you need.

## Build

You need [ZDE](https://github.com/zoul0813/zeal-dev-environment) with ZGDK and Zeal Archiver installed:

```sh
zde deps install zgdk
zde deps install zar
```

Then build:

```sh
zde cmake
```

This makes `bin/clockwork.bin`, the game, and `bin/clockwork.zar`, everything it loads. Keep the two together.

## License

[Apache License 2.0](LICENSE)
