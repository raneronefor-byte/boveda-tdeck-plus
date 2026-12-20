**English** · [Español](README.es.md)

> [!WARNING]
> **Test version: use it with test data and not as the only copy of your passwords.**

> [!CAUTION]
> **NOTICE:** Bóveda is a personal project in a testing phase. It is provided as is, without any warranty. Use it at your own risk: the author is not responsible for data loss, damage to the device or any other problem arising from its use. Always make backups and do not store real data yet. This notice is in addition to the absence of warranty already stated in the GPL-3.0 license.

# Bóveda

**Bóveda — firmware for the LilyGO T-Deck Plus**

Bóveda ("vault" in Spanish) turns the LilyGO T-Deck Plus (ESP32-S3, with keyboard, touch screen, trackball and
GPS) into an encrypted pocket notebook: notes and passwords stored encrypted on the microSD card, and a few
utilities. It works without internet, in English or Spanish, and it is installed with M5Launcher. It also records
encrypted voice notes, and it types your usernames and passwords on the computer through the USB cable, like a
keyboard.

## What it does today

### Two languages: English and Spanish (since v0.7.13)
- The first time it starts, it asks for the language ("Español" or "English") and then for your computer's
  keyboard layout (Spanish or US English), for typing over USB. You can change them at any time in Settings →
  Language and in Settings → USB keyboard.
- If you already had a vault from an earlier version, it stays in Spanish and asks nothing.
- Everything appears in the chosen language: the screens, the messages, the test reports and the Transfer web
  page.
- Errors carry a code that is the same in both languages (for example, `E-SD-01`), so that it can be looked up
  even if the report is in the other language.

### Security
- Everything is stored encrypted (AES-256-GCM) on the microSD card, inside the `/carpeta_segura/` folder.
- The master password is not stored anywhere: the key is derived from it with PBKDF2-HMAC-SHA256, which takes 2 or
  3 seconds on purpose to slow down anyone trying passwords.
- A recovery code, to write down on paper, in case you forget the master password.
- Longer and longer waits after each failed attempt, and a limit of failed attempts. Past the limit, it asks a
  security question: if that also fails, the vault is erased.
- Duress code (optional): a fake password that erases the vault and shows an empty one, as if nothing happened.
- Recordings with a public key (X25519, since v0.7.17): they can be encrypted without the password, but only opened
  with it.
- Automatic lock after a few minutes without use.
- Encrypted backups (the last 3) and saving that survives battery cuts.
- Bluetooth and LoRa are off. So is Wi-Fi, except when it is needed.

### Notes and passwords
- Notes with a title and a colour.
- Passwords by website, with several users on each one, and search. They are in two groups: "Mine" and "Google"
  (the ones imported from Google's password CSV file).
- "Suggest password": the T-Deck creates a random one, with the length and symbols you choose, or an "Easy to
  remember" one.
- Old passwords (since v0.7.12): the last 5 of each account, with the date of the change if the time was
  reliable. They are shown with the eye button and can be deleted. Any password change, on the T-Deck or on the
  web page, keeps the old one.

### Typing over USB: the T-Deck as a keyboard (since v0.7.12)
- Connect the T-Deck to the computer with a USB cable: it presents itself as a keyboard (and, since v0.7.15, a
  mouse), and nothing else (no serial port, no USB drive). It is meant for Windows, Linux and Android (with an OTG cable). Tested with the
  T-Deck on a Raspberry Pi; on Windows and Android it has been checked against their keyboard layouts, but not yet
  with the device: if it fails for you, please report it.
- On each saved password, three buttons: "Type username", "Type password" and "Username + Tab + password". They
  are grey if no computer is connected; at the top, a USB icon tells you whether there is one.
- When you press one, a 3-second countdown lets you put the cursor in the computer's field. It never presses
  Enter (the only exception: when typing a text file, see "Transfer over the web"), and Tab only goes between
  the username and the password.
- Any key on the T-Deck, the trackball, touching the screen, locking it or unplugging the cable stops it. With the
  vault locked it types nothing.
- **Changing a website's password**, step by step: "Type old" → "Generate new" → "Type new" (it types it twice,
  for the new field and the confirmation field) → "Confirm change". Until you confirm, the new one is kept
  (encrypted) as pending and the old one is not deleted; when you confirm, the old one goes to "Old passwords".
- Settings → USB keyboard: the layout (Spanish or US English), the speed (normal, or slow for computers that drop
  letters), the natural rhythm and "Type a test text".
- Natural rhythm (since v0.7.13; on by default): the time between one key and the next changes a little at
  random, like when a person types. It takes a bit longer (a few tenths of a second for a 20-letter password). It
  can be turned off in Settings → USB keyboard.
- **The computer must use the same layout as the T-Deck.** On Windows and on the Raspberry Pi it is the system's
  keyboard layout; on Android, the physical keyboard's layout (Settings → System → Keyboard → Physical keyboard;
  the exact name depends on the phone). If the computer has Caps Lock on, the T-Deck turns it off before typing
  and turns it back on afterwards.
- With the Spanish layout, five signs do not come out the same on every system, and the T-Deck warns before
  typing them: `` ~ ^ ` ´ ¨ ``. On Windows they should come out right. On Android, `` ~ ^ ` `` come out as
  `˜ ˆ ˋ` (they look alike, but they are different characters). On Linux, `´ ¨` come out as `' "` and the `~` may
  get an extra space. If a password has any of them and you are going to type it on Android, set the US English
  layout on the phone and on the T-Deck. Letters, digits, ñ, accented letters and the other signs come out right
  on Linux, and should also come out right on Windows and Android.
- With the US English layout, only letters without accents, digits and the signs of the US keyboard can be typed:
  if a text has an ñ, an accent or a €, the T-Deck warns and types nothing.
- **Connect the USB cable only when Bóveda is already running, and only to your own computers** (the reason is in
  "Notice", below).

### Keyboard and mouse (since v0.7.15)
Utilities → "Keyboard and mouse": the T-Deck works as the computer's keyboard and mouse over the USB cable, in case
the computer's own breaks.
- What you type on the T-Deck goes to the computer (Enter, Backspace, ñ and accents too), with the layout from
  Settings → USB keyboard.
- The ball moves the mouse; pressing it is a click, and if you turn it while pressed, you drag. "R-click" makes the
  next click a right click, and with "Scroll" the ball moves the page.
- On-screen buttons: Ctrl, Alt, Shift, Esc, Tab, Del, arrows, á é í ó ú ü ñ ¿ ¡ € º ª and, under "More keys",
  Windows, Home, End, Pg Up, Pg Dn and F1 to F12. Ctrl, Alt, Shift and Windows last for the next key, so Ctrl+C is
  tapping "Ctrl" and pressing C. Windows tapped twice opens the Start menu.
- Exit with "Exit" (at the top) or Alt+C. When you exit, lock it or unplug the cable, the T-Deck releases anything
  it had pressed on the computer. It locks by itself as usual if you touch nothing for the auto-lock time.
- It may not work in the BIOS or on screens before the system starts (such as the BitLocker PIN): the T-Deck does
  not present itself as the simple keyboard some of them use.

### Utilities without lock (since v0.7.16)
An option in Settings → Security, off at first. Getting in always needs the master password.
- With the option on, if the auto-lock kicks in while you are in Utilities, the vault closes in the background
  (the keys and the data leave memory), but you stay in Utilities, with a padlock at the top. Tapping the padlock
  asks for the password.
- Without the password you can use: the calendar (without the day notes), the Generator (generate and type over
  USB), "Keyboard and mouse", the calculator, the stopwatch and timer, the GPS and the sun (without the places),
  the device status, the flashlight and the dice.
- These ask for the password: places, calendar notes, recordings, two-step keys, the calculator's saved history
  and saving from the Generator. Leaving Utilities too. The password screen is the usual one (with its attempts and
  waits), with "Back to Utilities" and "Lock completely".
- With the vault closed, new calculator results are only kept while you stay in it, and any password left in the
  Generator is hidden: seeing, typing or saving it asks for the password.
- In "Keyboard and mouse", when the vault closes the T-Deck releases anything pressed on the computer and you can
  carry on.
- Locking by hand, turning the T-Deck on or going over the attempt limit lock it completely, as always. Everything
  stays encrypted: with the vault closed nothing is saved to the microSD.

### Recording and "Keyboard and mouse" without the password (since v0.7.17)
On the password screen, without typing it (like the camera on a locked phone), there are two buttons and nothing
else: "Record" and "Keyboard and mouse".
- "Record" opens "Quick recording": a big button to record and stop, the time and the level. When you stop, you can
  play it right after (only without leaving that screen, and for 2 minutes without touching anything) or discard it
  (it deletes only that one). After that, playing it asks for the master password.
- Without logging in with the password you can make at most 10 quick recordings or 2 hours in total. When you log in
  with the password they move by themselves to the Recorder's list, with their name, date and length.
- They are encrypted with the vault's public key: the T-Deck can encrypt them without knowing your password, but
  it only opens them with it. If someone changes that key on the microSD card, the T-Deck notices and does not record.
- "Keyboard and mouse" works the same as inside the Vault, with a big warning: what you type goes to the computer
  (don't type your master password there). It closes by itself after 5 minutes without use.
- In older vaults, the buttons appear after logging in once with v0.7.17.

### Utilities
Normal and scientific calculator, calendar with Spain's national holidays and notes for each day, GPS with saved
places (distance and direction to them), password and phrase generator, two-step verification codes (TOTP),
stopwatch and timer, sunrise and sunset, flashlight, device status (battery and microSD card) and dice and coin.

The generator also makes "Easy to remember" passwords (since v0.7.12). With Bóveda in English (since v0.7.13) they
are 5 English words from the BIP-0039 list and a 2-digit number, like `Horse.Door.Cloud.Slow.Sea.27` (more than 60
bits); in Spanish, 5 Spanish words without accents or ñ, like `Caballo.Puerta.Nube.Lento.Mar.27`. Only letters,
digits and dots, so they come out the same with a Spanish or English keyboard. "Save as a new password" saves it
with the name, the username and the link of the website. "Type over USB" (since v0.7.13) types the generated password
over USB, like saved passwords; if you leave the Generator without saving it, it asks whether to save it.

### Voice recorder
- It records with the T-Deck Plus's microphone (16 kHz, mono): the microphone key (or a big button) starts and
  stops it. While it records, a red banner shows the time and the sound level.
- Up to 2 hours per recording (about 230 MB; since v0.7.17). Before starting it checks the space on the microSD card: if the
  whole recording does not fit, it warns and records what fits; if there is very little space, it does not start.
- It uses one pair of microphones at a time and, if no sound comes from one, it switches to the other by itself.
  It removes the bass below 80 Hz (hum and knocks).
- The sensitivity (Low, Medium or High) really changes the microphone's gain (since v0.7.11).
- Background hum (since v0.7.11): Settings → Diagnostics ("Voice recorder" or "Test everything") listens to 2 s of
  silence and, if it hears a steady tone, removes it from the following recordings with a narrow filter (up to 2
  tones). If the card fails once while writing a piece, it is repeated without losing anything.
- The sound is never stored unencrypted: it is encrypted in 8 KB pieces while it records, inside
  `/carpeta_segura/`. On the card only a random name can be seen; the real name, the date and the length are in the
  encrypted database.
- Since v0.7.17, new recordings are encrypted with the vault's public key: if the T-Deck locks while recording (by
  hand or by time), it keeps recording in "Quick recording", and when you log in it is in the list.
- While recording, the screen light turns off after 30 s to save battery; any key, touch or trackball movement turns
  it back on (that press only turns on the light).
- If you leave the screen or the battery runs out while it records, what was recorded up to that moment is kept
  (after a power cut, at most the last second is lost).
- A list with date and length. Each recording can be played on the speaker (with pause, ±10 s and volume), renamed
  and deleted with secure erasing.
- Playback starts right away: meanwhile, the T-Deck decrypts the rest into its PSRAM memory. When it finishes,
  pausing and jumping are instant. That copy is zeroed when playback ends, when you leave, when it locks and when
  you delete. The volume adapts to the level of each recording (a quiet one plays louder).
- Recordings longer than 2 minutes are played by reading the microSD card: the T-Deck reads large chunks ahead (up
  to 32 s) and does not start playing until it has a few seconds, so there are no dropouts.
- From the Transfer web page they can be played on the phone and downloaded as `.wav`.

### Settings
- Wi-Fi off by default: it only connects to the networks you authorise.
- Time from the GPS, from the internet (NTP) or set by hand, with the time zone you choose.
- The weather (from Open-Meteo), sending the location rounded to about 10 km.
- Accessibility: Shift, Alt and Sym stay on without holding them, long press for ñ and accented letters, on-screen
  keyboard and large text.
- Language: English or Spanish.
- USB keyboard: layout, speed, natural rhythm and test text (see "Typing over USB").

### Transfer over the web
- The T-Deck creates its own Wi-Fi network (with a new name and key every time, and a QR code to connect the
  phone). The key is 5 words and a number (like Horse.Door.Cloud.Slow.Sea.27), easy to type.
- The network, the key and the address are shown in large type. With the USB cable plugged in, some buttons type
  them for you on the computer (and the web password too), like a keyboard.
- To log in to the page, as chosen in Settings → Transfer: with the web password (or its QR code) or by approving
  on the T-Deck (the browser shows a number and the T-Deck the same one: you get in if you say «Yes» on the
  T-Deck).
- From the phone's browser you can view and edit notes and passwords, upload and download text files, play and
  download the voice recordings (`.wav`) and import Google's password CSV.
- With http or https (with a certificate created on the T-Deck itself), as you prefer.
- It turns itself off: the session expires after 5 minutes without use and the network after 10 (30 at most).
- Transfer → "Saved files": text files can be read on the T-Deck and typed over USB on the computer. First put the
  cursor in an empty text editor (Notepad, Mousepad), never in a terminal or VS Code: each line break is typed with
  Enter and each tab with Tab. It says beforehand how long it will take, and any key stops it. If a character
  can't be made with the keyboard layout chosen in Settings → USB keyboard, it says which one and where, and you
  can type the rest without it, or replace it with a similar one that can be made ("Type with look-alikes").

### Diagnostics
- Settings → Diagnostics → "Test everything" runs more than 200 automatic tests with fake data (encryption,
  database, screens, web, recorder with fake audio, USB keyboard with a pretend computer…) and leaves a text
  report on the microSD card. The USB keyboard tests never type anything on your computer.
- Each test has its own code (for example, `P-CIF-03`): it appears in the report and, on the screen, next to the
  tests that fail.
- The reports are saved in a folder for each version, with the version also in the file name (for example,
  `/boveda_diagnostico/v0.7.13/probarlo_todo_v0.7.13_001.txt`). None is ever deleted: you delete them whenever you
  want.
- At startup it says why it restarted last time, including whether a computer asked for it through the chip's
  factory USB.

## What you need
- A LilyGO T-Deck Plus. It has only been tested on that model.
- A microSD card in FAT32.
- M5Launcher installed on the T-Deck.

## How to install it with M5Launcher
1. If you do not have M5Launcher on the T-Deck yet, install it with the web installer linked from its page:
   https://github.com/bmorcelli/Launcher
2. Download the latest `boveda-vX.Y.Z.bin` from the **Releases** section of this repository.
3. Copy that `.bin` to the microSD card.
4. Put the microSD card in the T-Deck and turn it on. In M5Launcher, open the microSD card ("SD"), choose the
   `.bin` and install it. (The `.bin` can also be uploaded with M5Launcher's WebUI.)
5. The first time, Bóveda asks for the language and your computer's keyboard, and then opens a wizard:
   - Choose the master password: at least 12 characters; better 4 or 5 random words.
   - **Write the recovery code down on paper.** It is shown only once.
   - Choose the security questions.

Leave the microSD card in: your data is there, encrypted. To update Bóveda, install the new `.bin` the same way;
your data stays on the microSD card.

**Before updating, make a copy of your vault**, especially from v0.7.11 to v0.7.12 and from v0.7.16 to v0.7.17:
the newer one stores the data in a new format, and as soon as it opens the vault, the older one will no longer be
able to open it. To make the copy:
1. With the earlier version still installed, turn off the T-Deck and take out the microSD card.
2. On the computer, copy the whole `carpeta_segura` folder (it is at the root of the microSD card) to a folder on
   the computer. It is encrypted: without your master password it cannot be read.
3. Put the microSD card back and install the new version.

To go back to the earlier version: install it from M5Launcher and, on the microSD card, replace the
`carpeta_segura` folder with your copy (delete the one that is there and put the copy with the same name). It
opens with the master password you had when you made the copy, and whatever you changed afterwards is lost.

If you go back without the copy, nothing is deleted, but the older version can't open the vault. Since v0.7.17 it
says so clearly ("Vault from a newer version", E-BOV-13). v0.7.16 and earlier say instead that the key header is
missing or damaged (E-BOV-01) and offer "Start from scratch": **don't press it** (it would delete the whole vault);
install the newer version again or put back your copy.

Bóveda never formats the card. It only uses `/carpeta_segura/`, and `/boveda_diagnostico/` for the test reports
(one folder per version). M5Launcher and everything else on the card is not touched.

## If the T-Deck breaks: the reader for the computer

`lector/lector_boveda.py` opens a copy of `carpeta_segura` on the computer (Linux or Windows) with your master
password or with the recovery code, and exports your data. The export is unencrypted.
Instructions: [lector/README.md](lector/README.md).

## Your T-Deck stays free
Bóveda does not lock your T-Deck:
- **It never writes eFuses.** eFuses are chip settings that cannot be undone once written. Bóveda only reads them
  (for example, the factory MAC address, to know whether the microSD card has been put in another T-Deck).
- **It does not enable Secure Boot or Flash Encryption.** Both stay off.
- **The `.bin` is not encrypted.**
- **You can always erase it and install another firmware**, with M5Launcher or with any other installer.
- **Download mode with the BOOT button works as always:** the chip itself does it at power-on, before any
  program. With Bóveda running, over USB it is only a keyboard and a mouse: a connected computer cannot restart it or put it
  in download mode (since v0.7.12; with v0.7.11 it could, through its serial port).

The code includes a protection: before each build, `tools/guardia_compilacion.py` checks the project and **stops
the build** if anything tries to write eFuses or lock the chip.

What must never be done with this project:
- Writing eFuses with Espressif's tools.
- Enabling Secure Boot.
- Enabling Flash Encryption.

Any of those can leave the T-Deck locked forever, and Bóveda does not need them.

## Notice
- It is a personal project, **without a professional security audit**. Everyone uses it at their own risk. Also
  keep elsewhere whatever you cannot afford to lose.
- Known limits: the waits, the failure limit and the erasing only slow down someone using the T-Deck itself.
  Someone who copies the microSD card to a computer can try passwords without limit; there, only a long master
  password protects you. And the failure counter, which is stored in the chip, can be read and changed over USB.
- The chip's factory USB (its serial port, which allows restarting it and putting it in download mode) is on from
  the moment you turn on the T-Deck until Bóveda starts, and while M5Launcher is running. During that time, a
  connected computer could put it in download mode and flash another firmware. Removing it completely would
  require touching the eFuses, and that is never done (the T-Deck has to stay free). So: **connect the USB cable
  only when Bóveda is already running, and only to your own computers.**
- What the T-Deck types over USB reaches the computer as if you were typing it: spyware on the computer would see
  it just the same. Type your passwords only on computers you trust.
- Secure erasing of recordings overwrites the file with zeros before deleting it, but the microSD card spreads
  writes internally and may keep old copies. Those copies are encrypted, but secure erasing on a microSD card makes
  recovering something harder; it does not make it impossible.
- A recording downloaded from the web page is no longer encrypted on the phone: delete it from there when you no
  longer need it.

## Reporting bugs
- If something fails, open an issue (**Issues** → **New issue** → "Bug"). It will ask you for the version and the
  "Test everything" report (Settings → Diagnostics → "Test everything"; the file is saved on the microSD card, in
  the folder of its version inside `/boveda_diagnostico/`).
- **Never paste passwords, notes, recovery codes or security answers**, not even in screenshots.
- Security bugs are not made public: report them privately, as explained in [SECURITY.md](SECURITY.md).

## License
Bóveda is published under the GNU GPL version 3 license ([LICENSE](LICENSE) file). The libraries and fonts by
other authors that it includes have their own licenses: see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

---

Made by Israel Durán Domínguez, with the help of AI tools.
