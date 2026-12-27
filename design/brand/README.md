# The Albatross look

Albatross takes its colours from Nordic nature: light pine wood, spruce forest, granite, clear winter nights and the northern lights. The look is calm. Most of a screen is white and light grey, a few dark colours give it weight, and one colour at a time draws the eye.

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

### The six colours

| Name | Colour | What it is for |
|---|---|---|
| Nordic Pine | `#E8C9A8` | Warmth. The logo on dark, soft backgrounds, highlights |
| Aurora Green | `#397B70` | The one thing that draws the eye: what the keyboard or gamepad is on |
| Granite Blue | `#829BB8` | Calm surfaces, the plain background of the home screen |
| Winter Night | `#06283B` | Dark surfaces: the login screen, the logo on light, deep backgrounds |
| Snow Light | `#D5E4E8` | Light, cool surfaces: what is marked, writing on dark |
| Spruce Forest | `#174F43` | What is chosen, and that something went well |

The greys of today stay as they are, and so does the reddish **Lingonberry** (`#9E413A`) for buttons that take something away.

### Which colour on which

Writing has to be easy to read (at least 4.5 to 1), and lines and shapes that matter have to be easy to see (at least 3 to 1).

| On | Writing can be | Only for large shapes | Never |
|---|---|---|---|
| White and light grey | Winter Night (15:1), Spruce Forest (9.4:1), Lingonberry (6.4:1), Aurora Green (5.0:1) | Granite Blue (2.9:1) | Nordic Pine, Snow Light |
| Winter Night | White, Snow Light (11.7:1), Nordic Pine (9.7:1), Granite Blue (5.3:1) | Aurora Green (3.1:1) | Spruce Forest |
| Nordic Pine | Winter Night (9.7:1), Spruce Forest (6.0:1) | | White |
| Aurora Green, Spruce Forest, Lingonberry | White | | Winter Night |

On a dark surface, a ring or writing in green uses the light Aurora, `#7EA9A2` (5.9:1 on Winter Night).

### Soft colours

For backgrounds behind what is chosen or marked, each colour is mixed with white:

| Colour | Soft | Softer |
|---|---|---|
| Nordic Pine | `#F6E9DC` | `#FCF7F2` |
| Aurora Green | `#B0CAC6` | `#E1EBEA` |
| Granite Blue | `#CDD7E3` | `#ECF0F4` |
| Spruce Forest | `#A2B9B4` | `#DCE5E3` |
| Lingonberry | `#D8B3B0` | `#F0E2E1` |

### Colours for telling things apart

Groups on the home screen, categories in On Deck and profile pictures have one of ten colours, with a white symbol on them. All ten are easy to see against white (at least 4 to 1).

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

![Three icons in the Albatross colours](app-icons.svg)

Every icon drawn for Albatross follows one pattern, and stays simple:

- **One colour behind, one in front.** The background is one of the colours on this page, and the symbol is white, or Winter Night on a light background (Nordic Pine, Granite Blue). At most one small part has a third colour, mostly Nordic Pine: the drop of ink, the sun, the filled cell.
- **Simple, filled shapes.** No shadows, shine or fades, and no faces, except for the two apps that are animals: the squid in Squid and the mole in Diggy.
- **Apps** are round (`shell/images/apps/`), since they lie in the round bubbles of the home screen: a circle filling the 64-pixel picture, with the symbol in the middle nine tenths.
- **Topics in Settings** are round in the same way (`shell/images/settings/`).
- **Small symbols** in bars and lists (`editor/`, `glyphs/`, `network/`, `power/`) are dark grey (`#4b4b4b`) or white, with no background.
- Icons beside each other have different colours, so that they can be told apart. Programs that are downloaded, and services such as Google, keep their own icons.

| App | Colour |
|---|---|
| Files | Nordic Pine, folder in Winter Night |
| Documents, Inks | Fjord |
| Photos | Granite Blue, hills in Winter Night |
| Cells | Moss |
| On Deck | Aurora Green |
| Software | Cloudberry |
| Squid | Spruce Forest |
| Emails | Lingonberry |
| Music | Heather |
| Diggy | Pine Bark |
| Settings | Stone |
| Terminal | Dark grey `#222222` |
| Video, Tick Tock | Winter Night |

**Open apps** have a ring of three arcs that turns slowly: Nordic Pine, with a thin Winter Night edge so that it is seen on any picture (`shell/images/open-ring.svg`). It is warm where the ring around what the keyboard or gamepad is on is green, so the two are not taken for each other.

Folders are in the colours of pine wood: `#dcb58c` in front and the darker `#a67f58` behind.

## Shapes

Soft and light, with nothing that costs more to draw:

- **Cards and dialogs** have corners of 18 and a soft shadow, a little below them: Winter Night at 12 %, blurred 16 pixels. The shadow is one picture, `shell/images/shadow.png`, made by `shadow.py`, stretched under each card.
- **Boxes to write in** have corners of 14.
- **Buttons** are wholly round at the ends. The one thing to do is filled in Spruce Forest; the others have a dark grey outline.
- **Colours change** in 200 milliseconds, such as under the pointer.
- **Glass** is the background picture blurred once, never live.

## Pictures

Backgrounds and pictures show the same nature: northern lights, snowy mountains by the sea at night, pine and spruce forest, granite by the water. The first sketch is the model: a clear night with green northern lights over snowy hills by the sea. `shell/images/background-aurora.jpg` is close, but warmer. Pictures are dark and calm enough that the glass on the home screen can be read over them.

## In the interface

The six colours are named in `shell/Theme.qml` (`pine`, `aurora`, `granite`, `night`, `snow`, `forest`, and `auroraLight`), and the roles use them:

| Where | Colour |
|---|---|
| `accent`, what is chosen | Spruce Forest |
| `accentSoft` | `#dce5e3` |
| `focus`, the ring around what the keyboard or gamepad is on | Aurora Green |
| `selection` | Snow Light |
| `mark` | `#f6e9dc` |
| `ok` / `okSoft` | Spruce Forest / `#dce5e3` |
| `danger` / `dangerSoft` | Lingonberry, as before |
| The greys | As before |
| The albatross button | The mark in Nordic Pine on a Winter Night disc, Spruce Forest under the pointer |
| The circle around it, the progress circle and the update bar | Winter Night |
| The circle closing while the button is held, and the bar in the strip of other programs | Aurora Green |
| The login screen | Winter Night, with the whole logo |
| The foot of the circle on the home screen | Winter Night, with the mark in Nordic Pine in the middle |
| The home screen without a picture | Granite Blue |
| The ten colours for groups, categories and profile pictures, and the parts of the disk in Settings | The colours for telling things apart, above |

Chosen (dark green fill) and highlighted (a thick ring in a lighter green) are told apart by the shape as well as the colour, as before. Groups and profile pictures that were given a colour before keep it.

## Making the files again

The pictures here, and the logo in `shell/images` (`bird.svg`, `logo.svg`, `watermark.svg`), are made by `make.py` from the shapes and colours written in it, and from `shell/fonts/Poppins-Regular.ttf`. It needs fontTools (`pip install fonttools`):

    python3 design/brand/make.py

The shadow needs only Python:

    python3 design/brand/shadow.py
