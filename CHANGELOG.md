# Changes

## 0.1.5 (2027-01-01)

- Reading or writing the SD card could fail when the badge's fast memory was
  full, in the earlier versions too. The buffers for it are now in the large
  memory.

Nothing else changed: your pilots, settings and saved games stay as they are.
If you come from 0.1.3 or older: the game now starts at the launcher's volume and
can be a lot softer than it was. Checked on the badge by script, not by hand.

## 0.1.4 (2026-12-31)

- The game starts at the volume that you set in the launcher, for the speaker
  or for headphones. Before, it always started at the loudest. The volume keys
  change it while you play; the next start takes the launcher's again.
- A short press of a gamepad's d-pad or left stick always moves the menu. The
  menus draw about 20 pictures a second, and a press that began and ended between
  two pictures was lost. Two quick presses of one button count as two.
- What you press on a gamepad while the game loads no longer works after the
  load.
- The licence file has the notice of the motion sensor's driver. The driver is
  in the app with the badge's board support; the game does not use it.

Your pilots, settings and saved games stay as they are. Tested by
script on the badge and on a PC. 0.1.4 was not played by hand.

## 0.1.3 (2026-12-28)

- The panel no longer blinks light blue in the briefings.
- Start on a gamepad opens the menu in flight, so save, load, options and
  quit work without the keyboard.
- The list of saved games shows a picture of the place where you saved. Saves
  of earlier versions keep their broken picture until you save over them.
- A game saved without typing a name is called after its level, "Level 1". It
  was called "-empty-", as a free slot is.
- The Multiplayer row is gone from the main menu. There is no network play,
  and going on from that page could stop the app.
- The message screens have new letters: unscii-16 by Viznut.

The earlier releases are described on
https://github.com/annejan/tanmatsu-descent/releases
