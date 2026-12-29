# Poke Pro (TeamSpeak 3.6.2 Plugin - API 26)

TeamSpeak 3 Client 3.6.2 (64-bit) සඳහා හදපු custom plugin එකකි.

## Features
- **Poke User / User Private Chat / Channel Chat / Server Chat**
- **Mass Poke / Mass Msg** (Current Channel & All Visible Clients)
- **Channel Mass Kick** (Admin shortcut)
- **Templates / Presets** (Save / Delete) & **Recent Message History**
- **`{name}` Placeholder** (Target user nickname auto-replace)
- **Count (1 – 999999)** & **Delay (0ms – 60000ms)** with **QTimer** (TS3 freeze නොවේ)
- **Progress Bar + Stop Button**
- **Auto-Poke on Join** (Channel එකට එන අයට auto poke)
- **Auto-Reply** (Poke / Private msg ආවම auto reply)
- **Hotkey Support** (`Open Poke Pro dialog`)

## How to Build on GitHub (No Tools Needed on PC)
1. GitHub එකේ **New Repository** එකක් හදන්න (e.g. `ts3-poke-pro`).
2. මේ `new plugin` folder එකේ තියෙන **හැම file/folder එකක්ම** (`.github/workflows/build.yml` ඇතුළුව) ඒ repo එකට upload / push කරන්න.
3. Repo එකේ **Actions** tab එකට යන්න — **Build TS3 Poke Pro Plugin** auto run වෙයි.
4. Build එක කොළ පාටින් (Success) ඉවර වුණාම ඒ run එක open කරලා පහළින් තියෙන **`PokePro-ts3_plugin`** artifact එක download කරගන්න.
5. Zip එක extract කරලා **`PokePro.ts3_plugin`** file එක double-click කරලා TeamSpeak 3 එකට install කරන්න.
