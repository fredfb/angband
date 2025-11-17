# Angband for Android

A native Android port of Angband with touch-optimized controls that minimize keyboard usage.

## Features

- **Virtual D-Pad**: 8-direction movement + center
- **Action Buttons**: Get, Drop, Look, Inventory
- **Top Bar**: Quick access to Map, Character, Magic, Menu
- **Direct Map Touch**: Tap anywhere on the game map to interact
- **Context Menus**: Long-press for extended actions
- **Adaptive Layouts**: Controls adjust based on game context

## Quick Start

### Building

```bash
cd src/android
./gradlew assembleDebug
```

### Installing

```bash
adb install build/outputs/apk/debug/angband-debug.apk
```

## Requirements

- Android 7.0 (API 24) or higher
- Android Studio 2021.1+
- Android NDK r23+
- CMake 3.22.1+

## Controls

### Movement
- Use virtual D-Pad (bottom-left)
- Or tap directly on the map

### Actions
- **Get (A)**: Pick up items
- **Drop (B)**: Drop items
- **Look (X)**: Examine
- **Inv (Y)**: Open inventory

### Special Actions
- **Rest**: Rest/Wait
- **Map**: Overview map
- **Magic**: Cast spells
- **Menu**: Game menu

### Gestures
- **Single Tap**: Basic interaction
- **Double Tap**: Examine details
- **Long Press**: Context menu
- **Swipe**: Scroll (in menus)

## Architecture

### Native Code (C)
- `main-android.c`: Android frontend, implements Term hooks
- `android/android-controls.c/h`: Virtual control system

### Java Code
- `AngbandActivity.java`: Main activity, lifecycle management
- `AngbandView.java`: Rendering and touch handling

### Event Flow
```
Touch → AngbandView → JNI → android_controls → Event Queue → Term_* → Game Engine
```

## File Structure

```
src/android/
├── android-controls.h/c      # Touch control system
├── main-android.c             # Android frontend
├── java/org/angband/          # Java components
│   ├── AngbandActivity.java
│   └── AngbandView.java
├── AndroidManifest.xml
├── build.gradle
└── res/                       # Resources
```

## Troubleshooting

### Check Logs
```bash
adb logcat | grep Angband
```

### Common Issues
- **Game won't start**: Check data files extraction
- **Controls unresponsive**: Verify screen dimensions in log
- **Crash on launch**: Check ABI compatibility (arm64-v8a)

## Documentation

For detailed documentation in Portuguese, see [README-ANDROID-PT.md](README-ANDROID-PT.md)

## License

Licensed under the same terms as Angband:
- GNU General Public License v2
- Angband License

## Contributing

1. Fork the repository
2. Create a feature branch
3. Commit your changes
4. Push to the branch
5. Create a Pull Request

## Credits

Based on the Angband NDS port by Nick McConnell and the terminal architecture by Ben Harrison.
