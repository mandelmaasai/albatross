# The Albatross look

Albatross takes its colours from the Nordic forest: deep green, lichen, sand and light wood. The look is warm and calm. Most of a screen is warm white, the bar at the top of each app is dark green, and one colour at a time draws the eye.

The model is the developer's design specification, [`../visual-spec.png`](../visual-spec.png). Its name on that picture is misspelled, and its logo, typeface and desktop are not used: the logo below stays, the type is Poppins, and the home screen is the ring.

The interface follows it: see [In the interface](#in-the-interface).

## The logo

![The logo on Winter Night](logo-on-dark.svg)

![The logo on light grey](logo-on-light.svg)

The mark is a circle cut in two by a wave. The lower part ends in a wing tip: the albatross gliding over the sea. Next to it, "albatross" is in Poppins Regular, all small letters. In the files the letters are drawn as shapes, so they look the same without the font.

| File | Use |
|---|---|
| `logo-on-dark.svg` | The whole logo on Winter Night or a dark picture: the mark in Nordic Pine, "albatross" in Snow Light. The login screen has it (`shell/images/logo.svg`) |
| `logo-on-light.svg` | The whole logo on white or light grey, in Winter Night. The windows that ask for a password have it (`shell/images/logo-light.svg`) |
| `mark-pine.svg` | The mark alone on dark. The first choice. The albatross button has it (`shell/images/bird.svg`) on a Winter Night disc |
| `mark-aurora.svg` | On dark, large: login, the start of the system |
| `mark-granite.svg` | On dark, large, when the picture behind is green |
| `mark-snow.svg` | On dark, small: where Nordic Pine is too weak |
| `mark-night.svg` | On light. The first choice there |
| `mark-forest.svg` | On light, next to green things |

<p>
<img src="mark-pine.svg" width="64" alt="Nordic Pine">
<img src="mark-aurora.svg" width="64" alt="Aurora">
<img src="mark-granite.svg" width="64" alt="Granite">
<img src="mark-snow.svg" width="64" alt="Snow Light">
<img src="mark-night.svg" width="64" alt="Winter Night">
<img src="mark-forest.svg" width="64" alt="Spruce Forest">
</p>

Rules:

- Keep free space around the logo of at least a quarter of the circle's width.
- The mark is at least 24 pixels wide, the whole logo at least 160.
- The film on the login screen has the Winter Night mark (`shell/images/watermark.svg`) at half strength in its upper left corner, as a watermark.
- Do not stretch, turn, outline or shade it, and do not put it in a box.
- Only the Aurora and Granite marks have a soft fade, from light at the top to the full colour at the bottom. Below 48 pixels, use a flat mark.
- The wood and stone surfaces in the first sketch are for printed and large pictures only. The interface uses flat colours: they cost nothing to draw.

## Colours

![The colours](palette.svg)

### The colours

| Name | Colour | What it is for |
|---|---|---|
| Forest | `#2E5D4B` | The bar at the top of every app, what is chosen, and that something went well |
| Fir | `#3F7A63` | Calm green surfaces, and the albatross under the pointer. The design calls it Pine; Nordic Pine is the logo's |
| Action | `#2E7D61` | What is pressed to go on, such as Create, and the ring around what the keyboard or gamepad is on |
| Mint | `#A7D6C1` | What is chosen in a list, chosen text, and the ring on a dark surface |
| Lichen | `#8BAA8F` | Large surfaces only: the home screen without a picture. The design calls it Moss; Moss is one of the ten colours |
| Sand | `#E7DDC8` | Warm, soft surfaces |
| Wood | `#D8B794` | Warmth, as in the folder of Files and folders |

**Lingonberry red** `#C23B3B` is for buttons that take something away, and a darker **amber** `#A15C07` for what is between good and bad, such as a fair password. The design's orange `#D97706` is too light for writing (3.2 to 1). The design's blue is not used: nothing in Albatross needs it yet.

The logo keeps its own two colours, **Nordic Pine** `#E8C9A8` and **Winter Night** `#06283B`. Winter Night is also the login and lock screens, which have the logo on them.

### Surfaces, lines and writing

| Role | Colour |
|---|---|
| `page`, what an app lies on | `#F8F6F2` |
| `panel`, cards, dialogs and boxes | `#FFFFFF` |
| `hover`, behind what the pointer is on | `#F0ECE6` |
| `line`, borders | `#D9D2C6` |
| `edge`, around small buttons | `#C2B9AB` |
| `muted`, secondary writing | `#5E6862` |
| `label` | `#46504A` |
| `button`, the outline of a button | `#4A524D` |
| `text` | `#1F2A24` |

### Which colour on which

Writing has to be easy to read (at least 4.5 to 1), and lines and shapes that matter have to be easy to see (at least 3 to 1).

| On | Writing can be | Only for large shapes | Never |
|---|---|---|---|
| White and the page | Text (13.8:1), Forest (7.0:1), muted (5.4:1), Lingonberry (4.9:1), Fir (4.7:1), Action (4.6:1), amber (4.8:1) | Lichen, Mint | Sand, Wood |
| Forest, the bar | White (7.5:1), Mint (4.7:1) | | Action, Fir |
| Mint | Text (9.2:1), Forest (4.7:1) | | White |
| Action, Fir, Forest, Lingonberry | White | | Text |

The ring around what the keyboard or gamepad is on is Action on light surfaces and Mint on dark ones. The design's Mint alone would be too faint on light (1.5 to 1).

### Soft colours

Behind what is chosen or marked:

| Use | Colour |
|---|---|
| `accentSoft`, `okSoft`: chosen, done | `#DCEDE5` |
| `dangerSoft` | `#FBEDEB` |
| `mark`, a marked cell | `#F3EDE1` |
| `selection`, chosen text and rows | Mint `#A7D6C1` |

### Colours for telling things apart

Groups on the home screen, categories in On Deck and profile pictures have one of ten colours, with a white symbol on them. All ten are easy to see against white (at least 4 to 1). They are kept as they were, so that nobody loses a choice.

| Lingonberry | Cloudberry | Pine Bark | Moss | Spruce Forest | Aurora Green | Fjord | Winter Night | Heather | Stone |
|---|---|---|---|---|---|---|---|---|---|
| `#9E413A` | `#B8692A` | `#8C6A48` | `#5B7536` | `#174F43` | `#397B70` | `#466B8F` | `#06283B` | `#7B5A8E` | `#5B6475` |

## Type

Poppins, which is already built into Albatross (`shell/fonts`):

- Regular (400) for all writing, and for the logo.
- Medium (500) for headings and buttons.
- Bold (700) only for numbers or words that must stand out, and seldom.

Writing is in sentence case: "Put back", not "Put Back". The logo is the only place with only small letters.

## Icons

![The app icons](app-icons-sheet.png)

**The apps of Albatross** have the developer's icons: a symbol with depth and soft light, on a round, light green bubble. `app-icons.py` cuts them out of `app-icons-sheet.png` as round pictures of 128 pixels (`shell/images/apps/`): Files and folders, Inks, Cells, Emails, On Deck and Squid. On Deck's icon, stacked cards with a tick on a pine green bubble, was drawn later on its own, so it is cut from `ondeck-icon.png` instead of from the sheet. They are pictures, drawn once, so the shine costs nothing on an old computer. The clock is not a picture: the home screen draws a Forest disc with the time in white.

**Apps** has a shopping bag in light wood with the Albatross mark in deep blue, on a light green bubble (`apps-icon.png`), cut out in the same way as On Deck's. It replaces a bag without a bubble that looked too much like an old phone maker's logo.

The apps without a new icon yet keep their old ones: Web, Terminal and the rest.

Everything else stays simple and flat:

- **One colour behind, one in front.** The background is one of the colours on this page, and the symbol is white, or dark on a light background. At most one small part has a third colour.
- **Topics in Settings** are round (`shell/images/settings/`).
- **Small symbols** in bars and lists (`editor/`, `glyphs/`, `network/`, `power/`) are dark grey or white, with no background.
- Programs that are downloaded, and services such as Google, keep their own icons.

**Open apps** have a ring of three arcs that turns slowly: Nordic Pine, with a thin Winter Night edge so that it is seen on any picture (`shell/images/open-ring.svg`). It is warm where the ring around what the keyboard or gamepad is on is green, so the two are not taken for each other.

Folders are in the colours of pine wood: `#dcb58c` in front and the darker `#a67f58` behind.

## Shapes

Soft and light, with nothing that costs more to draw:

- **Cards and dialogs** have corners of 18 and a soft shadow, a little below them: Winter Night at 12 %, blurred 16 pixels. The shadow is one picture, `shell/images/shadow.png`, made by `shadow.py`, stretched under each card.
- **Boxes to write in** have corners of 14.
- **Buttons** are wholly round at the ends. The one thing to do is filled in Forest; the others have a dark grey outline.
- **The bar at the top** of every app is Forest, with white writing. Its buttons are white on it. When an app has two rows, only the first is dark.
- **Spacing** follows steps of 8: 8, 16, 24, 32 and 48 pixels.
- **Colours change** in 200 milliseconds, such as under the pointer.
- **Glass** is the background picture blurred once, never live.

## Pictures

Backgrounds and pictures show the same nature: northern lights, snowy mountains by the sea at night, pine and spruce forest, granite by the water. The first sketch is the model: a clear night with green northern lights over snowy hills by the sea. `shell/images/background-aurora.jpg` is close, but warmer. Pictures are dark and calm enough that the glass on the home screen can be read over them.

## In the interface

The colours are named in `shell/Theme.qml` (`forest`, `fir`, `action`, `mint`, `lichen`, `sand`, `wood`, and the logo's `pine` and `night`), and the roles use them:

| Where | Colour |
|---|---|
| `bar`, the top of every app and the strip above other programs | Forest, writing white |
| `accent`, what is chosen | Forest |
| `focus`, the ring around what the keyboard or gamepad is on | Action; `focusOnDark` Mint |
| `selection` | Mint |
| `ok` / `okSoft` | Forest / `#dcede5` |
| `danger` / `dangerSoft` | Lingonberry red `#c23b3b` / `#fbedeb` |
| `caution` | Amber `#a15c07` |
| The albatross button | The mark in Nordic Pine on a Winter Night disc, Fir under the pointer, a Mint ring when the keyboard is on it |
| The circle around it | Winter Night, closed by Action while it is held |
| The progress circle, the update bar and the volume handle | Forest |
| The login and lock screens, the foot of the circle on the home screen | Winter Night, with the logo |
| The bubbles on the home screen | Light green glass, white when highlighted |
| The home screen without a picture | Lichen |
| The ten colours for groups, categories and profile pictures, and the parts of the disk in Settings | The colours for telling things apart, above |

Chosen (dark green fill) and highlighted (a thick ring in a lighter green) are told apart by the shape as well as the colour, as before. Groups and profile pictures that were given a colour before keep it.

## Making the files again

The pictures here, and the logo in `shell/images` (`bird.svg`, `logo.svg`, `watermark.svg`), are made by `make.py` from the shapes and colours written in it, and from `shell/fonts/Poppins-Regular.ttf`. It needs fontTools (`pip install fonttools`):

    python3 design/brand/make.py

The shadow and the app icons need only Python:

    python3 design/brand/shadow.py
    python3 design/brand/app-icons.py

Without fontTools, the palette can be drawn alone by running the part of `make.py` that starts at "The palette".
