# Single-player controller assignment (P1-INPUT-02, partial)

During Play, focus the scene or the standalone game window. The first
mapped controller drives the character by default. Press **Start** on
another connected controller to transfer gameplay to it. The left stick
moves and **A** jumps (SDL logical button names). The first four mapped
controllers are tracked. A waiting device can enter the tracked set when
a slot opens. The choice is local to this running application, not a
saved player profile or a separate player for each character.

The choice follows SDL's joystick instance ID across slot changes. If
that controller is unplugged, gameplay returns to the first remaining
controller. Other controllers retain attachment order. A Start press
while unfocused, editing text, outside Play or debug-paused does not
claim control. Focus loss mutes movement and jump from both keyboard and
pads. WASD overrides only the corresponding stick axes; Space or the
controller's A button can jump. The radial deadzone is 18%.

## Checks

On Linux run `make tests/controller_input_tests` followed by
`SDL_VIDEODRIVER=dummy ./tests/controller_input_tests`; on macOS use
`make -f Makefile.mac tests/controller_input_tests`. The Windows build
includes a console test executable in the CI artifact. A separate
Windows PowerShell step runs it with the dummy video driver. The release
packager copies the editor binary, not this test executable.

The fixture uses SDL virtual controllers on a machine without physical
pads. It injects focus events and a keyboard array, and drives virtual
sticks and buttons through SDL. It covers axis limits, deadzone, ignored
Start presses, transfer in both directions, keyboard coexistence,
unplug fallback, stable ownership when slots shift, and four slots plus
a waiting fifth device. It does not validate physical device mappings,
driver behavior, native focus delivery, real packaged-player control,
multiple gameplay players or persistent bindings.
