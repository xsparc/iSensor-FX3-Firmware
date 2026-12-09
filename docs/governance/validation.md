# I2C maintenance validation

Baseline `527f6fca54fb203f53362b40fb5876f5ecda3f6c` has no CI or host test suite.
The selected maintenance change compiles actual I2C source with explicit SDK
test doubles. It does not substitute a copied parser for the production code.

Local CMake 3.31.6 / MSVC 19.44 strict C11 compilation passed with `/W4 /WX`.
`ctest --test-dir <host-build> --output-on-failure -V` passed all three cases:

- Packet admission: 10,800 assertions.
- Read payload and failure handling: 12,889 assertions.
- Write bounds and failure handling: 38 assertions.

No separate formatter or static analyzer was previously configured. The new
compiler gates enforce diagnostics; Linux CI additionally runs address and
undefined-behavior sanitizers. The full stream thread and firmware image were
not compiled locally because the vendor SDK/ARM toolchain is unavailable.
No flashing, driver installation or hardware operation occurred. Hosted results
and any exact remaining blocker are recorded on the draft PR.

OpenSteward direction/evidence review confirms domain-specific selection,
explicit test-double limits, public source references, and no private operator
configuration in repository files. This draft does not authorize deployment.
