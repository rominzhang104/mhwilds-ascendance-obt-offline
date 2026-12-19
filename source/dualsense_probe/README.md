# DualSense motion diagnostics

This optional Windows x64 diagnostic reads angular velocity (rad/s), acceleration
(m/s²) and L2 from the first accessible PS5 controller. It measures SDL events
independently of the game. A pass verifies device input only.

Use the VS 2022 environment described in ../BUILDING.md. Extract the
[SDL3 VC development archive](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22)
outside the repository. From this directory in cmd.exe run

```bat
set "SDL3_DIR=C:\SDK\SDL3-3.4.22"
build.cmd
out\DualSenseProbe.exe
```

The build runs a synthetic self-test. For a hardware check, keep the controller
still for two seconds to estimate bias, then hold L2 and rotate it for the
remaining 13 seconds. A held-motion pass requires L2 above 50% and angular
speed of at least 0.2 rad/s in the same sample. Exit code 6 means this gesture
was not observed. Use --quick for a three-second stream check without the gesture.
