English · [Español](LEEME.md)

# Bóveda Reader (for the computer)

Opens a **copy** of the `carpeta_segura` folder from the T-Deck's microSD with your master password (or with the
paper recovery code) and exports your data to a folder on the computer. Use it if the T-Deck breaks or gets
lost. It doesn't need the T-Deck.

It works on Linux (any distribution, on a PC or on ARM, such as a Raspberry Pi) and on Windows (on a PC or ARM).

## Before you start

- **Always use a copy.** Copy the `carpeta_segura` folder from the microSD to the computer and open the copy,
  never the original card. The reader only reads: it changes nothing in the folder it opens.
- **What you export is stored UNENCRYPTED** on the computer. Export only what you need and, when you no longer
  need it, delete the exported folder and empty the trash.
- **Two-step keys are among the most sensitive data:** with them, anyone can generate your verification codes.
  They start unticked: tick them only if you really need them.
- The duress code opens nothing in the reader: it says «wrong password», like any other.

## What to install

You need **Python 3.9 or newer** (on Windows ARM, **3.11 or newer**), with **tkinter** (it draws the window) and
the **cryptography** library.

### Windows (normal PC or ARM)

1. Download Python from <https://www.python.org/downloads/windows/>:
   - on a normal PC, the «Windows installer (64-bit)»;
   - on Windows ARM (for example, in a virtual machine on a Raspberry Pi), the «Windows installer (ARM64)».
2. When installing, tick **«Add python.exe to PATH»**. tkinter is already included (if you click «Customize
   installation», leave «tcl/tk and IDLE» ticked).
3. Open «Command Prompt» (or PowerShell) and type:
   ```
   py -m pip install cryptography
   ```

### Linux

In a terminal, depending on your distribution:

| Distribution | Command |
|---|---|
| Raspberry Pi OS, Debian, Ubuntu, Linux Mint | `sudo apt install python3 python3-tk python3-cryptography` |
| Fedora | `sudo dnf install python3 python3-tkinter python3-cryptography` |
| Arch, Manjaro | `sudo pacman -S python tk python-cryptography` |
| openSUSE | `sudo zypper install python3 python3-tk python3-cryptography` |

On Raspberry Pi OS with a desktop they're usually already installed.

If your distribution doesn't have `python3-cryptography`, you can install it just for you, in a separate
environment:
```
python3 -m venv ~/lector-venv
~/lector-venv/bin/pip install cryptography
~/lector-venv/bin/python3 lector_boveda.py
```

## How to use it

1. Turn off the T-Deck, take out the microSD and copy the `carpeta_segura` folder to the computer (for example,
   to Documents). Put the card back in the T-Deck.
2. Open the reader:
   - Windows: double-click `lector_boveda.py` (or `py lector_boveda.py` in «Command Prompt»).
   - Linux: `python3 lector_boveda.py` in a terminal, inside the reader's folder.
3. Click **«Choose…»** and choose the copy of `carpeta_segura` (or the folder that contains it).
4. Type your **master password** (or the **recovery code**, with or without dashes) and click **«Open»**. It
   takes a few seconds.
5. Tick what you want to export and click **«Export to a folder…»**. Choose where: the reader creates a new
   folder inside, `Boveda_export_<date>`, and never overwrites anything.
6. When you finish, click **«Close the vault»** (or close the window) and, when you no longer need it, **delete
   the export and empty the trash**.

The button at the top right changes the language (Español / English).

### With the Transfer backup

Since version v0.7.18 of the T-Deck, the Transfer web page (**«Backup»** tab) downloads the whole vault in a single
`.tar` file, encrypted exactly as it is. The reader opens it without unpacking it: in step 3, click **«Backup
(.tar)…»** and choose that file. Everything else is the same. When opening it, the reader checks with its
`MANIFIESTO.txt` that it arrived complete: if the download was cut off or some file doesn't match, it warns
(E-LEC-23 or E-LEC-24) and opens what is there.

It can also be unpacked onto the root of the microSD (it creates `carpeta_segura/`) to recover the vault on the
T-Deck.

## What is exported

| Option | File |
|---|---|
| Notes | `notes/`: one `.txt` per note |
| Passwords | One file per group, `passwords_mine.csv` and `passwords_google.csv` (the ones imported from Google's CSV), with the columns of Google's CSV (`name,url,username,password,note`): other password managers and browsers can import them. Also `passwords_all.csv`, with all of them and one more column, `group` ("Mine" or "Google"). They are sorted by group and by name |
| Old passwords and pending new ones | `old_passwords.csv` (separate) |
| Transfer files | `files/`, as they are |
| Voice recordings | `recordings/`, as `.wav`. Also the quick recordings (made from the password screen) that haven't moved to the Recorder yet |
| Calendar notes | `calendar.txt` |
| Places | `places.txt` (latitude and longitude) |
| Two-step keys | `two_step_keys.txt`, with an `otpauth://` link per key to move it to an authenticator app |
| Calculator history | `calculator.txt` |
| Wi-Fi networks | `wifi_networks.txt` |

## If something goes wrong

Each message has a code (the same in both languages):

| Code | What's happening |
|---|---|
| E-LEC-01 | The vault isn't in that folder: choose `carpeta_segura` or the one that contains it |
| E-LEC-02 | The key file and its copy are damaged |
| E-LEC-03 | The vault is from a newer version: download the latest reader |
| E-LEC-04 | Wrong password or recovery code |
| E-LEC-05 | The database and all its copies are damaged |
| E-LEC-06 | The database is from a newer version: what the reader knows is exported |
| E-LEC-07 | The key file was changed outside the T-Deck: check that the copy is yours |
| E-LEC-08 | A Transfer file is missing or damaged |
| E-LEC-09 | A recording is missing or damaged |
| E-LEC-10 | The destination folder can't be written to |
| E-LEC-11 | You can't export inside the vault folder |
| E-LEC-12 | The `cryptography` library is missing (see above) |
| E-LEC-13 | The Python version is too old |
| E-LEC-14 | tkinter is missing (see above) |
| E-LEC-15 | A recording was cut off by a power loss: what was saved is exported |
| E-LEC-16 | A main file was damaged: its copy was used |
| E-LEC-17 | A folder with that name already exists: try again |
| E-LEC-18 | The chosen folder can't be read |
| E-LEC-19 | Unexpected failure: please report it by opening an issue on GitHub (don't paste passwords) |
| E-LEC-20 | The recordings key in the key file is damaged: the new recordings (since v0.7.17) aren't exported |
| E-LEC-21 | A quick recording didn't finish saving (the device turned off while recording): what was saved is exported |
| E-LEC-22 | That file isn't a `.tar` backup that can be opened |
| E-LEC-23 | The backup is incomplete (the download was cut off): what is there is opened |
| E-LEC-24 | Some file in the backup doesn't match its `MANIFIESTO.txt`: what is there is opened |

## Security

- Anyone with a copy of your microSD can try passwords on a computer with no limit on attempts (the T-Deck's
  brakes only work on the T-Deck). What protects you is a long master password: for example, 4 or 5 random
  words.
- The reader doesn't connect to the Internet, doesn't store the password and writes nothing outside the folder
  you export to. Python can't fully wipe memory: close the reader when you're done.
