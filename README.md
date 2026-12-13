# ESP32-Valentine

Two kittens meet in a flower garden. They close their eyes, share a little heart and drift apart while a bigger heart beats overhead. The eight-second animation starts automatically.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="Two kittens sharing a heart on a simulated M5StickC Plus"></p>

[Watch the animation without the bezel](docs/images/valentine.gif)

## Controls

| Action | ESP32 | Windows |
|---|---|---|
| Send a shower of hearts | Tap A | Z |
| Change the palette | Tap B | X |
| Pause or resume | Hold A | Space |
| Move the floating heart | Tilt the device | Arrow keys |

![Three colour palettes](docs/images/themes.png)

## Hardware

Install the M5Stack board package, [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX). The build targets m5stack:esp32 2.0.8 with both libraries at 0.3.1. Open [Valentine.ino](Valentine/Valentine.ino) in Arduino IDE, choose M5StickC Plus or Core2, select the serial port and upload.

The M5StickC Plus uses its native 240 × 135 display. Core2 centres a 320 × 180 image. [Config.h](Valentine/Config.h) sets brightness, tilt sensitivity and the minimum frame interval. Monitor frame timing at 115200 baud.

## Animation

[Scene.cpp](Valentine/Scene.cpp) draws each frame in RGB565. A smooth interpolation controls the kittens’ movement and their paws. Their tails follow quadratic curves. The simulation advances in 25 ms steps. The sketch transfers the image in alternating DMA strips.

![A shared heart](docs/images/action.png)

## Desktop simulator

Build with CMake 3.16 or later and a C++17 compiler.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Open Valentine.exe in build/tools/simulator or its Release subdirectory. Press Escape to close. See [simulator notes](tools/simulator/README.md) to regenerate the previews.

## License

[Apache License 2.0](LICENSE). Original artwork drawn in C++. The sketch and simulator build on ESP32-Christmas and ESP32-DrStrangePortal by Luis Llamas.
