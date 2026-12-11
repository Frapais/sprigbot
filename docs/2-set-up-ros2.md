# 2 · Set up ROS 2 and the micro-ROS Agent

You install Ubuntu 24.04 inside Windows (WSL 2), ROS 2 Jazzy, and the micro-ROS Agent that connects the robot to ROS 2. Then you copy this repository into Ubuntu and build the robot model package.

This takes about 15 minutes of your time, plus about 45 minutes of downloading and compiling. Every command goes into an Ubuntu window: right-click pastes, and you press Enter after each line.

| Component | Version |
| --- | --- |
| Windows | Windows 11, fully updated |
| Linux | Ubuntu 24.04 LTS in WSL 2, installed as `Ubuntu-24.04` |
| ROS 2 | Jazzy Jalisco (long-term support until May 2029), Desktop install |
| micro-ROS Agent | micro-ROS-Agent, `jazzy` branch, built with micro_ros_setup (`jazzy` branch) |

> **Already have Ubuntu 24.04 and ROS 2 Jazzy?** Check with `source /opt/ros/jazzy/setup.bash && echo $ROS_DISTRO`. If it prints `jazzy`, skip to [step C](#c-install-the-extra-packages).

## A. Install Ubuntu 24.04 in WSL

1. Right-click the Start button, choose **Terminal (Admin)** and click **Yes**.
2. Paste these two lines, one at a time:

   ```powershell
   wsl --update
   wsl --install -d Ubuntu-24.04
   ```

   Type the name exactly as `Ubuntu-24.04`: plain "Ubuntu" may give you a newer release, and ROS 2 Jazzy needs 24.04. If Windows asks you to restart, do so; Ubuntu then finishes installing by itself. If the download sticks at 0.0 %, use `wsl --install --web-download -d Ubuntu-24.04` instead.
3. Ubuntu asks for a username (short and lowercase, for example `kostas`) and a password twice. The password doesn't show while you type.
4. Check: in a normal Terminal window, `wsl -l -v` should list `Ubuntu-24.04` with `2` in the VERSION column.

To open Ubuntu later, press Start and type `Ubuntu`. In Windows Terminal you can open more Ubuntu tabs from the down arrow next to the tab.

## B. Install ROS 2 Jazzy

These are the steps of the [official ROS 2 Jazzy install guide](https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debs.html). The large download (2–3 GB) takes 10–30 minutes.

```bash
sudo apt update && sudo apt install -y locales curl git software-properties-common
sudo locale-gen en_US en_US.UTF-8
sudo update-locale LC_ALL=en_US.UTF-8 LANG=en_US.UTF-8
export LANG=en_US.UTF-8
sudo add-apt-repository -y universe
export ROS_APT_SOURCE_VERSION=$(curl -s https://api.github.com/repos/ros-infrastructure/ros-apt-source/releases/latest | grep -F "tag_name" | awk -F\" '{print $4}')
curl -L -o /tmp/ros2-apt-source.deb "https://github.com/ros-infrastructure/ros-apt-source/releases/download/${ROS_APT_SOURCE_VERSION}/ros2-apt-source_${ROS_APT_SOURCE_VERSION}.noble_all.deb"
sudo apt install -y /tmp/ros2-apt-source.deb
sudo apt update && sudo apt upgrade -y
sudo apt install -y ros-jazzy-desktop ros-dev-tools
```

Check:

```bash
source /opt/ros/jazzy/setup.bash
echo $ROS_DISTRO
```

This should print `jazzy`.

## C. Install the extra packages

Keyboard driving, the rqt steering plugin, and what the robot model needs:

```bash
sudo apt update
sudo apt install -y git python3-rosdep ros-dev-tools \
  ros-jazzy-teleop-twist-keyboard ros-jazzy-rqt-robot-steering \
  ros-jazzy-xacro ros-jazzy-robot-state-publisher \
  ros-jazzy-joint-state-publisher ros-jazzy-joint-state-publisher-gui
```

## D. Build the micro-ROS Agent

This takes 10–15 minutes. Stay in the same window and paste one line at a time:

```bash
source /opt/ros/jazzy/setup.bash
mkdir -p ~/microros_ws/src
cd ~/microros_ws
git clone -b jazzy https://github.com/micro-ROS/micro_ros_setup.git src/micro_ros_setup
sudo rosdep init
rosdep update
rosdep install --from-paths src --ignore-src -y
colcon build
source install/local_setup.bash
ros2 run micro_ros_setup create_agent_ws.sh
ros2 run micro_ros_setup build_agent.sh
source install/local_setup.bash
```

If `sudo rosdep init` says the file "already exists", that's fine; carry on with the next line.

Check: `ros2 run micro_ros_agent micro_ros_agent --help` prints a usage message.

## E. Load ROS 2 in every new Ubuntu window

```bash
echo 'source /opt/ros/jazzy/setup.bash' >> ~/.bashrc
echo 'source ~/microros_ws/install/local_setup.bash' >> ~/.bashrc
```

## F. Copy this repository into Ubuntu

The PC link program and the robot model run inside Ubuntu, so they need a copy of the repository there.

1. In File Explorer, open the repository folder you extracted in [guide 1](1-flash-the-robot.md) (for example `Documents\sprigbot-main`). Click the address bar and copy the path.
2. In Ubuntu, paste that path between the single quotes on the first line:

   ```bash
   REPO="$(wslpath 'C:\Users\YOURNAME\Documents\sprigbot-main')"
   cp -r "$REPO" ~/sprigbot
   ls ~/sprigbot
   ```

   The last line should list `docs  firmware  hardware  pc  ros2` and a few files.

Prefer git? `git clone <this repository's URL> ~/sprigbot` gives you the same folder, and `git pull` updates it later.

## G. Build the robot model package

```bash
mkdir -p ~/ros2_ws/src
ln -s ~/sprigbot/ros2/sprigbot_description ~/ros2_ws/src/sprigbot_description
cd ~/ros2_ws
colcon build --symlink-install
echo 'source ~/ros2_ws/install/setup.bash' >> ~/.bashrc
source ~/ros2_ws/install/setup.bash
```

Check: `ros2 pkg prefix sprigbot_description` prints a path ending in `install/sprigbot_description`.

## What was installed, and how to remove it

Everything lives inside the `Ubuntu-24.04` WSL distribution: ROS 2 under `/opt/ros/jazzy`, the Agent in `~/microros_ws`, the repository in `~/sprigbot` and the model in `~/ros2_ws`. No Windows firewall rule, port forward or network setting was changed.

To remove it all, copy out anything you want to keep and run `wsl --unregister Ubuntu-24.04` in Terminal. That permanently deletes this Ubuntu and everything in it.

**Next:** [3 · Connect and drive](3-connect-and-drive.md)
