# New Moon (1994)

May 1994 MS-DOS snapshot of **New Moon** (`nm4dos.zip`, community donation via GitHub issue `#34`), a Discworld-derived MudOS LPMud set in the city of Heliopolis, ported to FluffOS.

## Contents

- **Core engine & Discworld virtual system**: `/secure/`, `/global/` (including `/global/virtual/` `.wep` and `.arm` virtual compilers), `/std/`, `/obj/`, `/include/`, `/failsafe/`.
- **World domains**: `/d/home/` (Heliopolis city streets, Heliopolis Inn, Diamond Street General Store, Watchmaker's & Harbour shops, pubs, post office, police station, arena, ships, and NPCs), `/d/admin/`, `/room/`, and sample `/w/` rooms.
- **Original documentation**: `/doc/readme_nm4dos.txt` (from `nm4dos.txt` / `README`).

## Running Locally

```bash
driver libs/newmoon/config.fluffos
```

Then connect via telnet on port `40406`:

```bash
telnet 127.0.0.1 40406
```

Enter a new character name at `Enter your name:`, confirm creation, choose password and gender, and spawn in the Heliopolis Inn with starter equipment (`Robe`, `Dagger`, and `A small golden disc`). Walk `north` out onto Diamond Street (`west` to the General Store, or engage street NPCs in combat).
