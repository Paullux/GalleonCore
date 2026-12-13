<!-- SPDX-FileCopyrightText: 2026 Paul Woisard -->
<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

# Provenance of the promotional video frames

Four transparent PNG overlays for the project's promotional videos, supplied by the owner on 13 December 2026.

| File | Size | Use |
|---|---|---|
| `GalleonCore_Frame_16x9.png` | 1672 × 941 | Gold frame over widescreen footage |
| `GalleonCore_Frame_9x16.png` | 941 × 1672 | Gold frame over vertical (mobile) footage |
| `GalleonCore_Outro_16x9.png` | 1672 × 941 | Closing title card, widescreen |
| `GalleonCore_Outro_9x16.png` | 941 × 1672 | Closing title card, vertical |

- **Author and licence**: Paul Woisard, CC-BY-SA-4.0 (project default).
- **Content**: a gold double-line frame with engraved corners, a compass rose at the top and a generic three-masted galleon in the lower left corner. The outro cards add the texts `GalleonCore`, `Your keyboard. Your rules.`, `Free. Open source. Windows & Linux.` and `galleoncore.xyz`. No existing character, trademark or logo, no real person; the galleon is a generic engraving-style ship, not a copy of a particular work.
- **How they were made**: generated with OpenAI ChatGPT Image Generation on 13 December 2026 (exact model version and seed not communicated by the tool), with `transparent_background: true`, PNG output. No reference image for the two frames; the two outro cards were generated from the two frames as references (landscape and portrait respectively).
- **Resolution**: below 1080p. Over Full HD footage the overlays are upscaled by about 15 %.
- **Review** (against `ASSETS.md`): checked by eye by the owner and by the assistant on the pictures shown in chat; the transparency was confirmed on the files in this directory (fully transparent centre).

## Prompts (English, as given to the tool)

### GalleonCore_Frame_16x9.png

```text
Make one production-ready TRANSPARENT PNG video overlay for GalleonCore. Elegant fine metallic champagne gold rectangular double hairline frame very near all four edges (inset 2.5% of short side), small restrained symmetrical engraved nautical corner ornaments, tiny compass rose centered on top rule. In the lower left, rising directly from the bottom border, a beautiful historical three-masted sailing galleon facing right under billowing sails, fine copperplate engraving in translucent pale gold, watermark-like with delicate etched rigging and a few fine flowing etched waves tapering into bottom rule. Ship height about 28% of canvas, understated background accent. All negative space including sails, interior and outside must be actual clear alpha transparency so footage shows through. Only gold lines exist. No paper, no background color, no checkerboard, no shadows or glow, no lettering whatsoever. Frame fully visible, complete and uncropped. Canvas exactly 16:9 horizontal landscape widescreen
```

### GalleonCore_Frame_9x16.png

Same prompt, ending with: `Canvas exactly 9:16 vertical portrait for mobile video`.

### GalleonCore_Outro_16x9.png

```text
Create ONE finished transparent PNG closing title card in horizontal 16:9 widescreen based on the landscape reference. Preserve the matching reference's thin antique gold rectangular border with elegant corners, compass rose at top center and detailed gold engraved galleon in bottom left corner. Add a beautiful exceptionally legible centered gold typographic lockup in the empty upper middle area, clear of the ship. For overlay over dark video. Typeset these EXACT words, no quotation marks, case sensitive:
GalleonCore
Your keyboard. Your rules.
Free. Open source. Windows & Linux.
galleoncore.xyz
Use large gold elegant classic serif mixed-case GalleonCore as the main title, clean modern medium bold sans serif for slogan, smaller but readable sans for supporting line, fine horizontal ornamental gold rule with central diamond, then prominent bold lowercase URL in warm light gold sans serif. Keep all lines centered above ship. No other text. Actual transparent alpha everywhere except lettering and gold ornaments. No background, no backplate, no gradients behind text. No mockups.
```

### GalleonCore_Outro_9x16.png

Same prompt with these differences: `vertical 9:16 portrait format based on the portrait reference`, the slogan on two lines (`Your keyboard.` / `Your rules.`), and the extra sentence `Wrap supporting line after Open source. to fit portrait.`
