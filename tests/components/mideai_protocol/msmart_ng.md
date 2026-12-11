# Tests from msmart-ng

The files `msmart_ng_*.cpp` in this folder are derived from msmart-ng (see docs/DECISIONS.md, D-013).

- Project: msmart-ng, https://github.com/mill1000/midea-msmart
- Taken from: `msmart/device/AC/test_command.py` at commit `e92efc5166d3bdaad43993cf63828a272dd65616`
- License: MIT. The copyright notice is in `THIRD_PARTY_NOTICES.md` at the root of this repository.

What was taken: the frames and payloads, and the values they decode to or are built from. The test code
is written fresh in C++. Each test names the msmart-ng test it comes from and the issue or comment a frame
was reported in.

Changes from the original:

- msmart-ng checks some log messages (unknown capability, failed property). The protocol layer does not
  log, so those checks are left out; the frames are still parsed and the results checked.
- msmart-ng compares the raw capability dictionary. Here the decoded values are compared, plus the raw
  fields that have no decoded counterpart.
- `test_target_temperature` keys its table by target, so two entries overwrite two others. Every payload is
  checked here.
- Not taken: `test_device.py`, which tests msmart-ng's device layer, and the commercial AC (`CC`) tests.

## Conflicts

Where msmart-ng disagrees with another source, the test says so in a comment starting with `CONFLICT:`. The
conflicts are listed in `docs/CONFLICTS.md`: msmart-ng is part of most of them, C-01 to C-27.
