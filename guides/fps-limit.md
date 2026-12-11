# Frame limit (FPS cap)

A game made for older phones often draws as fast as the panel allows. On a
90/120 Hz panel that is far more translated code and GPU work than the game
needs, and the phone heats up. A frame cap makes the container wait before each
swap, so the CPU and GPU idle instead.

There is no UI for it yet; it is a text file on the shared storage.

| File | Applies to |
|---|---|
| `/sdcard/armbat/fps.txt` | every game |
| `/sdcard/armbat/fps/<package>.txt` | one game, wins over `fps.txt` |

The file holds one number, frames per second, e.g. `30`. `0`, an empty file or
no file means no cap (the previous behaviour). Values are clamped to 10..240.
Lines starting with `#` are ignored. The change applies on the next launch.

Example for N.O.V.A. 3 only (`com.gameloft.android.ANMP.GloftN3HM` -- check the
package name on the app card):

    /sdcard/armbat/fps/com.gameloft.android.ANMP.GloftN3HM.txt  ->  30

With a cap set, a guest that turns vsync off (`eglSwapInterval(0)`) is kept at
an interval of 1.

Suggested values: 30 for the least heat, 45 as a middle ground, 60 for what
most such games were designed for. A cap above 60 (90, 120) does nothing unless
the game itself already renders that fast; it does not make a game faster.
