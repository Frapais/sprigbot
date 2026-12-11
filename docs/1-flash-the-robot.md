# 1 · Flash the robot

You install the Arduino IDE and two libraries on Windows, set your Wi-Fi name and password in one file, and upload the firmware over USB. It takes about 25 minutes.

**You need:** SprigBot with a charged 18650 cell, a USB-C cable that carries data (many carry only power), and a 2.4 GHz Wi-Fi network. The ESP32-C3 cannot join 5 GHz networks.

## Versions

Use exactly these versions. The micro-ROS library is compiled for one specific compiler, so newer is not better here.

| Component | Version | Note |
| --- | --- | --- |
| Arduino IDE | 2.3.11 | [arduino.cc/en/software](https://www.arduino.cc/en/software) |
| Board package | **esp32 by Espressif Systems 3.3.13** | Not 4.x: it uses a different compiler, and the firmware refuses to build on it |
| micro-ROS library | micro_ros_arduino 2.0.8-jazzy + ESP32-C3 build | In this repository: `firmware/libraries/` |
| Distance sensor library | VL53L0X by Pololu 1.3.1 | From the Library Manager |

## Steps

1. **Download this repository.** On the repository's GitHub page, click the green **Code** button, then **Download ZIP**. Right-click the zip, choose **Extract All** and extract it into `Documents`. You get a folder such as `Documents\sprigbot-main`.

2. **Install the Arduino IDE 2.3.11** (Windows, 64-bit installer). Accept the USB driver prompts.

3. **Add Espressif's board list.** Open **File > Preferences**. In **Additional boards manager URLs**, paste this line and click **OK**:

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. **Install the ESP32 board package 3.3.13.** Open **Tools > Board > Boards Manager** and search for `esp32`. On **esp32 by Espressif Systems** (not "Arduino ESP32 Boards"), choose **3.3.13** in the version list and click **Install**. When the IDE later offers to update it, decline.

5. **Add the micro-ROS library.** Open **Sketch > Include Library > Add .ZIP Library...** and choose `firmware\libraries\micro_ros_arduino-2.0.8-jazzy-esp32c3.zip` from the repository folder.
   If you installed the official micro_ros_arduino before, first delete the folder `Documents\Arduino\libraries\micro_ros_arduino`.

6. **Install the distance sensor library.** Open **Tools > Manage Libraries**, search for `VL53L0X` and install **VL53L0X by Pololu**, version 1.3.1. Several libraries share that name; take Pololu's.

7. **Plug in the robot and set the board options** in the **Tools** menu:

   | Tools menu item | Choose |
   | --- | --- |
   | Board | esp32 > **ESP32C3 Dev Module** |
   | Port | The COM port that appeared when you plugged the robot in |
   | USB CDC On Boot | **Enabled** |
   | Partition Scheme | **Huge APP (3MB No OTA/1MB SPIFFS)** |
   | Everything else | Leave the default |

   USB CDC On Boot must be Enabled because GPIO 20 and 21 drive the line-sensor multiplexer, so the Serial Monitor has to use the USB port.

8. **Open the sketch.** Choose **File > Open** and pick `firmware\SprigBot_microROS\SprigBot_microROS.ino`. Four tabs open: the sketch, `config.h`, `sprig_link.cpp` and `sprig_link.h`.

9. **Edit `config.h`.** It is the only file you normally change.

   | Setting | Set it to |
   | --- | --- |
   | `WIFI_SSID`, `WIFI_PASSWORD` | Your 2.4 GHz Wi-Fi |
   | `PIN_MUX_SIG` | `0` or `1`: the GPIO wired to the line-sensor multiplexer output |
   | `MIN_PWM` | The PWM value (0–255) where your wheels start to turn. Default 50 |
   | `INVERT_LEFT`, `INVERT_RIGHT` | `1` for a wheel that turns backwards when the robot should go forward |
   | `MAX_WHEEL_SPEED_MPS` | Wheel speed at full power. Default 0.070 m/s; [guide 5](5-experiment.md#calibrate-the-speed) shows how to measure yours |
   | `WHEEL_BASE_M` | Distance between the wheel centres. Default 0.080 m |
   | `ROBOT_NAME` | Leave as `sprigbot` unless you run several robots |
   | `WIFI_LOW_TX_POWER` | `1` only if the robot struggles to join Wi-Fi |

   Don't commit your own Wi-Fi password if you contribute changes back to this repository.

10. **Put the robot on a stand** with its wheels off the table, then click **Upload** (the right-arrow button). The first build takes a few minutes because the micro-ROS library is large.
    If the upload can't connect: hold **BOOT**, press and release **RESET**, release **BOOT**, and click Upload again. Press RESET once more after the upload.

11. **Watch it start.** Open **Tools > Serial Monitor**, set **115200** baud, and press RESET on the board. You should see:

    ```text
    === SprigBot micro-ROS (sprigbot) ===
    VL53L0X  : OK
    MAX17048 : OK
    [wifi] joining "YourWiFiName"...
    [wifi] connected to "YourWiFiName" - robot address 192.168.1.57
    [status] waiting for PC link | cmd_vel received: 0 | range: 412 mm | battery: 76 %
    ```

    **Write down the robot address.** You need it in [guide 3](3-connect-and-drive.md). The robot now waits for the PC, with its motors held stopped. A status line repeats every 5 seconds.

## If the build stops with a message

The firmware checks its build settings and tells you what to fix.

| Message starts with | Fix |
| --- | --- |
| `Select Tools > Board > esp32 > ESP32C3 Dev Module` | Wrong board selected (step 7) |
| `Install 'esp32 by Espressif Systems' version 3.3.13` | Another board package version is installed. Choose 3.3.13 in the Boards Manager (step 4) |
| `Set Tools > USB CDC On Boot > Enabled` | USB CDC On Boot is Disabled (step 7) |
| `micro_ros_arduino.h: No such file or directory` | The micro-ROS zip isn't installed (step 5) |
| `VL53L0X.h: No such file or directory` | Install VL53L0X by Pololu (step 6) |
| `text section exceeds available space` | Partition Scheme isn't Huge APP (step 7) |

More fixes: [Troubleshooting](troubleshooting.md#flashing).

**Next:** [2 · Set up ROS 2 and the micro-ROS Agent](2-set-up-ros2.md)
