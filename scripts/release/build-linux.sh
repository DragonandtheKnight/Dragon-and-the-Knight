#!/usr/bin/env bash
set -euo pipefail

# Build and test against the same minimum libc that the release supports.
test "$(getconf GNU_LIBC_VERSION)" = 'glibc 2.17'
python=/opt/python/cp311-cp311/bin/python
"$python" -m venv /tmp/release-build-tools
/tmp/release-build-tools/bin/python -m pip install --disable-pip-version-check \
  --only-binary=:all: 'cmake==3.31.10'
export PATH="/tmp/release-build-tools/bin:$PATH"

cmake -S . -B build -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
  '-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc'
cmake --build build --config Release --parallel 4

# Do not let the build toolchain's library paths hide a runtime dependency.
unset LD_LIBRARY_PATH
ctest --test-dir build -C Release --output-on-failure --no-tests=error
if ! dependencies=$(ldd -r build/dragon_and_the_knight 2>&1); then
  printf '%s\n' "$dependencies" >&2
  exit 1
fi
printf '%s\n' "$dependencies"
if grep -Eq 'not found|undefined symbol|libstdc\+\+\.so|libgcc_s\.so' <<< "$dependencies"; then
  echo 'Linux release executable has an incompatible runtime dependency.' >&2
  exit 1
fi
