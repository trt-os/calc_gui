covers: `src/calc_gui.c`

# calc_gui
A calculator window made with trtui (buttons and keyboard; works like a pocket calculator, so `2+3*4` is 20; doubles shown with up to 8 decimals; `ERROR` for dividing by zero or past 1e15 until `C`). It takes its keys through the toolkit's event hook so Enter means `=`. The first example of an ordinary application; its name has no `trtos_` prefix because it is an application, not part of the OS.

## Tests
The `trtos-image` repo's `test_boot.py` drives it with the mouse and keyboard in a real browser (not run in the last session: it needs Chromium).
