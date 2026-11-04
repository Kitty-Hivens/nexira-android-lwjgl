#!/usr/bin/env python3
"""Measures how many of the native methods a LWJGL jar declares have a JNI symbol in the given native libraries.

    scripts/jni-coverage.py LIB.so [LIB.so ...] -- JAR [JAR ...]

A native method with no exported symbol is a guaranteed UnsatisfiedLinkError the first time it is called, so the count
says how far a set of natives goes for a given release of the Java side without starting a JVM. Run the release the
natives were built from first: what is left missing there (io_uring, the Windows and macOS classes) is the baseline,
and only what a jar of another release adds to it is a real mismatch. NDK_NM points at llvm-nm.
"""
import collections
import os
import struct
import subprocess
import sys
import zipfile

NM = os.environ.get("NDK_NM", "llvm-nm")


def mangle(name: str) -> str:
    out = []
    for ch in name:
        if ch == "/":
            out.append("_")
        elif ch == "_":
            out.append("_1")
        elif ch == ";":
            out.append("_2")
        elif ch == "[":
            out.append("_3")
        elif ch.isalnum() and ord(ch) < 128:
            out.append(ch)
        else:
            out.append("_0%04x" % ord(ch))
    return "".join(out)


def native_methods(jar: str):
    """(class, name, descriptor) of every method declared native in the jar's classes."""
    found = []
    with zipfile.ZipFile(jar) as z:
        for entry in z.namelist():
            if not entry.endswith(".class") or entry.startswith("META-INF"):
                continue
            data = z.read(entry)
            if data[:4] != b"\xca\xfe\xba\xbe":
                continue
            count = struct.unpack(">H", data[8:10])[0]
            pool = [None] * count
            i, k = 10, 1
            while k < count:
                tag = data[i]
                if tag == 1:
                    length = struct.unpack(">H", data[i + 1:i + 3])[0]
                    pool[k] = data[i + 3:i + 3 + length].decode("utf8", "replace")
                    i += 3 + length
                elif tag in (3, 4):
                    i += 5
                elif tag in (5, 6):
                    i += 9
                    k += 1
                elif tag in (7, 8, 16, 19, 20):
                    pool[k] = ("ref", struct.unpack(">H", data[i + 1:i + 3])[0])
                    i += 3
                elif tag in (9, 10, 11, 12, 17, 18):
                    i += 5
                elif tag == 15:
                    i += 4
                else:
                    raise ValueError("constant pool tag %d" % tag)
                k += 1
            i += 2
            this = struct.unpack(">H", data[i:i + 2])[0]
            i += 4
            interfaces = struct.unpack(">H", data[i:i + 2])[0]
            i += 2 + 2 * interfaces

            def skip_attributes(at: int) -> int:
                n = struct.unpack(">H", data[at:at + 2])[0]
                at += 2
                for _ in range(n):
                    at += 6 + struct.unpack(">I", data[at + 2:at + 6])[0]
                return at

            fields = struct.unpack(">H", data[i:i + 2])[0]
            i += 2
            for _ in range(fields):
                i = skip_attributes(i + 6)
            methods = struct.unpack(">H", data[i:i + 2])[0]
            i += 2
            owner = pool[pool[this][1]]
            for _ in range(methods):
                access, name, desc = struct.unpack(">HHH", data[i:i + 6])
                if access & 0x100:
                    found.append((owner, pool[name], pool[desc]))
                i = skip_attributes(i + 6)
    return found


def exported(libs):
    symbols = set()
    for lib in libs:
        out = subprocess.check_output([NM, "-D", "--defined-only", lib], text=True)
        for line in out.splitlines():
            parts = line.split()
            # The version script tags every symbol, Java_org_lwjgl_..._x@@LWJGL
            if len(parts) == 3 and parts[2].startswith("Java_"):
                symbols.add(parts[2].split("@")[0])
    return symbols


def main(argv):
    if "--" not in argv or argv.index("--") == 0 or argv.index("--") == len(argv) - 1:
        raise SystemExit(__doc__)
    split = argv.index("--")
    libs, jars = argv[:split], argv[split + 1:]
    symbols = exported(libs)
    print(f"{len(symbols)} JNI functions exported by {len(libs)} libraries")
    for jar in jars:
        methods = native_methods(jar)
        missing = []
        for owner, name, desc in methods:
            short = "Java_" + mangle(owner) + "_" + mangle(name)
            long = short + "__" + mangle(desc[1:desc.index(")")])
            if short not in symbols and long not in symbols:
                missing.append(owner.split("/")[-1])
        share = 100 * len(missing) / len(methods) if methods else 0.0
        print(f"{os.path.basename(jar)}: {len(methods)} native methods, {len(missing)} without a symbol ({share:.1f}%)")
        for cls, n in collections.Counter(missing).most_common(6):
            print(f"    {cls}: {n}")


if __name__ == "__main__":
    main(sys.argv[1:])
