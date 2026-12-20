# Flight Radar

A jet engine for your desk with a radar in the middle of its fan. It shows the real planes flying over you right now, and the tiny A380 on top lights up when a real one comes by.

![Flight Radar](docs/images/render-front.png)

<img src="docs/images/radar.gif" width="300" alt="The radar line going round and lighting up planes">

This is day 2 of my challenge to make one gadget a day until the 31st of December.

*The pictures are computer renders, and the flights in them are made up. I haven't built it yet. Real photos are coming once the parts arrive.*

## What it does

- Planes light up when the green line passes them, like on a real radar.
- **Turn the knob** on the side to zoom: 10, 20, 40 or 80 km around you.
- **Press the knob** to see the nearest plane: its airline, where it's going, how high and how fast it is. Turn the knob for the next plane and press to go back.
- It draws the coast and the airports, so you can see where everything is.

| 20 km | 40 km | 80 km |
|---|---|---|
| ![20 km](docs/images/screen-close.png) | ![40 km](docs/images/screen-radar.png) | ![80 km](docs/images/screen-far.png) |
| **One plane** | **A380!** | **The A380's page** |
| ![plane info](docs/images/screen-info.png) | ![A380 alert](docs/images/screen-a380.png) | ![A380 info](docs/images/screen-a380-info.png) |

## The plane on top

| Light | What it means |
|---|---|
| Off | Nothing is close |
| Soft green | A plane is less than 5 km away |
| **Gold, pulsing** | **An A380 is less than 15 km away.** The screen also says so |
| Red, blinking | A plane nearby has an emergency |

![The plane glows gold](docs/images/render-a380.png)

## Try it without hardware

The simulator runs the same code as the gadget.

- **Made-up flights:** download this repo and open `simulator/index.html`. Click **Send an A380 over** to see the alert.
- **Real flights, right now:** run `python tools/live.py` and open http://localhost:8129. For another place, add its position: `python tools/live.py 51.47 -0.45`.

## Parts

| # | Part | Needed | AED | USD | Link |
|---|------|--------|-----|-----|------|
| 1 | ESP32 board, WROOM-32, 30 pins, USB-C, pins soldered | 1 | 17.59 | $4.79 | [AliExpress](https://www.aliexpress.com/item/1005006863895185.html) |
| 2 | 1.28&quot; round screen, GC9A01, 240x240, SPI, 7 pins | 1 | 24.44 | $6.65 | [AliExpress](https://www.aliexpress.com/item/1005004360047964.html) |
| 3 | Rotary encoder KY-040 | 1 | 7.53 | $2.05 | [AliExpress](https://www.aliexpress.com/item/1005012374134834.html) |
| 4 | RGB light module KY-016, 4 pins | 1 | 3.10 | $0.84 | [search](https://www.aliexpress.com/w/wholesale-KY-016-RGB-LED-module.html) |
| 5 | Jumper wires, female to female, 20 cm | 16 (pack of 40) | 9.80 | $2.67 | [AliExpress](https://www.aliexpress.com/item/1005009533903770.html) |
| 6 | M3 x 6 mm self-tapping screws | 6 (pack of 50) | 8.19 | $2.23 | [AliExpress](https://www.aliexpress.com/item/1005009385119995.html) |
| 7 | USB-A to USB-C data cable, 1 m | 1 | 16.80 | $4.57 | [AliExpress](https://www.aliexpress.com/item/1005006167565080.html) |
| 8 | 3D-printed engine, plane, stand and knob (9 pieces) | 1 | 43.70* | $11.90* | [case files](https://github.com/Saigamer007pro/Flight-Radar/tree/main/hardware/stl) |
| 9 | Shipping | 1 | 55.09* | $15.00* |  |
| | **Total** | | **186.24** | **$50.70** | |

The prices are from my AliExpress cart in December 2026. The two with a * are estimates: the print is 238 g at $50 per kg. Notes on which option to pick are in [BOM.csv](BOM.csv).

You also need a 3D printer, a small screwdriver, a hot glue gun, a white paint pen for the runway lines and any USB phone charger. **No soldering**, if the boards come with their pins already on.

## Wiring

![Wiring](docs/images/wiring.svg)

## Build it

![All the parts](docs/images/render-exploded.png)

1. **Measure first.** Sellers make these boards in slightly different sizes. If yours are different, change the numbers at the top of `hardware/case.py` and run it again.
2. **Print** the nine files in `hardware/stl`. They're already the right way round. The plane may need a little support under its nose and tail, and the engine under its cup.

   | Piece | Colour |
   |---|---|
   | `engine`, `back` | Dark blue |
   | `lip`, `fan` | Silver |
   | `screen_holder`, `runway` | Black |
   | `plane`, `stand` | White, so the light shines through |
   | `knob` | Orange |

3. **Test on the table.** Connect everything with the 16 wires, put the code on (see below) and check that it all works before you put it in the engine.
4. **Outside:** glue the lip onto the front of the engine. Screw the runway on from below with 2 screws, and colour in its lines with the paint pen.
5. **Screen:** put the glass in the hole of the screen holder with the pins pointing up, and hold the blue board with a few drops of hot glue. Connect its wires.
6. **Fan:** slide the fan into the engine from the back, blades first and with its flat side towards the knob hole. Then push the screen holder in behind it the same way.
7. **Knob:** push it through the hole in the side from inside, with its pins pointing up. Tighten its nut from outside and put the orange knob on.
8. **Light:** push the LED up into the hole in the top, so its board hangs down with the pins at the bottom. Hold the top edge of the board with hot glue. Its GND pin is marked - on some boards.
9. **ESP32:** click it between the two arms on the back, pins up, with the USB side at the opening.
10. Connect the last wires and close the back with 4 screws. They also hold the fan and the screen in place.
11. Push the stand into the cup on top and put the plane on it. You can turn the plane any way you like.

![Inside](docs/images/render-inside.png)

## Put the code on it

1. Install [VS Code](https://code.visualstudio.com) and its PlatformIO extension, and open this folder.
2. Copy `src/MySettings.example.h`, name the copy `MySettings.h`, and put in your Wi-Fi name, your password and your position. Git ignores that file, so it stays on your computer.
3. Plug in the ESP32 and click **Upload**.

It needs 2.4 GHz Wi-Fi, because the ESP32 can't use 5 GHz. If you don't live near Dubai, run `python tools/gen_map.py` with your position to get your own coast.

## If something is wrong

| Problem | Try this |
|---|---|
| NO WIFI | Check the name and password, and that it's 2.4 GHz |
| NO FLIGHT DATA | Wait a minute. If it stays, check that your internet works |
| The picture is the wrong way up | Change `TFT_ROTATION` in `src/config.h` |
| One click of the knob does nothing | Set `KNOB_STEP` to 2 in `src/config.h` |
| The knob turns the wrong way | Swap the CLK and DT wires |
| The light has the wrong colours | Swap the R, G and B wires |

## What's in this repo

| Folder | What's inside |
|---|---|
| `src/` | The code |
| `hardware/` | `case.py` (the CAD source, in CadQuery), STL files to print and STEP files, including the full assembly |
| `simulator/` | The simulator |
| `test/` | Checks for the code. Run them with `python tools/build_sim.py --test` |
| `tools/` | Scripts that make the map, pictures, wiring drawing and simulator |
| [`BOM.csv`](BOM.csv) | The parts list |
| [`JOURNAL.md`](JOURNAL.md) | How day 2 went |

## Good to know

- Planes send out their own position by radio, and volunteers around the world pick it up. Some planes, like military ones, don't show up.
- Where a flight is going is looked up by its number, so now and then it's wrong.
- This is for fun. Don't use it for real flying.

## Credits

- Flight data: [adsb.fi](https://adsb.fi), free for personal use only, so don't sell this or use it in a business.
- Routes: [adsbdb.com](https://www.adsbdb.com)
- Coastline: [Natural Earth](https://www.naturalearthdata.com)
- Screen library: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
