---
title: "Flight Radar"
author: "Saikrish"
description: "A jet engine for your desk that shows the real planes flying over you, with an A380 on top that lights up"
created_at: "2026-12-20"
---

# December 20: Day 2, the flight radar

## Brainstorming

This is day 2 of my challenge: one gadget a day until the 31st of December. Yesterday was the electronic ID card.

Today was about designing it: the code, the simulator, the 3D model, the wiring plan and the parts list. I haven't ordered or built it yet.

### Choosing the idea

There were five ideas to pick from:

| Idea | What it would do |
|---|---|
| Flight radar | Show the real planes flying over Dubai |
| Macro pad | Keys and a knob for my computer |
| Desk dice | A cube you shake to roll |
| Mini arcade | A tiny arcade machine with a joystick |
| Sand clock | Pixel sand that falls when you flip it |

I picked the flight radar because I love planes and I'm interested in aviation. It's also really cool to have one here, because Dubai has a lot of planes.

### My twist

There are lots of flight radars already, so this one has a tiny plane on top that lights up. When a real A380 comes close, it glows gold and the screen says "A380!".

### Sketches

I drew how the design changed in my planner. The arrows show the order:

1. A box with the round radar on the left and a button on the right.
2. A thinner one on a stand.
3. A box again, with a radar on top and a stand behind it.
4. The engine turbine, with the screen in the middle, the knob on the side and a foot under it. Then I added a plane on top.

The fourth one is the one I went with.

![My sketches, from a box to the jet engine](docs/images/journal/sketches.jpg)

## Hardware decisions

- Board: a normal ESP32 with 30 pins. It has Wi-Fi, it's cheap, and it has enough pins for everything.
- Screen: a 1.28 inch round one, 240 x 240. Radars are round, so a square one would look wrong.
- Knob: it turns and it can be pressed, so I don't need any buttons.
- Light: a small module that can make any colour. It goes inside the plane.
- Power: a USB cable. It stays on a desk, so it doesn't need a battery. The battery was the most expensive part yesterday.

I also wanted no soldering this time. Everything connects with 16 jumper wires.

| Part | ESP32 pins |
|---|---|
| Screen | 3V3, GND, 18, 23, 16, 5, 17 |
| Knob | 27, 26, 25, 33, 32 |
| Light | GND, 13, 12, 14 |

The board has only one 3V3 pin and two GND pins, and that isn't enough for three parts. The knob needs very little power, so two normal pins work as its + and GND.

![Wiring diagram](docs/images/wiring.svg)

## Where the planes come from

Planes send out their own position by radio. Volunteers around the world pick it up and share it online. The gadget asks a free website called adsb.fi every 10 seconds which planes are within about 80 km.

In the first test there were 25 planes around Dubai, and some of them were A380s.

For every plane it gets the flight number, the type, the height, the speed and the direction. A second website, adsbdb, says where the flight is going. That isn't always right, because it only looks up the flight number.

## Making the radar

- A green line goes round once every 4 seconds. Planes light up when it passes them and then slowly fade, like on a real radar.
- The positions only arrive every 10 seconds, so the code works out where each plane has moved to in between.
- Turning the knob zooms: 10, 20, 40 or 80 km.
- Pressing the knob shows the nearest plane, with its airline, route, height and speed. Turning it goes to the next plane.
- The coast and the airports are drawn on it too, so you can see where you are.
- If two names would cover each other, one of them is left out.

![The radar line going round](docs/images/radar.gif)

| The radar | One plane | A380! |
|---|---|---|
| ![radar](docs/images/screen-radar.png) | ![one plane](docs/images/screen-info.png) | ![A380 alert](docs/images/screen-a380.png) |

The plane on top has four states:

- Off: nothing is close.
- Soft green: a plane is less than 5 km away.
- Gold and pulsing: an A380 is less than 15 km away.
- Red and blinking: a plane nearby has an emergency.

## The first version

The first case was a green box with a round hole for the screen and the knob on the front. Everything worked in the simulator, but I thought it looked ugly. It was just a normal box, and I wanted something more unique.

![The first version, a green box](docs/images/journal/first-version.png)

## The second version

So now it's a jet engine:

- The screen is in the middle of the fan, with 22 blades around it.
- The front edge is silver and the body is dark blue.
- The A380 stands on top, so it's a little plane on a big engine.
- The knob sticks out of the side, like the one on a watch.
- The foot is a piece of runway with white lines.
- The back has slots like a turbine, and they also let the heat out.

![The jet engine from the front](docs/images/render-front.png)

![The plane glowing gold](docs/images/render-a380.png)

## The 3D model

The model is made in Python with a library called CadQuery, like yesterday. It prints in 9 pieces and 5 colours. If every piece was solid it would be 238 g, but prints are mostly hollow, so it should need less.

- The engine is a tube, and everything goes in from the back.
- The fan slides in first. The holder for the screen goes behind it and has four long posts.
- Four screws through the back pull on those posts. They hold the fan, the screen and the back together.
- The ESP32 clicks between two arms on the back, with its USB port at an opening.
- Two more screws hold the runway on from below.
- The plane stands on a hollow tube, so the light shines up into it.

![All the parts pulled apart](docs/images/render-exploded.png)

![Inside the engine](docs/images/render-inside.png)

## Problems

- The picture didn't fit in the ESP32's memory. It was about 6 KB too much, so it had to move to a different part of the memory.
- Another flight website refused to send anything. adsb.fi worked straight away.
- Browsers aren't allowed to read adsb.fi directly, so the simulator needs a small helper program to show real planes.
- The bottom of the engine's stand poked out through the front, right in the middle of the fan.
- The screws for the stand were inside the engine, where no screwdriver could reach them. Now they go in from below.
- The fan and the screen holder were 85 mm wide, but the opening at the back was only 81 mm, so nobody could have put it together. The opening is bigger now, and the two parts have cut-outs so they slide past the knob and the screws.
- The light I picked points sideways on its board, so the board stands upright inside the engine now.
- One of the light modules I was going to buy doesn't exist any more, so I had to find another one.
- Every shop makes these boards in slightly different sizes, and I couldn't find the exact size of the screen. I have to measure it before I print.

## Testing

None of this has run on real parts yet. These are the checks so far:

- The code compiles with no errors.
- All 29 automatic checks pass. One of them throws ten minutes of made-up planes at it to see if anything breaks.
- A check found no overlapping parts in the 3D model. Another one slides the fan and the screen holder in from the back, to make sure they don't get stuck.
- The simulator runs the same code as the gadget. It showed real planes over Dubai, like an Air France flight that had just taken off for Paris.

## Cost

| What | Price |
|---|---|
| Parts from AliExpress | $23.80 |
| 3D printing, 238 g at $50 per kg | $11.90 |
| Shipping (estimate) | $15.00 |
| **Total** | **$50.70** (AED 186.24) |

The screen is the most expensive part, at $6.65.

## What's next

- Order the parts.
- Measure the screen and the knob, and change the model if they're different.
- Connect everything on the table and test it.
- Print the engine and see if it fits.
- Check that the light really shines through the plane.

**Total time spent: around 6 hours**
