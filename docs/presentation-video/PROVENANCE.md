<!-- SPDX-FileCopyrightText: 2026 Paul Woisard -->
<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

# Provenance of the multilingual presentation video

The full presentation video of GalleonCore (7 min 36 s, narrated in French, English, Spanish and German, with subtitles) is shown on [galleoncore.xyz](https://galleoncore.xyz/#previews). The video files are **not** stored in this repository: they are served from the project's Cloudflare R2 bucket (see [Publication](#publication)). This file records how they were made, with which tools and voices, and what was changed afterwards.

Licence of the video, its subtitles and the narration texts: CC-BY-SA-4.0 (default of [`ASSETS.md`](../../ASSETS.md)), author Paul Woisard. The synthetic voices carry the credits below.

## Production of the master (18 to 19 December 2026)

Storyboard and footage: Paul Woisard. Writing assistance, translation, editing and simulation: OpenAI Codex (ChatGPT), working from the owner's storyboard, the user guide and the project's navy-and-gold maritime artwork (see [`site/promo/PROVENANCE.md`](../../site/promo/PROVENANCE.md)). The video was assembled with Python and FFmpeg scripts from project resources, documentation captures and real footage, with animations and photographic simulations; it was **not** generated in one piece from a video prompt.

Consolidated creation brief, as given (French; it gathers the successive requests for creation and correction):

> Créer une vidéo de présentation de GalleonCore et expliquer son fonctionnement sous Linux et Windows. Reprendre le storyboard fourni par Paul Woisard, le guide utilisateur et la charte graphique maritime bleu nuit et or. Utiliser les prises de vue du Corsair Galleon 100 SD, le masque d'occlusion photographique et les interfaces Bosun rendues à partir du projet QML. Illustrer la personnalisation des douze touches LCD, de l'écran, des deux molettes et de l'éclairage RGB, avec des changements synchronisés entre Bosun et le clavier simulé. Présenter les thèmes, les fonds d'écran, les commandes multimédias, le mode jeu, les widgets, la veille vidéo, les effets RGB et la confidentialité. Fournir une image commune en 1920 × 1080 à 60 images par seconde et quatre narrations en français, anglais, espagnol et allemand, avec les sous-titres séparés. Utiliser des voix Piper locales au débit naturel, sans accélération. Adapter chaque plan à la narration la plus longue et conserver au moins deux secondes après la parole. Mixer les narrations avec une musique instrumentale originale et conserver la charte graphique.

Visual and audio resources:
- Storyboard and footage by Paul Woisard; frame and closing card from the project artwork; project resources and the user guide ([repository](https://github.com/Paullux/GalleonCore), [guide](https://galleoncore.xyz/guide)).
- A photographic occlusion mask (version 4) supplied by Paul Woisard places the RGB colours, the LCD screen, the dials and their rings. The Bosun interfaces come from the QML engine and from the guide captures. The synchronised changes between Bosun and the keyboard are a **simulation** that illustrates the features; excerpts of real footage complete the presentation.
- Instrumental music: original, synthesised locally with Python and NumPy from synthetic signals; mixed with FFmpeg.
- Trademarks and third-party resources remain the property of their owners.

## Synthetic voices (Piper)

The four narrations were synthesised locally with **Piper TTS 1.9.2** from the storyboard texts, translated and adapted by OpenAI Codex. Piper receives the text of each segment directly; the delivery comes from the voice model and the synthesis settings.

| Language | Exact model | Dataset and licence, from the model card | Credit to give |
| --- | --- | --- | --- |
| French | [`fr_FR-siwis-medium`](https://huggingface.co/rhasspy/piper-voices/tree/main/fr/fr_FR/siwis/medium) | [SIWIS French Speech Synthesis Database](https://datashare.is.ed.ac.uk/handle/10283/2353), **CC BY 4.0** | Attribution required: SIWIS database, University of Edinburgh |
| English | [`en_GB-jenny_dioco-medium`](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_GB/jenny_dioco/medium) | [Jenny (Dioco)](https://github.com/dioco-group/jenny-tts-dataset); the dataset licence (read on 19 December 2026) permits commercial use and asks that the voice be called "Jenny", and where practical "Jenny (Dioco)" | "Jenny (Dioco)" |
| Spanish | [`es_ES-davefx-medium`](https://huggingface.co/rhasspy/piper-voices/tree/main/es/es_ES/davefx/medium) | DaveFX, [voice datasets](https://github.com/OHF-Voice/voice-datasets), CC0 | none required |
| German | [`de_DE-thorsten-high`](https://huggingface.co/rhasspy/piper-voices/tree/main/de/de_DE/thorsten/high) | [Thorsten-Voice](https://github.com/thorstenMueller/Thorsten-Voice), CC0 | none required (courtesy credit given) |

Settings applied to the four models:

```python
SynthesisConfig(
    length_scale=1.12,
    sentence_silence=0.28,
    normalize_audio=True,
)
```

`length_scale=1.12` slows the phonetic rate slightly compared with the reference value 1.0. The models produce 22,050 Hz audio; the voices were converted to 48 kHz and mixed in stereo with the music. The video has 50 shots and a common duration of 456 seconds. The timing of the four tracks and of the subtitles follows the duration actually synthesised for each segment.

Exact texts sent to Piper, in editing order, with the pronunciation adjustments needed for synthesis:

| Language | Text | JSON |
| --- | --- | --- |
| French | [prompts-piper-fr.txt](prompts-piper-fr.txt) | [prompts-piper-fr.json](prompts-piper-fr.json) |
| English | [prompts-piper-en.txt](prompts-piper-en.txt) | [prompts-piper-en.json](prompts-piper-en.json) |
| Spanish | [prompts-piper-es.txt](prompts-piper-es.txt) | [prompts-piper-es.json](prompts-piper-es.json) |
| German | [prompts-piper-de.txt](prompts-piper-de.txt) | [prompts-piper-de.json](prompts-piper-de.json) |

The subtitle files follow the same segments (62 English, 71 French, 73 German and 69 Spanish cues).

## Changes made for publication (19 December 2026)

Done with Claude Code (Anthropic), at the owner's request, from the French 1080p60 master and the four 48 kHz narration mixes:

1. **Blur of a game's title and character.** In the three shots of the "Gaming mode" card (about 16 to 24 s, 222 to 233 s and 244 to 250.6 s), the footage of the module shows the title of a commercial game and a character's head on the screen. Both are blurred. The frames-per-second counter and the CPU and GPU gauges are left readable. The footage is handheld, so the position of the blurred areas follows the screen frame by frame (feature matching and a homography with OpenCV). The card's caption text still names the game.
2. **Encoding.** One shared H.264 video (1920 × 1080, 30 images per second, CRF 22, preset slow, no audio), then one MP4 per language with the narration mix encoded as AAC at 128 kbit/s, `faststart`.
3. **Subtitles.** The four SubRip files from the master were converted to WebVTT (header and decimal separator only; the text and timing are unchanged).
4. **Site player.** [`site/index.html`](../../site/index.html) plays the file matching the site language, with the matching subtitle track.

SHA-256 of the published files, checked against the bucket on 19 December 2026:

| File | SHA-256 |
| --- | --- |
| `GalleonCore-fr.mp4` | `fa7432b44b1002d449ee2722f5755cf3b7cec39356cb100f02174ffccc6a4f22` |
| `GalleonCore-en.mp4` | `275422127fb14e50bede076df71701092ff27da4131e3bda4aec73962c105d3e` |
| `GalleonCore-es.mp4` | `6034976a999d85c92a5625d52ac6be48ed574a49447ab80ebdfc2575b369ee7a` |
| `GalleonCore-de.mp4` | `7aa07e8f63705253880c987bf9218fe2e275251bf30f3fe33689558f460c424d` |

## Publication

The MP4 and WebVTT files are public-read objects of the project's Cloudflare R2 bucket, with a CORS rule for `galleoncore.xyz`. The address is a single constant (`data-media-base`) in `site/index.html`. Cloudflare may process ordinary request data when a visitor plays the video; see the [privacy policy](https://galleoncore.xyz/privacy).

Any later re-edit or re-encode of the published files must be recorded here.
