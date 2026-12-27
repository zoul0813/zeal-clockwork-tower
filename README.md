# Clockwork Tower

The town clock has stopped. A small wind-up robot climbs the tower, finds the missing gears and starts it again.

We build this platformer for the [Zeal 8-bit Computer](https://zeal8bit.com/) in C, with the [Zeal Game Dev Kit](https://github.com/zoul0813/zeal-game-dev-kit), one episode at a time.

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

You need [ZDE](https://github.com/zoul0813/zeal-dev-environment) with ZGDK installed.

```sh
zde cmake
```

This fills `bin/` with the game and the files it loads. Keep them together. On the Zeal, run `./clockwork.bin`. Press `'` (Select) to quit.
