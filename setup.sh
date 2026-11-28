#!/usr/bin/env bash
# Install the project-local Arm compiler and build the firmware. Run ./setup.sh.
set -euo pipefail
cd -- "$(dirname -- "$0")"

version=14.3.rel1
case "$(uname -s)/$(uname -m)" in
    Linux/x86_64) digest=8f6903f8ceb084d9227b9ef991490413014d991874a1e34074443c2a72b14dbd ;;
    Linux/aarch64) digest=2d465847eb1d05f876270494f51034de9ace9abe87a4222d079f3360240184d3 ;;
    *) echo "Automatic installation supports x86_64 and aarch64 Linux hosts." >&2; exit 1 ;;
esac

for tool in make curl tar xz sha256sum; do
    command -v "$tool" >/dev/null || { echo "Install $tool and rerun setup." >&2; exit 1; }
done

package="arm-gnu-toolchain-$version-$(uname -m)-arm-none-eabi"
destination=".tools/$package"
if [[ ! -x "$destination/bin/arm-none-eabi-gcc" ]]; then
    mkdir -p .tools
    stage=$(mktemp -d .tools/install.XXXXXXXX)
    trap 'rm -rf -- "$stage"' EXIT
    archive="$package.tar.xz"
    url="https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu/$version/binrel/$archive"
    curl --fail --location --retry 3 --output "$stage/$archive" "$url"
    printf '%s  %s\n' "$digest" "$stage/$archive" | sha256sum --check
    tar -xJf "$stage/$archive" -C "$stage"
    # Publish only after verification and extraction have succeeded.
    mv -nT "$stage/$package" "$destination"
fi

make all
