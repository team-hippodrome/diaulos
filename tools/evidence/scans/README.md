# ROM scans behind the unreachable.txt verdicts

Small read-only scripts that walk ROM data (sound sequences, geo layouts, battle effect scripts, code
references) to show that a command, flag or table entry is never used. `unreachable.txt` entries cite them
by file name. They do not change any verdict; they are the evidence for them.

Setup: `export ROM=/path/to/us/baserom.z64` (`PORT_ROM` also works). Run from any directory, for example
`python3 tools/evidence/scans/battle_scripts.py`. The geo and model scripts also need the lifted code in
`src/port/generated` (a configured checkout) and import `tools/evidence/reachability.py`.

| Script | What it shows |
| --- | --- |
| `battle_scripts.py` | Walks all 396 battle effect scripts of D_84182154 and lists which commands each uses. |
| `memscan.py ADDR...` | Finds every load/store of a fragment 79 data address (`lui` + offset) and prints its initial ROM word. Example: `memscan.py 84186170`. |
| `cry_commands.py 257` | Parses the 257 GB cry records (gb sound command stream) and lists the command bytes used. Pass the record count; the default of 300 runs past the table. |
| `audio_tbl.py` | Reads the audio font/bank/sequence tables (`audio_channels.py` imports it). |
| `audio_channels.py` | Walks every channel of the 137 audio sequences, following jumps and calls, and counts commands (the slow sample load 0x1X, sequence commands 0x60 and 0xB0). |
| `geo_layouts.py` | Finds the geo layouts in the Yay0 model blobs and lists which layout commands occur. `geo_sizes.py` has the command sizes. |
| `geo_static.py` | Same walk for the layouts that the code references directly (`process_geo_layout` arguments). |
| `model_stubs.py` | Finds ROM words that reference the 0x81000000 jump stubs. Writes `hits.pkl` in the current directory. |
