# DIGIWAKE

## diagrams

[Neuroboard](https://drive.google.com/file/d/1-GPc0sYFq61fUyKic6d2S7vYs7fiSE3C/view?usp=sharing)
[ESP32-S3](https://drive.google.com/file/d/1PR9oM326J-DfL2IO9oX6q3qGduDlm4rr/view?usp=sharing)

## FS1 - DS1302

[Assembly](https://drive.google.com/file/d/1voet-kAZunt6N1tK_R9MgCMQE3W1XNB7/view?usp=sharing)

## FS2 - LED Matrices

[Assembly](https://drive.google.com/file/d/14Auos1Mu9xcX12qs4B4uwYqz5Ap6sRDC/view?usp=sharing)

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

[Assembly](https://drive.google.com/file/d/1zi6nI4z0cyyDoEQ3sF7XZXUOfjSTQjhc/view?usp=sharing)


## FS4 - Generating an audio signal

[Assembly](https://drive.google.com/file/d/1QJJtH3CrfIdMJ2S_9I3QHzrtJ4j_gFbE/view?usp=sharing)

## FS5 - Display a menu

[Assembly](https://drive.google.com/file/d/17KXN20WPzP5myJb1YjryWOhIgDpKnAoN/view?usp=sharing)

## FS6 - Detect alarm stop

[Assembly](https://drive.google.com/file/d/1zEwEQPL_oZcpKv1-vZs2qmZso0tvlyG2/view?usp=sharing)

## full schematic

![Schematic](docs/digiwake.png)