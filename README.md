# DIGIWAKE

## diagrams

[Neuroboard](https://drive.google.com/file/d/1-GPc0sYFq61fUyKic6d2S7vYs7fiSE3C/view?usp=sharing)
[ESP32-S3](https://drive.google.com/file/d/1PR9oM326J-DfL2IO9oX6q3qGduDlm4rr/view?usp=sharing)

## FS1 - DS1302

<!-- TODO: change clk to GPIO1 -->

![Schematic](docs/fs1.png)
<!-- ![Schematic](docs/fs1b.png) -->

## FS2 - LED Matrices

<!-- TODO: change clk to GPIO2 -->

![Schematic](docs/fs2.png)
<!-- ![Schematic](docs/fs2b.png) -->

## FS3 - settings

required:
- [x] time +/-
- [x] set / ok
- [x] am/pm
- [x] alarm on / off
- [x] alarm time
- [x] set alarm sound (2 minimum)
- [x] set snooze timer

-> Buttons required:
* menu / back (if already in menu or setting a value)
* confirm (menu item, value)
* \+ and - (cycle through alarm, menu, sound; set time, snooze timer, am/pm)

### Menu
```
menu/
├─ time settings/
│  ├─ set 12h/24h format
│  ├─ set time
├─ alarm settings/
│  ├─ alarm on/off
│  ├─ set alarm time
│  ├─ set alarm sound
│  ├─ set snooze timer
```

![Schematic](docs/fs3.png)
<!-- ![Schematic](docs/fs3b.png) -->


## FS4 - Generating an audio signal

![Schematic](docs/fs4.png)
<!-- ![Schematic](docs/fs4b.png) -->

## FS5 - Display a menu

![Schematic](docs/fs5.png)
<!-- ![Schematic](docs/fs5b.png) -->

## FS6 - Detect alarm stop

![Schematic](docs/fs6.png)
<!-- ![Schematic](docs/fs6b.png) -->

## full schematic

### Neuroboard

![Schematic](docs/digiwake.png)

### ESP32-S3

![Schematic](docs/digiwake_esp32s3.png)

## Main display design

![Display](docs/display.png)
![Digits](docs/digits.png)