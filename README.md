Brings the window resizing keyboard shortcuts from Windows 7 to MacOS. Similar to [SizeUp](https://www.irradiatedsoftware.com/sizeup/), but with fewer shortcuts. The exact keys used in Windows are already taken, so here's the keyboard shortcuts I used and their Windows equivalents:

Action|Mac|Windows 7
------|----|---------
Fit window to left half of screen|Command+Option+Left|Windows+Left
Fit window to right half of screen|Command+Option+Right|Windows+Right
Fit window to whole screen|Command+Option+Up|Windows+Up

### Install
First, download the program and launchd config file. The config file allows it to start on system boot.
```
curl -L -o /Applications/Utilities/ResizeShortcuts https://github.com/theandrewdavis/osx-resize-shortcuts/releases/download/0.4/ResizeShortcuts
mkdir -p ~/Library/LaunchAgents
curl -L -o ~/Library/LaunchAgents/ResizeShortcuts.plist https://github.com/theandrewdavis/osx-resize-shortcuts/releases/download/0.4/ResizeShortcuts.plist
chmod ug+x /Applications/Utilities/ResizeShortcuts
```

Then, give the program Accessibility and Input Monitoring permissions. It needs these to capture the keyboard input and resize the windows of other programs.
```
System Settings > Privacy & Security > Accessibility
System Settings > Privacy & Security > Input Monitoring
```

Finally, start the program:
```
launchctl load ~/Library/LaunchAgents/ResizeShortcuts.plist
````

### Uninstall
This will un-schedule the program in `launchd` and delete the program files.
````
launchctl unload ~/Library/LaunchAgents/ResizeShortcuts.plist
rm -f /Applications/Utilities/ResizeShortcuts ~/Library/LaunchAgents/ResizeShortcuts.plist
````

### Build
```
xcrun clang main.c -o ResizeShortcuts -framework AppKit
```

### References
I wrote this with the help of the several excellent code samples and references below:
* [Tapping keyboard events](http://stackoverflow.com/questions/1776567/osx-quartz-event-taps-event-types-and-how-to-edit-events)
* [Resizing windows and the Accessibility API](http://stackoverflow.com/questions/614185/window-move-and-resize-apis-in-os-x)
* [Get the screen size](http://stackoverflow.com/questions/4982656/programmatically-get-screen-size-in-mac-os-x)
* [launchd](http://launchd.info/)
