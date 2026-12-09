# Genesis (2023)

Full live-game code snapshot of **Genesis** (circa 2023), sourced from [zizuph/genesis_mud](https://github.com/zizuph/genesis_mud) (`14be2a8fb`), ported from CD-driver LPC to FluffOS.

## Contents

- **Core CDlib engine**: `/secure/`, `/std/`, `/cmd/`, `/lib/`, `/obj/`, `/sys/`, `/config/`, `/doc/`.
- **17 playable world domains** under `/d/`:
  `Ansalon`, `Avenir`, `Calia`, `Cirath`, `Earthsea`, `Emerald`, `Faerun`, `Genesis`, `Gondor`, `Kalad`, `Khalakhor`, `Krynn`, `Raumdor`, `Rhovanion`, `Shire`, `Sparkle`, and `Terel`.

## Running Locally

```bash
driver libs/genesis2023/config.fluffos
```

Then connect via telnet on port `40405`:

```bash
telnet 127.0.0.1 40405
```

Type `new` at the login prompt to create a character through the full 9-phase Genesis character creation flow (race, two racial abilities, gender, appearance adjectives, height, width, and confirmation), then enter the First Church of Sparkle and explore Sparkle City and the wider realms.
