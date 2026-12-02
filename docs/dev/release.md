# Release audit and recovery

**Audit date: December 2, 2026.** The release source tree contains the native Pi product, its regression tests, user/service documentation, final agile artifacts, and hardware design references. Local builds and Git history are development state and are excluded from source release packages.

## File responsibilities

| Files | Release purpose |
| --- | --- |
| `CMakeLists.txt`, `include/`, `src/`, `plugins/` | Build and implement the audio engine, effects, tuner, local controls and bundled Octave. |
| `lvgl_ui/`, `assets/`, `Riffline.desktop` | Native touchscreen application, product icon and desktop-entry template. |
| `run-pedal.sh`, `scripts/` | One product launcher, build/install tools, session persistence and source packaging. |
| `tests/`, `.github/workflows/` | Regression fixtures, automated software acceptance and documentation verification. |
| `README.md`, `docs/` | Setup, operation, maintenance, engineering references and final project/sprint/burndown records. |
| `HW/piADAC/`, `HW/I-O/HWIO/` | Audio and I/O board sources, component libraries, reference exports and fabrication inputs. |
| `.gitignore` | Keeps generated builds, Python caches, KiCad preferences and backups out of future source changes. |

The two alternate launcher wrappers were retired; their modes are available through `run-pedal.sh --headless` and `--headless --no-audio`. Historical hardware backups, editor caches, older fabrication exports, screenshots, logs and alternate build trees were archived outside the project. Source and hardware libraries were retained. The project no longer has runtime `data/`, `models/` or `web/` directories.

The local audit archive is `/home/blake/archive/riffline-release-audit-2026-12-02`. It contains the pre-edit agile workbooks and a CSV of archived file paths, sizes, SHA256 hashes and reasons. This machine-specific archive is not part of the release package. The working build and pinned LVGL source cache remain under ignored `build/` for local execution/rebuilds.

## Audit and package

```sh
python3 scripts/package-release.py --manifest build/release-manifest.csv
python3 scripts/package-release.py --output build/riffline-source.tar.gz
```

The tool rejects unclassified root entries and source symlinks. It includes source files by documented responsibility and excludes Git history, build outputs, local data/models, Python caches, KiCad backups and personal editor state. The archive has a `riffline/` root and a `MANIFEST.sha256` listing the exact source bytes. Generated packages and manifests stay under `build/`.

A source release needs the dependencies listed in the README and network access for its first pinned LVGL download. Normal pedal launches use built binaries. A laptop binary is not a Pi binary; build the source on the Pi or with a compatible toolchain.

## Software checks

```sh
./scripts/build-pedal.sh
ctest --test-dir build/release --output-on-failure
python docs/build_site.py
./run-pedal.sh --check
```

Run the documentation command from an environment with `docs/requirements.txt` installed. `--check` checks startup prerequisites; it does not measure audio performance. The software regression suite has 11 tests, including the Noise Gate and corrected flat/sharp tuner labels. The final agile record separates those passing checks from unrecorded device acceptance.

## Update and rollback

1. Close Riffline normally so it saves the session and stops its owned processes.
2. Copy `~/.config/riffline/` to a dated backup outside the source checkout. If using `XDG_CONFIG_HOME`, use its `riffline/` directory instead. Keep any installed external LV2 bundles needed by the saved session.
3. Keep the previous source package and its checksum manifest. Extract the next source package into a separate directory, install the documented build dependencies, and run `./scripts/build-pedal.sh` followed by CTest.
4. On the Pi desktop, run `./run-pedal.sh --check`, then start the new build. Check the restored board, controls and hardware levels. Install its desktop/autostart entry only after this smoke check.
5. To roll back, close the new build, restore the saved configuration directory, and launch the previous checkout. Reinstall that checkout's desktop shortcut so autostart points at the intended version.

The launcher also supports `--rebuild` for an existing checkout and `--headless --no-audio` for control/session diagnostics. Logs are under `~/.local/state/riffline/launcher.log` by default. A failed engine closes its owned native UI. The no-audio mode cannot validate a physical interface or GPIO behavior.

## Remaining release evidence

The source audit is not hardware certification. The current documentation records these unresolved items:

- The piADAC symbol table references `pcm5122.lib`, which is absent. Standard KiCad libraries and the I/O board's EasyEDA 3D model paths are external workstation dependencies. Embedded schematic/PCB geometry is retained, but fully portable hardware editing needs a library review.
- Fabrication CSV/ZIP and reference PDF/render revisions have not been matched against the current board sources in this audit. Use the KiCad project as the source of truth and regenerate/verify exports before fabrication.
- A repository-wide software license file is not present. The hardware overview retains its existing attribution and license notice.
- Final assembled-Pi endurance, analogue latency and quality, screen/touch/GPIO, power-loss behavior, and player/accessibility acceptance still need recorded results. Earlier deployment evidence remains dated as originally observed.

These items are visible in the final agile acceptance record; no passing software test substitutes for their device results.
