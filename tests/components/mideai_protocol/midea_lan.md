# Tests from midea-lan

The files `midea_lan_*.cpp` and `midea_lan_helpers.h` in this folder are derived from midea-lan (see
docs/DECISIONS.md, D-013). midea-lan continues midea-local.

- Project: midea-lan, https://github.com/wuwentao/midea-lan
- Taken from: `tests/devices/ac/message_ac_test.py` at commit `e8f0cc352231a3ca39bdb46de55a80e89685f06f`
- License: MIT. The copyright notice is in `THIRD_PARTY_NOTICES.md` at the root of this repository.

What was taken: the frames and payloads, and the values they decode to or are built from. The test code
is written fresh in C++. Each test names the midea-lan test it comes from, and the model or issue a captured
frame came from where midea-lan names it.

## Payloads

midea-lan builds most responses as a header and a synthetic body, and strips the body's last byte as the
frame checksum. What is left still includes the byte where a real frame has its CRC-8, and midea-lan's length
limits count that byte. msmart-ng's payloads do not include the CRC-8. The tests pass midea-lan's payload as
it is (`visible()` in `midea_lan_helpers.h`), so its length limits read as midea-lan wrote them.

Captured frames go through `parse_frame` whole. A few captured frames do not validate as given (their length
byte or checksum does not match); they are read as payloads, with a comment in the test.

## Changes from the original

- midea-lan checks only that some attributes are decoded (`hasattr`). Here the value is checked, worked out
  from the comment on each byte.
- midea-lan reads an unknown value as `None`. Here it is the field's unknown value (`NAN`, 0, or a constant
  such as `DEFROST_PHASE_UNKNOWN`), or the field is left as it was; each test says which.
- midea-lan's attribute names are mapped to `State`, for example `boost_mode` to `turbo`, `anion` to
  `purifier`, `full_dust` to `filter_alert`, `indirect_wind` to `breeze_away` and `compressor_power` to
  `outdoor_unit_power`.
- midea-lan's log checks are left out; the protocol layer does not log.
- `test_encode_properties_timer` clamps 99999 minutes; here the largest value is 65535, also beyond 255 hours.
- `test_message_b5_notify2_0x7e_temperature_parse_fallback_invalid` uses a 55-byte status payload, one zero
  short of the others. It is kept as it is.

Not taken:

- Python internals: the message id counter, `NotImplementedError`, `BodyParser`, `MessageRequest`.
- The Toshiba tests.
- Which properties to query and when (`TestTagDatasets`, `TestFormatPropertyTags`,
  `TestCollectCapabilityProperties`, `TestPropertiesQueryExposesTags` and the batch constants). That is
  polling policy, for the device layer.
- `device_ac_test.py` and `person_capabilities_test.py`, which test midea-lan's device layer.

## Conflicts with msmart-ng

Where midea-lan and msmart-ng disagree, both tests are kept and each midea-lan test says so in a comment
starting with `CONFLICT:`. Real captures decide (D-013). To be resolved, see `TODO.md`:

1. State response, Fahrenheit: midea-lan always adds the tenths to the temperatures; msmart-ng only in
   Celsius.
2. State response, low temperatures (byte 13): midea-lan uses the extension only when the standard target is
   17 or 17.5; msmart-ng whenever it is not 0.
3. State response, freeze protection: the payload length that has the byte.
4. Capability `0x0216`: a count of rate select levels in midea-lan, energy monitoring in msmart-ng.
5. Capability sound: supported when present in midea-lan, only for the value 1 in msmart-ng.
6. Capability and property out silent: midea-lan keeps the raw value and reads anything but 0 as on;
   msmart-ng takes only 3.
7. Property `0x15` indoor humidity: decoded by midea-lan, not by msmart-ng.
8. Property `0x0233`: fresh air in midea-lan, guide strip type in msmart-ng.
9. Group 5 byte 8: msmart-ng reads it as the outdoor fan speed in every layout; midea-lan only uses the
   22-byte diagnostic layout with a valid CRC-8.
10. Get state command: midea-lan sends `41 81 00 ff` and zeros, msmart-ng `41 81 00 ff 03 ff 00 02 .. 03`.
11. Group data query: midea-lan sends 6 bytes and a CRC-8 without message id, msmart-ng 20 bytes, a message
    id and a CRC-8.
12. Set state command: midea-lan has no control source bit (byte 1, 0x02) and sends 0 in the timer bytes
    when no timer is set; msmart-ng sends 0x7F.
13. iECO set without a number: midea-lan sends gear 1, msmart-ng the number as given.
