# Images and videos

Rules for every image, video and animation stored in this repository: logos, wallpapers for the keyboard screen and keys, example clips.

## What may be added

- Original work, by you or by a contributor who agrees to its license.
- Work under a free license compatible with the project, with its source.
- Images or videos generated with AI tools, under the conditions below.

The default license for images and videos is **CC-BY-SA-4.0**. Declare it in `REUSE.toml` (or in a `.license` file next to the asset), together with the author. The project logo, `site/logo.svg`, and the icon of the settings application, `bosun/icons/galleon-bosun.svg` (a ship's wheel around the 12 keys, drawn by hand for the project), are exceptions: they are GPL-3.0-or-later, like the website and the code, with the SPDX header inside the file.

## What may not be added

- **Existing characters**, even redrawn or "inspired by": if someone looking at the picture names a film, series, game or manga character, it does not belong here. This covers distinctive costumes, helmets, creatures and emblems.
- **Trademarks and logos** of films, series, games, studios or brands, including in file names.
- **Real people**: no likeness of actors, celebrities or anyone else without their consent.
- **Extracts of films, series, trailers or games**, however short.
- Sexual content, and anything depicting a person who could be a minor in a suggestive way.

An instructional screenshot of a third-party settings interface may show its
product names and interface marks solely to identify the control being
documented. Keep its provenance and purpose next to the file; this exception
does not apply to wallpapers, screensavers, branding or promotional art.

Documentary screenshots of Galleon Bosun may likewise show icons of applications
and games discovered on the author's desktop. They illustrate the selector and
are not standalone art assets or endorsements. Keep provenance with the captures;
third-party icon and trademark rights remain with their respective owners.

Styles are free to use: manga, cyberpunk, space western, cinematic lighting. Characters, logos and footage are not.

## Theme file icon

`bosun/icons/theme-file/` (the `.gctheme` icon: PNG sizes and `gctheme.ico`) is built by `tools/theme-icon/build_icons.py` from `tools/theme-icon/source/galleoncore-theme.png`. CC-BY-SA-4.0, author Paul Woisard.

- **Icon (13 November 2026)**: SVG supplied by the owner (`tools/theme-icon/source/galleoncore-theme.svg`, title "GalleonCore themes"): a ship's wheel with a continuous rainbow gradient around three stacked pictures and a brush, derived from the owner's own application icon. Rendered to the 1024 × 1024 master with Chromium. No text, no existing character, mark or logo. Generated with ChatGPT (free version, as the owner put it: the weaker one) from the owner's own Bosun application icon, shared with the request; date: 13 November 2026 (to be corrected by the owner if different). Exact prompt (French, as written by the owner): « est-ce que tu peux t'inspirer de cette icone pour créer une icone des thèmes de GalleonCore dans les systèmes de fichiers de Linux et Windows en svg ? ». Licence: CC-BY-SA-4.0 (default), unless the owner says otherwise. An earlier provisional document-shaped icon, hand drawn for the project, was replaced by it.

## Keys-FX icon

`bosun/icons/key-fx/key_fx_icon.svg` is the icon for the future Keys-FX store (lighting effects for the keyboard). SVG supplied by the owner on 15 November 2026, title "Key FX - effets lumineux": a stylised keyboard of 21 keys with a multicolour light wave and a star, on a dark rounded square. No text, no existing character, mark or logo; the keyboard is a generic drawing, not a picture or a trace of the product. CC-BY-SA-4.0 (default), author Paul Woisard. Since 5 December 2026 it is the icon of `.keys-fx` files: `tools/theme-icon/source/galleoncore-keys-fx.png` is its 1024 × 1024 master (rendered with Chromium, transparent background) and `tools/theme-icon/build_icons.py --keys-fx` makes `bosun/icons/key-fx/keys-fx-<n>.png` and `keys-fx.ico` from it.

`site/effects/OnTheBeach.keys-fx` is a keyboard effect supplied by the owner on 5 December 2026: four SVG textures of a beach (sand, sea, sky; generic shapes, no text, no existing character, mark or logo, no real person) with four keyframes of two seconds. Published on `site/keys-fx.html`. CC-BY-SA-4.0 (default), author Paul Woisard. The four SVGs were generated with ChatGPT (model version and date of generation not recorded) from a prompt supplied by the owner; the prompt and the details are in `site/effects/PROVENANCE.md`.

- **Tool**: ChatGPT (version not recorded). **Date of generation**: not recorded; the file was supplied on 15 November 2026 (to be corrected by the owner if known).
- **Prompt** (French, as given by the owner, who supplied it as the provenance of this icon). It asks for an SVG named `galleoncore-keyfx.svg` with a 256 × 256 `viewBox` and a transparent background; the file kept here has a 512 × 512 `viewBox` and a dark background, so it may come from a later iteration of the request, which is not recorded:

> Crée une icône vectorielle SVG pour la fonctionnalité Key FX du logiciel open source GalleonCore, qui permet de personnaliser les effets d'éclairage RGB d'un clavier mécanique Corsair Galleon 100 SD.
>
> Direction artistique : style moderne, technologique et élégant, inspiré des interfaces gaming haut de gamme. Icône représentant un clavier mécanique stylisé, vu légèrement en perspective. Touches sombres aux contours arrondis, avec un éclairage RGB individuel. Une vague lumineuse multicolore traverse le clavier pour symboliser les effets réactifs à la frappe. Dégradés lumineux allant du cyan au violet, magenta, rouge et orange. Effets de halo néon subtils, sans surcharge visuelle. Composition équilibrée et immédiatement reconnaissable, même en petite taille.
>
> Contraintes techniques : produire un véritable fichier SVG, et non une image PNG intégrée dans un conteneur SVG. Utiliser exclusivement des éléments vectoriels natifs (`path`, `rect`, `circle`, `linearGradient`, `radialGradient`, etc.). Définir un `viewBox="0 0 256 256"`. Prévoir un fond transparent pour une intégration dans les interfaces Linux et Windows. Éviter les textes, les logos de marques et les détails trop fins. Limiter le nombre de chemins. Garantir une bonne lisibilité aux tailles 32 × 32, 64 × 64, 128 × 128 et 256 × 256 pixels. Compatible avec les moteurs de rendu SVG de Qt/QML. Fournir directement le code SVG complet, valide et autonome, prêt à être enregistré sous le nom `galleoncore-keyfx.svg`. L'icône doit évoquer immédiatement trois notions : clavier, éclairage RGB et effets lumineux dynamiques.

- **Review** against the rules above (done when it was filed): no existing character, trademark, real person or footage.

## Home page keyboard picture

`site/hero-keyboard.webp` (1408 × 704) is the background of the home page hero. The twelve clickable keys of `site/index.html` are drawn over the Stream Deck module of this picture. CC-BY-SA-4.0, author Paul Woisard (`REUSE.toml`).

- **Tool**: ChatGPT (image generation, version not recorded). **Date of generation**: 23 December 2026, supplied by the owner the same day.
- **Inputs supplied to the tool, as described by the owner**: a reference photograph of the hardware (not kept in this repository), the GalleonCore media-control icons for the twelve keys, and a wallpaper of a woman on a rooftop at sunset for the module screen. The owner has not yet confirmed which wallpaper file that was (`public/wallpaper/portrait/portrait-01.jpg`, a fictional adult, is the likely one): to be confirmed, and recorded here.
- **Prompt** (English, as given by the owner):

> Ultra-photorealistic commercial product photography of a Corsair Galleon 100 SD mechanical gaming keyboard, faithfully reproducing the supplied hardware reference photograph. Wide horizontal composition, 2:1 aspect ratio. Position the keyboard entirely on the right side of the image, diagonally oriented from the lower left towards the upper right, viewed from an elevated three-quarter perspective. Leave the left 40% of the image completely empty, with a smooth, nearly black charcoal background, suitable for overlaying website text. The physical keyboard must feature: black mechanical keycaps and a premium dark metallic chassis; an integrated Stream Deck module on the right; exactly 12 square LCD buttons arranged in 3 columns and 4 rows; a rectangular LCD screen directly above the 12 buttons; two physical black rotary knobs with metallic edges above the LCD screen. Display the supplied GalleonCore media-control icons on the 12 Stream Deck buttons, using dark golden-yellow backgrounds and dark charcoal symbols. Display the supplied cinematic wallpaper of a woman standing on a rooftop overlooking a city at sunset on the rectangular LCD screen. The mechanical keyboard features a smooth RGB lighting gradient transitioning from golden yellow and amber orange on the left, through red and magenta in the center, to purple and electric blue on the right. Place the keyboard on a seamless matte charcoal studio surface with subtle texture. Create a warm amber-orange halo behind the keyboard, with realistic golden reflections beneath its chassis and subtle purple reflections on the right. Use soft cinematic studio lighting, realistic contact shadows, physically accurate materials, subtle reflections, sharp mechanical details and natural perspective. Color palette: near-black background #121418; charcoal grey #1C1E22; dark graphite #292C31; golden orange #FFB547; warm yellow #FFD166. Premium advertising photography, elegant industrial aesthetic, high contrast, realistic RGB illumination, 4K resolution. No website interface, no text overlay, no navigation bar, no computer monitor, no desk accessories, no cables, no additional objects, no watermark. Preserve the exact physical proportions and layout of the reference keyboard. Do not invent additional keys, screens or rotary knobs. The final image must look like an authentic professional product photograph, not a digital collage or illustration.

- **Review** (23 December 2026, on the delivered file): no readable brand name, logo or text (the legends on the keycaps and the printed strip along the top edge are illegible); the person on the module screen is too small to be recognised and comes from a fictional wallpaper (to be confirmed above); no existing character. The keyboard is an illustration of the product the project supports, not a photograph of the real device: the twelve keys carry no real function. The prompt names the keyboard's maker and model to describe the device; the picture shows no logo.

## Promotional video frames

`site/promo/` holds four transparent PNG overlays for the project's promotional videos (a gold frame and a closing title card, each in 16:9 and 9:16), supplied by the owner on 13 December 2026. Generated with ChatGPT Image Generation; the tool, the date and the exact prompts are in `site/promo/PROVENANCE.md`. CC-BY-SA-4.0 (default), author Paul Woisard. No text other than the project name, its slogan and its address, no existing character, mark or logo, no real person.

## Presentation video

The full presentation video (7 min 36 s, narrated in French, English, Spanish and German, with subtitles) is shown on the website and is hosted outside this repository. Its provenance, the exact Piper voice models, the synthesis settings and texts, the encoding and the blur applied for publication are in [`docs/presentation-video/PROVENANCE.md`](docs/presentation-video/PROVENANCE.md). CC-BY-SA-4.0 (default), author Paul Woisard.

Voice credits (synthetic narration made with Piper): French, SIWIS French Speech Synthesis Database, University of Edinburgh, CC BY 4.0; English, "Jenny (Dioco)"; Spanish, DaveFX, CC0; German, Thorsten-Voice, CC0. Trademarks and third-party material shown in the video remain the property of their owners.

## Where they go

Wallpapers go in [`public/wallpaper/`](public/wallpaper/), one folder per style, with a `PROVENANCE.md` listing each file. That folder is CC-BY-SA-4.0 as a whole.

Screensaver videos go in [`public/Screensavers/`](public/Screensavers/), with a `PROVENANCE.md` (tool, date, exact prompts). Same rules, same licence. A video is checked frame by frame for logos, brands and existing characters before it is added.

## Drawings generated from the project's own data

`bosun/icons/galleon-100-sd-overlay.svg` (the dark layer, with real holes), `bosun/icons/galleon-100-sd-map.svg` (the same over a white light, to look at) and `bosun/qml/KeyboardMapData.js` (what Bosun draws) are **generated** by `tools/keyboard-map/build_map.py` from `docs/protocol/lamps-*.csv` and `data/devices/galleon-100-sd.json`, which are this project's own measurements. They are GPL-3.0-or-later like the script, with the SPDX header written into each file; a test fails when they are out of date. They are **not** taken from, traced over or stylised from a photograph or a render of the product, and carry no logo or brand name: the key legends are those of the standard French layout, drawn by the script. Do not add a picture of the keyboard to the repository, original or "restyled": it would be a derivative of the maker's pictures and would carry their marks. Change the script and its data instead.

## AI-generated assets

- Do not name an existing work, character or artist in the prompt.
- Record the provenance next to the license: the tool, the date, and the prompt.
- Review the result with the rules above: a generated image can still resemble an existing character.

## Screensaver videos

The animated screensaver plays one vertical video over the screen and the keys (see the README). The same rules apply to any clip added to the repository: no existing characters, trademarks, real people or footage, provenance recorded (tool, date, prompt), CC-BY-SA-4.0. A clip generated or animated with an AI service is added only if that service's terms allow publishing it under this license. Your own clip for your own keyboard stays on your computer.

## Your own wallpapers

The settings application lets you import any image or video for your own keyboard. Those files stay on your computer, in `~/.local/share/galleoncore/`, and never go into this repository. What you put on your own keyboard is your responsibility.
