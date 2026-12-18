# Game pads

`src/os/devices/pads` turns what game controllers send into one model, reads XInput pads from the system, and `src/os/devices/hid` reads the USB HID report descriptors that describe controllers Lathe has no table for. This page covers the model, the report readers and the pad hub.

## The model

Every controller, whatever it is, becomes an `os::pad_state` and an `os::pad_info`.

| Field | Holds |
| --- | --- |
| `buttons` | One bit per `pad_button`: the four face buttons by position (`SOUTH`, `EAST`, `WEST`, `NORTH`, so the bottom one is `SOUTH` on every brand), shoulders, triggers as buttons, `SELECT`, `START`, `HOME`, stick clicks, the d-pad, `TOUCHPAD`, `SHARE`, `MUTE`, four paddles and 32 extra buttons for devices with more |
| `axes` | Sticks from -1 to 1 with +Y up, triggers from 0 to 1, and wheel and flight axes (`STEER`, `THROTTLE`, `BRAKE`, `CLUTCH`, `TWIST`, `SLIDER`) |
| `touches` | Two touch pad points in 0 to 1 from the top-left, with an id per finger |
| `gyro`, `acceleration` | Radians per second and meters per second squared, in the controller's frame |
| `battery`, `charging` | 0 to 1, or -1 when unknown |

`pad_info` holds the id, name, vendor and product, the kind (gamepad, wheel, flight stick, arcade stick, dance pad, guitar, drums), the family, the link (wired or wireless) and feature bits (`PAD_FEATURE_RUMBLE`, `MOTION`, `TOUCHPAD`, `LIGHT`, `PLAYER_LIGHTS`, `TRIGGER_EFFECTS`, `PADDLES`, `BATTERY`, `FORCE`, `MUTE_LIGHT`).

Helpers: `pad_held`, `pad_value`, `pad_press`, `pad_move`, `pad_hat_press` and `pad_hat_direction` for eight-way hats, `pad_stick` and `pad_fraction` to scale raw ranges, names for every button and axis both ways.

## Report readers

Each reader is a pure function from report bytes to a `pad_state`, so it is tested on reports built in the test, with no device.

| Reader | Reads |
| --- | --- |
| `dualshock_read` | DualShock 4 over USB (report 0x01, 64 bytes) and Bluetooth (0x11, 78 bytes, the CRC-32 checked), and the short basic report a Bluetooth pad sends before it is switched to full reports |
| `dualsense_read` | DualSense and DualSense Edge over USB (0x01) and Bluetooth (0x31, CRC checked): buttons, paddles, sticks, triggers, both touch points, gyro, accelerometer, battery |
| `switch_read` | Switch Pro Controller and Joy-Con full reports (0x30): buttons, 12-bit sticks through the factory stick calibration, motion, battery |
| `generic_read` | Any HID game controller, through its report descriptor and a layout (below) |
| `xinput_read` | An XInput gamepad report: fourteen buttons, both sticks, triggers as axes and as buttons past the system's threshold of 30, and for wheels the steering and pedals too |

`xinput_describe` turns XInput's capabilities into a `pad_info` (the kind from the subtype, wired or wireless, rumble when the pad has motors, a battery when it is wireless), `xinput_read_battery` turns its battery report into a fraction, and `xinput_motors_for` turns two strengths from 0 to 1 into motor speeds.

## Reading pads from the system

`os::pad_hub` (`src/os/devices/pads/pad_hub`) is owned by whoever reads pads, usually the game loop:

```
os::pad_hub pads;

os::pads_start ( pads );

while ( running ) {

	os::pads_poll ( pads, os::clock_now ( ) );

	for ( const os::pad_seat& seat : pads.seats )
		if ( os::pad_went_down ( seat, os::pad_button::START ) )
			pause ( );

}

os::pads_stop ( pads );
```

`pads_start` loads the system's XInput library (`xinput1_4.dll`, or the older ones) and finds its calls; with none it returns false and polling finds nothing. Each `pads_poll` keeps the last state as `before`, asks every slot that has a pad for its report and reads it when its packet number changed, and asks empty slots for a new pad only once a second, because asking an empty slot is slow. A new pad takes the first free of eight seats and keeps it until it is unplugged, so seat numbers stay put while pads come and go; each arrival gets a new `info.id`. `pad_went_down` is true for one poll when a button is pressed, and a button already held when a pad arrives is not a press. Batteries of wireless pads are read every five seconds.

`pads_rumble ( hub, seat, low, high, lasting, now )` runs the low and high frequency motors for a time; the poll that passes that time stops them, and `pads_stop` stops any still running. `pads_rumble_all` does it for every seat.

The hub calls XInput through function pointers, so the tests swap in fakes and prove plugging, unplugging, seats, presses, rumble timing and batteries without hardware.

`sony_crc_seal` and `sony_crc_fits` make and check the CRC that Sony Bluetooth reports carry, for input and for output reports.

## HID report descriptors

`os::hid_parse ( bytes, size, layout )` reads a report descriptor into fields: for each input, output and feature field, its report id, bit offset, size, count, logical and physical range, units and the usages it carries. It handles usage ranges, extended usages, signed ranges, push and pop, long items and numbered reports.

It is safe on any bytes. Every item is checked against what is left, and limits hold the work bounded: 32 nested collections, 16 pushes, 256 usages per item, 4,096 usages, 1,024 fields, 256 reports, 32,768 bits per report. A refused descriptor reports the problem (`CUT_SHORT`, `UNBALANCED`, `POP_EMPTY`, `TOO_DEEP`, `TOO_MANY_PUSHES`, `TOO_MANY_USAGES`, `TOO_MANY_FIELDS`, `TOO_MANY_REPORTS`, `REPORT_TOO_LONG`, `BAD_REPORT_ID`, `BAD_RANGE`) and the byte it was found at, and leaves the layout empty.

## Layouts

A controller without a reader of its own is read by `generic_read`, which records each control under a `pad_source` (its HID usage: X, Y, Z, Rx, Ry, Rz, sliders, dials, the hat, buttons by number). A `pad_layout` then maps raw buttons and sources to the model's buttons and axes, with an axis optionally inverted; sticks are centered and triggers kept from 0 to 1. `pad_layout_default` is the usual mapping for gamepads (X and Y the left stick, Z and Rz the right one, buttons in the common order). Layouts for specific devices will be stored as text so games and players can add them.

## Tests

`pads_xinput_reads_every_control`, `pads_xinput_describes_kinds_and_batteries`, `pads_hub_follows_plugs_presses_and_rumble`, `pads_hub_opens_the_system_reader`, `pads_helpers_map_ranges_hats_and_names`, `pads_dualshock_usb_reads_every_control`, `pads_dualshock_bluetooth_checks_the_crc`, `pads_dualsense_reads_every_control_on_both_links`, `pads_switch_reads_buttons_sticks_motion_and_battery`, `hid_descriptor_reads_a_gamepad_layout`, `hid_descriptor_handles_signs_ranges_pushes_and_long_items`, `hid_descriptor_refuses_hostile_descriptors`, `hid_descriptor_survives_random_bytes`, `pads_generic_reads_every_button_hat_and_axis`.

## Not yet

Reading HID devices (DualShock 4, DualSense, Switch Pro, generic) from the system, stable ids across replugs, lights and trigger effects, dead zones and response curves in the engine (Ember does its own), `lathe pads`, and wheels with force feedback.