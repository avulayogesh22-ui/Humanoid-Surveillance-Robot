# Humanoid Surveillance Robot

**ESP camera · Telegram alerts · Servo control**

A camera watches for a person and sends an alert with a photo through Telegram. Two separate Arduino sketches handle servo movement.

![Humanoid robot concept](docs/concept.webp)

*Concept illustration. The source files below document the implementation.*

## Explore the system

| Module | Responsibility |
| --- | --- |
| [Camera and alerts](telegramintegrationwithalerts.ino) | Capture images, request person detection and send Telegram updates over Wi-Fi |
| [Head and left side](HEAD_LEFT.ino) | Control servo positions with the Arduino Servo library |
| [Right side](RIGHT.ino) | Drive the right-side servo sequence |

## Before running

Open each sketch separately in the Arduino IDE. Match the camera pin map, board settings and servo wiring to your hardware. Keep Wi-Fi and service credentials in local configuration. Only use the camera where you have permission.

## Test the motion watchdog

[This standalone C example](examples/humanoid.c) limits commands to ±100 and stops movement if the last command is 250 ms old. It illustrates a possible safety improvement and runs separately from the Arduino sketches.

```sh
gcc -std=c11 -DTEST examples/humanoid.c -o watchdog
./watchdog
```

[View the portfolio case study](https://avula-yogesh.dearpause16.chatgpt.site/projects/humanoid) · Avula Yogesh
