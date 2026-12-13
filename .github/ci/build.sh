#!/bin/bash
# CI build of one machine configuration, as the OE recipe does it
# (autotools, DVBMEDIASINK_CONFIG of the machine), out of tree in build-<name>:
#   1. configure + make, warnings counted (the job summary lists them)
#   2. every plugin loads (gst-inspect) and carries the version of configure
#   3. the unit tests of .github/ci (H.264/H.265 and AAC helpers)
# Usage: .github/ci/build.sh <name> <configure options...>
set -euo pipefail
name=$1
shift
src=$PWD
b=$src/build-$name
rm -rf "$b"
mkdir -p "$b"

[[ -x configure ]] || autoreconf --force --install
cd "$b"
"$src/configure" --with-gstversion=1.0 CPPFLAGS="-include $src/.github/ci/dvb_compat.h" \
	CFLAGS="-O2 -g -Wall -Wno-unused-parameter -Wno-pointer-sign" "$@" | tee configure.log
make -j"$(nproc)" 2>&1 | tee make.log
warnings=$(grep -c "warning:" make.log || true)
echo "warnings: $warnings"

# 2. the plugins load and show the version of configure (1.1.0+git<revision>)
version=$(sed -n 's/^#define PLUGIN_VERSION "\(.*\)"$/\1/p' config.h)
echo "plugin version: $version"
export GST_REGISTRY=$b/registry.bin
for so in .libs/libgst*.so; do
	gst-inspect-1.0 "$so" > "$so.inspect"
	grep -q "Version.*$version" "$so.inspect" || { echo "::error::$so: version $version not shown"; cat "$so.inspect"; exit 1; }
	echo "loads: $so ($(grep -m1 'Name' "$so.inspect" | awk '{print $2}'))"
done

# 3. unit tests (the video sink only where it is built)
cc_test() {
	gcc -O1 -g -Wall -Wno-unused-parameter -Wno-pointer-sign -Wno-unused-function -DHAVE_CONFIG_H \
		-include "$src/.github/ci/dvb_compat.h" -I. -I"$src" \
		"$src/.github/ci/$1.c" "$src/common.c" gstdvbsink-marshal.c \
		$(pkg-config --cflags --libs gstreamer-1.0 gstreamer-base-1.0) -o "$1"
	./"$1"
}
cc_test test_audiosink
if [[ -e .libs/libgstdvbvideosink.so ]]; then
	cc_test test_videosink
fi
# the FLV1 to MPEG-4 converter against the decoders of libavcodec, under ASan
# and UBSan (cut and broken pictures, quantiser limits, output buffer), where
# libavcodec is installed
if pkg-config --exists libavcodec; then
	gcc -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wno-deprecated-declarations \
		-I"$src" "$src/.github/ci/test_flv2mpeg4.c" "$src"/flv2mpeg4/src/*.c \
		$(pkg-config --cflags --libs libavcodec libavutil) -lm -o test_flv2mpeg4
	ASAN_OPTIONS=detect_leaks=0 timeout 60 ./test_flv2mpeg4
fi

{
	echo "### $name"
	echo "configure: \`$*\`, version $version, $warnings compiler warnings"
	if [[ "$warnings" != 0 ]]; then
		echo '<details><summary>warnings</summary>'
		echo
		echo '```'
		grep "warning:" make.log | sed "s|$src/||" | sort -u
		echo '```'
		echo '</details>'
	fi
} >> "${GITHUB_STEP_SUMMARY:-/dev/null}"
