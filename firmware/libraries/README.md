# micro-ROS Arduino library with an ESP32-C3 build

`micro_ros_arduino-2.0.8-jazzy-esp32c3.zip` is the official [micro_ros_arduino](https://github.com/micro-ROS/micro_ros_arduino) **v2.0.8-jazzy** release with one addition: `src/esp32c3/libmicroros.a`. The official release ships pre-compiled libraries for a fixed list of boards, and the ESP32-C3 isn't on it.

Install it in the Arduino IDE with **Sketch > Include Library > Add .ZIP Library...** ([guide 1, step 5](../../docs/1-flash-the-robot.md#steps)).

## How the ESP32-C3 library was built

| Item | Value |
| --- | --- |
| Sources | The exact commits listed in the official release's `built_packages`, plus `tf2_msgs` from ros2/geometry2 (jazzy branch), as in the official build script |
| Configuration | The official `extras/library_generation/colcon.meta`, unchanged: 1 node, 10 publishers, 5 subscriptions, 1 service, 1 client |
| Compiler | riscv32-esp-elf GCC 14.4.0 (esp-14.4.0_20261030), the compiler of Arduino-ESP32 core 3.3.13 |
| Flags | `-march=rv32imc_zicsr_zifencei -mabi=ilp32 -Os -ffunction-sections -fdata-sections`, the Arduino core's own flags for the C3 |
| Toolchain file | `extras/library_generation/esp32c3_toolchain.cmake`, inside the zip |

Every header in the library is byte-identical to the official release, and the library's unresolved symbols match the official ESP32 build. Full notes are in `ESP32C3_BUILD_NOTES.md` inside the zip.

To keep the download small, the pre-compiled libraries for boards other than the ESP32 and ESP32-C3 were removed. Use the official release for those boards.

## Compatibility

Use it with Arduino-ESP32 core 3.3.x (tested with 3.3.13) and the board "ESP32C3 Dev Module". It won't work with core 4.x, which uses a different compiler.

## License

micro_ros_arduino is Apache-2.0 licensed. Its `LICENSE` and `3rd-party-licenses.txt` are inside the zip.
