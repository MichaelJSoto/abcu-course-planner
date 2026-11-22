## Problem

What is wrong or missing, and how do we know? Link the code review finding (A1 to A12) or the
issue if there is one.

## Decision

What this change does, and why this approach. Name at least one alternative and why it was not
chosen. State the time and memory cost of any new algorithm in Big-O.

## Testing

- [ ] New or changed behavior has tests (a bug fix includes a test that failed before the fix)
- [ ] The `msvc-debug` preset builds with no warnings and `ctest` passes
- [ ] The `msvc-asan` preset passes (AddressSanitizer)
- [ ] Output shown below where it helps a reviewer (for example a menu session or a benchmark table)

## Security

What input does this change read or trust? How is it validated? Write "None" if the change
touches no input.

- [ ] Catalog text and menu input are validated before use, with a line number in every message
- [ ] No raw `new` or `delete`; ownership is expressed with `std::unique_ptr` or a container

## Checklist

- [ ] Every new file has the header (programmer, date, version, intent, decision)
- [ ] Every new function and test case has a comment directly above it
- [ ] README and CHANGELOG are updated if behavior changed
