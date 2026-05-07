# The LLVM Compiler Infrastructure

[![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/llvm/llvm-project/badge)](https://securityscorecards.dev/viewer/?uri=github.com/llvm/llvm-project)
[![OpenSSF Best Practices](https://www.bestpractices.dev/projects/8273/badge)](https://www.bestpractices.dev/projects/8273)
[![libc++](https://github.com/llvm/llvm-project/actions/workflows/libcxx-build-and-test.yaml/badge.svg?branch=main&event=schedule)](https://github.com/llvm/llvm-project/actions/workflows/libcxx-build-and-test.yaml?query=event%3Aschedule)

Welcome to the LLVM project!

This repository contains the source code for LLVM, a toolkit for the
construction of highly optimized compilers, optimizers, and run-time
environments.

The LLVM project has multiple components. The core of the project is
itself called "LLVM". This contains all of the tools, libraries, and header
files needed to process intermediate representations and convert them into
object files. Tools include an assembler, disassembler, bitcode analyzer, and
bitcode optimizer.

C-like languages use the [Clang](http://clang.llvm.org/) frontend. This
component compiles C, C++, Objective-C, and Objective-C++ code into LLVM bitcode
-- and from there into object files, using LLVM.

Other components include:
the [libc++ C++ standard library](https://libcxx.llvm.org),
the [LLD linker](https://lld.llvm.org), and more.

## Getting the Source Code and Building LLVM

Consult the
[Getting Started with LLVM](https://llvm.org/docs/GettingStarted.html#getting-the-source-code-and-building-llvm)
page for information on building and running LLVM.

For information on how to contribute to the LLVM project, please take a look at
the [Contributing to LLVM](https://llvm.org/docs/Contributing.html) guide.

## Getting in touch

Join the [LLVM Discourse forums](https://discourse.llvm.org/), [Discord
chat](https://discord.gg/xS7Z362),
[LLVM Office Hours](https://llvm.org/docs/GettingInvolved.html#office-hours) or
[Regular sync-ups](https://llvm.org/docs/GettingInvolved.html#online-sync-ups).

The LLVM project has adopted a [code of conduct](https://llvm.org/docs/CodeOfConduct.html) for
participants to all modes of communication within the project.

## OLLVM Obfuscation Support (Custom)

This fork currently supports the following IR obfuscation passes:

- `-mllvm -irobf` : master switch for obfuscation pass manager
- `-mllvm -fla` : control-flow flattening
- `-mllvm -sobf` : constant string encryption
- `-mllvm -sobf-debug` : print per-replacement sobf debug logs at compile time
- `-mllvm -ibr` : indirect branch obfuscation
- `-mllvm -icall` : indirect call obfuscation
- `-mllvm -igv` : indirect global variable obfuscation
- `-mllvm -sub` : instruction substitution obfuscation
- `-mllvm -sub_loop=<N>` : repeat substitution pass per function (`N > 0`, default `1`)

### YAML configuration (`-mllvm -goron-cfg=<path>`)

Supported keys:

- `ControlFlowFlatten`
- `ConstantStringEncryption`
- `IndirectBr`
- `IndirectCall`
- `IndirectGV`
- `InstructionSubstitution`
- `Filter` (function-name whitelist)

### Function-level control

- Annotation-based enable/disable is supported via `llvm.global.annotations`
  (e.g. `fla` / `nofla`, `sub` / `nosub`).
- Name-based filtering is supported via `Filter` in `goron.yaml`.

### Quick validation commands

Build and run with the local toolchain (host binary):

```bash
/home/ayssu/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++ \
  -O2 -std=c++17 -mllvm -sobf -mllvm -sobf-debug \
  main.cpp -o test_sobf

./test_sobf
strings -n 3 test_sobf | grep -n 'Hello\|OLLVM'
```

Build with `ndk-build` (Android target):

```bash
/home/ayssu/android-ndk-r27d/ndk-build -B
```

When `-mllvm -sobf-debug` is enabled, compile output includes lines like:
`[sobf-debug] function=main from=.str to=dec0.str`.

### Obfuscation code source

The obfuscation-related code in this fork is based on / adapted from:

- [AYssu/Arkari](https://github.com/AYssu/Arkari.git)
- [AYssu/obfuscator-ollvm](https://github.com/AYssu/obfuscator-ollvm.git)
