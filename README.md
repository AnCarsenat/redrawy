# Redrawy
An infinite whiteboard for handwritten notes and math, with better pen and zoom support.

Redrawy is a fork of [Drawy](https://invent.kde.org/graphics/drawy) by Prayag Jain, Laurent Montel and the other Drawy authors. It is not made or supported by KDE. Please report its bugs [here](../../issues), not to KDE.

<img src="./assets/screenshot.png" style="width: 100%" alt="Drawy, which Redrawy is based on" />

### Changes from Drawy
* **Zoom like in Krita:** hold Ctrl+Space and drag up or down
* **Rotate the canvas:** hold Shift+Space and drag, or use Ctrl+[ and Ctrl+]. Ctrl+' resets it.
* **Smooth zoom** with touchpads and high resolution wheels
* **Smoother small handwriting:** pen positions are not rounded to whole pixels
* **Erase with the pen button:** set the secondary pen button to "Erase While Held" in the input settings
* **Recent colors:** the last five custom colors stay in the property bar
* No telemetry

`.drawy` files work in both apps.

### Install on Arch Linux
```
git clone https://github.com/AnCarsenat/redrawy
cd redrawy/packaging/arch
makepkg -si
```
The package replaces `drawy`, because both install the same libraries.

### Build from source
```
git clone https://github.com/AnCarsenat/redrawy && cd redrawy
cmake --preset release
cmake --build build-release
./build-release/bin/redrawy
```

### Contributing
Contributions are welcome. Please read the [contributing guide](CONTRIBUTING.md) before opening pull requests.

#### AI Contributions
AI-assisted contributions are welcome in this fork. Say that you used AI, and test what you submit. See the [contributing guide](CONTRIBUTING.md#ai-contributions).

### License
This project uses the GNU General Public License V3.
