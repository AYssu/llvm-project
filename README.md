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

C-like languages use the [Clang](https://clang.llvm.org/) frontend. This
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

This fork includes custom IR obfuscation passes.

### Recommended (latest process/inter-procedural related flags)

- `-mllvm -irobf`: master switch for obfuscation pass manager
- `-mllvm -irobf-indbr`: indirect branch obfuscation (with encrypted jump targets)
- `-mllvm -irobf-icall`: indirect function call obfuscation (with encrypted function targets)
- `-mllvm -irobf-indgv`: indirect global variable reference obfuscation (with encrypted addresses)
- `-mllvm -irobf-cse`: C string encryption
- `-mllvm -irobf-fla`: control-flow flattening
- `-mllvm -irobf-cie`: integer constant encryption (Win64-MT-19.1.3-obf1.6.0 or later)
- `-mllvm -irobf-cfe`: floating-point constant encryption (Win64-MT-19.1.3-obf1.6.0 or later)
- `-mllvm -irobf-rtti`: Microsoft CXXABI RTTI name eraser (experimental; requires config `randomSeed`, 32-byte normalized)

Enable all explicitly:

```bash
-mllvm -irobf-indbr -mllvm -irobf-icall -mllvm -irobf-indgv \
-mllvm -irobf-cse -mllvm -irobf-fla -mllvm -irobf-cie \
-mllvm -irobf-cfe -mllvm -irobf-rtti
```

Use config file management (recommended):

```bash
-mllvm -samsara-cfg=<your-config-path>
```

### Legacy flags supported in this fork

- `-mllvm -irobf`: master switch for obfuscation pass manager
- `-mllvm -fla`: control-flow flattening
- `-mllvm -sobf`: constant string encryption
- `-mllvm -sobf-debug`: print per-replacement sobf debug logs at compile time
- `-mllvm -ibr`: indirect branch obfuscation
- `-mllvm -icall`: indirect call obfuscation
- `-mllvm -igv`: indirect global variable obfuscation
- `-mllvm -sub`: instruction substitution obfuscation
- `-mllvm -sub_loop=<N>`: repeat substitution pass per function (`N > 0`, default `1`)

### Config file

This fork currently reads obfuscation config from:

```bash
-mllvm -samsara-cfg=<path>
```

Compatibility note:

- Some releases/documents use `-mllvm -Arkari-cfg="<path>"`.
- In this codebase, the implemented option name is `-mllvm -samsara-cfg=<path>`.

Supported top-level keys include:

- `indbr`
- `icall`
- `indgv`
- `fla`
- `cse`
- `cie`
- `cfe`
- `rtti`
- `randomSeed`

Per-pass object format:

```json
{
  "cse": { "enable": true, "level": 1 },
  "fla": { "enable": true, "level": 1 },
  "randomSeed": "your-random-seed"
}
```

`randomSeed` is normalized to 32 bytes (shorter values are zero-padded, longer values are truncated).

Full JSON example:

```json
{
  "randomSeed": "zX0^bS5|vP0@xO4+sF3[pX8,fG2^rT9?",
  "indbr": {
    "enable": true,
    "level": 3
  },
  "icall": {
    "enable": true,
    "level": 3
  },
  "indgv": {
    "enable": true,
    "level": 3
  },
  "cie": {
    "enable": true,
    "level": 3
  },
  "cfe": {
    "enable": true,
    "level": 3
  },
  "fla": {
    "enable": true
  },
  "cse": {
    "enable": true
  },
  "rtti": {
    "enable": true
  }
}
```

### Function-level control (`annotate`)

You can enable/disable specific obfuscation passes per function with `annotate`
(Win64-19.1.0-rc3-obf1.5.0-rc2 or later).

Rules:

- `annotate` priority is always higher than command-line flags.
- `+flag` enables a pass for the current function; `-flag` disables it.
- Do not enable and disable the same pass at the same time on one function.
- String encryption (`cse`) is module-level. You must enable it in command line/config first, then function annotation can affect behavior.

Supported annotate flags:

- `fla`
- `icall`
- `indbr`
- `indgv`
- `cie`
- `cfe`

Examples:

```cpp
[[clang::annotate("-fla -icall")]]
int foo(auto a, auto b) {
    return a + b;
}

[[clang::annotate("+indbr +icall")]]
int main(int argc, char** argv) {
    foo(1, 2);
    std::printf("hello clang\n");
    return 0;
}
```

Alternative GCC-style syntax is also supported:

```cpp
__attribute((__annotate__("+indbr")))
```

Conflict example (will report diagnostic):

```cpp
[[clang::annotate("-fla +fla")]]
int fool(auto a, auto b){
    return a + b;
}
```

Pass activation notes:

- Using only `-mllvm -irobf` without per-pass flags/config/annotations will not produce effective obfuscation.
- Using only `annotate` without enabling obfuscation pipeline (`-mllvm -irobf` or equivalent) will not activate passes.

#### Per-pass level control

Available passes and level range (`0-3`):

- `icall`
- `indbr`
- `indgv`
- `cie`
- `cfe`

If not specified, default level is `0`. `annotate` level has higher priority than command-line level.

Method 1: set level per function with annotate (Win64-19.1.0-rc3-obf1.5.1-rc5 or later):

```cpp
// ^icall=3 sets icall level to 3 for this function
// +icall enables icall for current function
[[clang::annotate("+icall ^icall=3")]]
int main() {
    std::cout << "HelloWorld" << std::endl;
    return 0;
}
```

Method 2: set level from command line:

```bash
-mllvm -irobf-icall -mllvm -level-icall=3
```

### Quick validation commands

Build and run with local toolchain (host binary):

```bash
/home/ayssu/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++ \
  -O2 -std=c++17 -mllvm -irobf -mllvm -irobf-cse \
  main.cpp -o test_sobf

./test_sobf
strings -n 3 test_sobf | grep -n 'Hello\|OLLVM'
```

Build with ndk-build (Android target):

```bash
/home/ayssu/android-ndk-r27d/ndk-build -B
```

### Obfuscation code source

The obfuscation-related code in this fork is based on / adapted from:

- [AYssu/Arkari](https://github.com/AYssu/Arkari)
- [AYssu/obfuscator-ollvm](https://github.com/AYssu/obfuscator-ollvm)
