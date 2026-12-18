# ICSim CAN Signal Analysis

Using `cansniffer`, I identified the CAN IDs and data bytes of three signals on the ICSim dashboard.

## Signals

| Signal       | CAN ID  | Byte      | Values                                              |
| ------------ | ------- | --------- | --------------------------------------------------- |
| Turn signals | `0x188` | `data[0]` | bit 0 (`0x01`) = left, bit 1 (`0x02`) = right       |
| Speed        | `0x244` | `data[3]` | `0x00` to `0x38` (0 to 56), about 1.78 mph per step |
| Doors        | `0x19B` | `data[2]` | one bit per door, `1` = locked, `0` = unlocked      |

## Details

### Turn signals (`0x188`)

Each signal has its own bit, so both can be active at once (`0x03`). Check each bit separately instead of comparing the whole byte.

### Speed (`0x244`)

The raw value in `data[3]` ranges from `0x00` to `0x38` (0 to 56). Multiplying by about 1.78 gives roughly 0 to 100 mph.

```
speed_mph = data[3] * 1.78
```

### Doors (`0x19B`)

The four low bits of `data[2]` map to the doors:

| Bit | Door        |
| --- | ----------- |
| 0   | Front left  |
| 1   | Front right |
| 2   | Rear left   |
| 3   | Rear right  |

A bit set to `1` means the door is locked, and `0` means unlocked. The byte ranges from `0x00` (all unlocked) to `0x0F` (all locked).

## Notes

- Frames are sent continuously, so a program should print only when a value changes.
- The last byte of many frames looks like a counter or checksum and can be ignored.
