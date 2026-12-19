#!/bin/bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: $0 OUTPUT_DIRECTORY" >&2
    exit 2
fi

version=3.5.9
digest=603f5602e2eef00d77fbd429d34dcd5822bb301757a1bc9cdb24c670f1eb859a
jobs=${KRONOS_CRYPTO_BUILD_JOBS:-4}
mkdir -p "$1"
output=$(cd "$1" && pwd)
if [[ -e "$output/lib/libcrypto.a" ]]; then
    echo "A crypto archive already exists in $output" >&2
    exit 1
fi
scratch=$(mktemp -d "${TMPDIR:-/tmp}/kronos-crypto.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"

curl --fail --location --silent --show-error --retry 2 \
    "https://github.com/openssl/openssl/releases/download/openssl-$version/openssl-$version.tar.gz" \
    -o openssl.tar.gz
printf '%s  openssl.tar.gz\n' "$digest" | shasum -a 256 -c -
tar -xzf openssl.tar.gz

for arch in arm64 x86_64; do
    minimum=11.0
    if [[ "$arch" == x86_64 ]]; then minimum=10.13; fi
    mkdir "build-$arch"
    (
        cd "build-$arch"
        "$scratch/openssl-$version/Configure" "darwin64-$arch-cc" -mmacosx-version-min="$minimum" \
            no-shared no-tests no-apps no-docs no-asm no-module no-legacy --prefix="$scratch/install-$arch"
        make -j "$jobs" build_libs
        make install_dev
    )
done

mkdir -p "$output/lib" "$output/share/openssl"
ditto install-x86_64/include "$output/include"
cp "openssl-$version/LICENSE.txt" "$output/share/openssl/LICENSE.txt"
lipo -create install-arm64/lib/libcrypto.a install-x86_64/lib/libcrypto.a -output "$output/lib/libcrypto.a"
lipo "$output/lib/libcrypto.a" -verify_arch arm64 x86_64
