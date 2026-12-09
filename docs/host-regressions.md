# I2C command and data integrity

The single-read host API consumes exactly the requested number of raw sensor
bytes. The previous firmware overwrote the first four of those bytes with a
status code. The repaired handler preserves the complete successful payload,
submits only successful reads, and returns DMA submission failures. A failed
receive submits no stale or partial payload. The existing host API will observe
its normal timeout when no payload arrives; this change does not introduce a
new status-prefixed wire format or automatic retry.

Command admission now uses actual EP0 byte counts. Read/write requests reject
short or oversized buffers before unsafe access, preambles outside 1..8 bytes,
incomplete preambles, timeout scaling overflow and mismatched write payloads.
Reads accept 1..12,288 bytes instead of silently truncating larger requests.
Zero-byte writes retain their existing preamble-only behavior. Unsigned
little-endian decoding handles high bits without signed-shift undefined behavior.
The stream-start caller checks its complete four-byte buffer-count suffix and
16-bit DMA size before interrupt/device reconfiguration.

## Run without hardware

Use CMake 3.20+ and a C11 compiler. For MSVC, use a Visual Studio developer shell.

```console
cmake -S tests/host -B build-host -DFX3_SANITIZERS=ON
cmake --build build-host --config Debug
ctest --test-dir build-host -C Debug --output-on-failure -V --timeout 30
```

The target compiles the actual `FX3_Firmware/I2cFunctions.c` translation unit.
The forced test header replaces the SDK include boundary; the production file
has no host-only alternate implementation. Tests enumerate all 256 preamble
length bytes across truncated packet lengths, check unchanged outputs after
parser rejection, preserve exact read bytes including sizes below four and the
12 KiB limit, verify write payload bounds, and inject EP0, timeout, I2C and DMA
failures. Strict compiler warnings are errors. Linux additionally enables
AddressSanitizer and UndefinedBehaviorSanitizer; Windows runs MSVC checks.

These are host regressions, not an FX3 image build or a hardware simulator.
The SDK test structures and calls are limited to this translation unit; they
do not prove SDK ABI compatibility, USB timing, I2C electrical behavior, the
complete stream thread or physical recovery. The shared parser is exercised;
the stream-start integration is reviewed source, not a compiled full SDK test.
Before flashing, rebuild the full image using the Cypress/Infineon EZ USB Suite
and compatible ARM toolchain, then qualify against the intended board and host
API. Neither that toolchain nor an attached board was available for this sweep.

The SDK boundary follows the public
[FX3 API reference guide](https://community.infineon.com/gfawx74859/attachments/gfawx74859/USBLowFullHighSpeedPeripherals/12211/2/FX3APIGuide.pdf)
for preamble capacity and timeout-call failure handling. Raw-response behavior
matches the companion
[host I2C read implementation](https://github.com/xsparc/iSensor-FX3-API/blob/d0d6775c2dc88f533421ec11cfb201a61814f895/src/FX3I2C.vb).
