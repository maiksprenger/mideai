# Approach

How `mideai` is developed. The rules behind it are in [DECISIONS.md](DECISIONS.md), the structure in
[ARCHITECTURE.md](ARCHITECTURE.md).

The component was developed TDD-style. First, hundreds of tests were ported from other libraries implementing the Midea UART protocol. 
Only once we had all those tests was the actual code worked on, layer by layer. Anytime there was a gap in the test coverage or there
were differing implementations, the behavior was tested with @maiksprenger's three aircons. 

## Test first

Every behaviour starts as a failing test (D-004). The test says what bytes go in and what comes out, and the code
is written until it passes. Where the code does not exist yet, the test is written anyway and fails against a
stub, so the list of failing tests is the list of work left.

Tests that differ only in their input are table-driven: one test body, one row per frame.

## Protocol first

The protocol layer is built and tested before anything that needs ESPHome or hardware (D-005, D-015). It takes
whole frames in and returns state, and turns commands into frames, so it runs on a laptop with no unit attached.
The device layer, entities and configuration come after, each on top of a layer that is already tested.

## Where test frames come from

Writing the protocol from memory would only encode our own guesses. So the frames come from other people's work
and from real units, in this order:

1. **Ported from other projects.** The existing Midea projects (msmart-ng, midea-lan, node-mideahvac and others,
   listed in D-013) have tests with real frames and the values they decode to. We take the frames and the expected
   values, rewrite the test code in C++, and credit the source. Each source has its own file prefix and a
   `<source>.md` saying what was taken, from which commit, and under which license. Nothing is copied from code
   whose license does not allow it.
2. **Community traces.** People share frames and logs from their units wherever they discuss them: in issues and
   pull requests, in forums, in their own analyses. We take them wherever we find them. Where the ported tests
   have a gap or disagree, a trace from a unit that really behaves that way fills it. Each trace names where it
   came from, has personal data (Wi-Fi details, MAC addresses, serial numbers) removed, and is dropped if its
   author asks. They are listed in `community_traces.md`.
3. **Our own captures.** Where neither of those covers a case, we capture it from our own units, which are listed
   in [devices.md](devices.md), and add the trace.

## When sources disagree

The projects do not always agree on a frame. Both tests are usually kept, the test says so in a `CONFLICT:`
comment, and the disagreement gets an id in [CONFLICTS.md](CONFLICTS.md). Only if we think a test is wrong does
it get removed. A real capture or a decision written there settles it, weighing the evidence as D-017 says. The
code was first written to pass the tests no conflict touches; the conflicts were then gone through one by one.

Tests are not changed without asking the maintainer first. A ported test that is changed later, for example
because the port read the source wrong, says so in a comment starting with `CHANGED:` that gives the source's
original value.

## Adding a test

1. Find the frame: in a source project's tests, a GitHub issue, or a capture.
2. Write the test with its provenance in a comment, or put it in the file of the source it came from. For a new
   source, add the prefix, the `<source>.md` and the notice in `THIRD_PARTY_NOTICES.md` (D-013).
3. Run `script/test` and see it fail for the right reason.
4. Write the code until it passes, then run `script/lint`.
5. Commit and push (D-011).
