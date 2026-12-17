# Credits and licensing

Vaachak for reTerminal Sticky is the Vaachak experience on top of other people's open firmware. This page lists where the code comes from.

## Firmware lineage

| Project | Contribution |
| --- | --- |
| [CrossInk](https://github.com/uxjulia/CrossInk) by uxjulia | The direct base of this firmware: the reader, typography (Lexend Deca, Bitter and Inter), reading statistics, bookmarks, the Library and Bookshelf, Get books (OPDS), Wi-Fi transfer, settings, the Sticky board support and the simulator. |
| [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) by Dave Allie, the CrossPoint Reader organization and contributors | The original e-reader firmware CrossInk forks: the EPUB engine, layout, sync, file browser and network stack. Its copyright notices are kept in [LICENSE](LICENSE). |
| [FreeInk SDK](https://github.com/ma-r-s/freeink-sdk) and the [Open X4 E-Paper Community SDK](https://github.com/open-x4-epaper/community-sdk) | Device drivers, board profiles, FreeInkUI and network primitives, in the `freeink-sdk/` submodule. See its [license](freeink-sdk/LICENSE) and [notices](freeink-sdk/NOTICE). |
| [HelloStickyOS](https://github.com/aimindseye/hellostickyos) | The earlier Sticky firmware this repository started from, and its reTerminal Sticky port by way of [CrossNext for Sticky](https://github.com/loitq07/CrossNext-for-Sticky), [CrossNext](https://github.com/manuelx900/CrossNext) and [CrossPlay](https://github.com/ma-r-s/crossplay). The HelloStickyOS features were removed in this release. |
| [Vaachak OS](https://github.com/vaachak-platform/vaachak-os) | The Vaachak design, Home, Library, Today, Panchang, mantra, Unit Converter, Gita quote and games, ported here from Rust to C++, and the `/VAACHAK` SD-card layout. |
| [Seeed Studio](https://www.seeedstudio.com/) | The reTerminal Sticky hardware. |

## Fonts, icons and data

- **Lexend Deca**, **Bitter**, **Noto Sans CJK SC** and **Chare Ink 7**: SIL Open Font License. The licenses are in [lib/EpdFont/scalableFonts/licenses](lib/EpdFont/scalableFonts/licenses).
- **Inter**, the UI font: SIL Open Font License.
- **Tabler Icons**: MIT, [assets/tabler-icons/LICENSE](assets/tabler-icons/LICENSE).
- **Lucide icons**: ISC, through the FreeInk SDK.
- **Hyphenation patterns**: MIT and Apache 2.0 in [assets/hyphenation](assets/hyphenation), and LPPL in [assets/hyphenation-extra/licenses](assets/hyphenation-extra/licenses).
- **FreeType**, **miniz**, **expat** and the other libraries in `lib/` and `freeink-sdk/`: each keeps its own license file next to its source.

## Your SD-card files

The Panchang data, calendar events, mantras, Gita quotes, sleep images and books on your SD card are yours or their authors'. This firmware reads them and does not include them.

## License

The firmware is under the [MIT license](LICENSE), which keeps the CrossPoint Reader copyright notices alongside Vaachak's. Keep the notices above with source and firmware copies.
