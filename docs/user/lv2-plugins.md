# Install and import LV2 effects

The [LV2 plugins ultimate list](https://github.com/alex-tee/lv2-plugins-ultimate-list) is a directory of plugin projects, not a single plugin bundle. Choose a plugin there, follow its own install instructions, and install its `.lv2` bundle in a standard LV2 location such as `~/.lv2` or `/usr/lib/lv2`. The pedal discovers installed plugins through Lilv.

The engine accepts compatible mono in/mono out LV2 audio effects with supported control ports. To see what it found:

```sh
./build/release/pedal-engine --list-lv2
```

Start the engine as described in the [README](../../README.md), and set `PEDAL_CONTROL_SOCKET` in your terminal to its socket path. List and load installed effects with:

```sh
./build/release/pedalctl lv2-list
./build/release/pedalctl lv2-load 'PLUGIN_URI'
./build/release/pedalctl state
```

Replace `PLUGIN_URI` with a URI from the list. Loading makes the effect available; it does not add it to the active board. The returned state identifies its pedal ID, settings, and control ranges. Use that ID with `pedalctl board ID,ID` to set the full ordered chain, and `pedalctl config ID SYMBOL VALUE` to adjust an input control.

The native UI supports the built-in effects and bundled Octave plugin. Chains containing other LV2 effects must be edited through the CLI; the native UI reports **USE CLI FOR LV2 CHAIN**.

Plugin availability and compatibility vary by plugin. Restart the engine after installing a new bundle so Lilv scans it. Test a newly installed effect at a safe output level.
