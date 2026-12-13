# Amiryx Studio logo

The Amiryx mark is the **multicolor A** inside a wireframe cube, with colored tiles to its left. The editor uses it without the wordmark; the startup artwork uses the complete design with “Amiryx”.

- `assets/amiryx-logo.png`: 512 × 512 transparent master for README and platform packaging.
- `assets/amiryx.ico`: Windows application icon at 16, 32, 48, 64, 128 and 256 px.
- `assets/logo_data.h`: 128 × 128 PNG embedded in the editor for the app icon and documentation panels.
- `assets/amiryx-splash.png` and `assets/splash_data.h`: editor-only startup artwork derived from the supplied image. It is embedded, so it doesn't depend on a working directory or a download.

The supplied cyan loading-ring frame (`assets/amiryx-loading.png`) is embedded and rotated by the editor during startup. The logo and ring share the ring frame’s dark navy background. The full wordmark remains visible and the ring does not bar entry to the editor.

The splash appears while the editor initializes, not in command-line tools or exported games. This artwork does not change older releases or platform marks. See [platform artwork credits](../assets/platforms/README.md).
