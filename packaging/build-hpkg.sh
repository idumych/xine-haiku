#!/bin/sh
# build-hpkg.sh — builds xine-<version>-<revision>-<arch>.hpkg on Haiku R1/beta6.
# From the beos-app-platforms template, kept here because the app ships with its data:
# apps/xine/xine finds its skin and fonts in apps/xine/data.
#
#   sh packaging/build-hpkg.sh        (from the project root; xine_lib_devel installed)
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
. ./haiku-app.env

ARCH=$(getarch)
OUT="$ROOT/${APP_CMD}-${VERSION}-${REVISION}-${ARCH}.hpkg"

for tool in rc xres mimeset package getarch pkg-config; do
	command -v "$tool" >/dev/null 2>&1 || {
		echo "build-hpkg: '$tool' not found (pkgman install haiku_devel pkgconfig)" >&2; exit 1; }
done
pkg-config --exists libxine || { echo "build-hpkg: install the xine_lib_devel package" >&2; exit 1; }

# 1. Build (strip at link time: xres appends the resources after the ELF data)
make clean >/dev/null
make LDFLAGS="${LDFLAGS:-} -s"
[ -z "${TEST_CMD:-}" ] || sh -c "$TEST_CMD"

# 2. Package tree, relative to /boot/system
PKG="$ROOT/obj/hpkg"
DIR="$PKG/$(dirname "$APP_PATH")"
rm -rf "$PKG"
mkdir -p "$DIR" "$PKG/bin" "$PKG/data/deskbar/menu/Applications" "$PKG/documentation/packages/$APP_CMD"
cp "$APP_NAME" "$PKG/$APP_PATH"
mimeset -f "$PKG/$APP_PATH"
cp -r data "$DIR/data"
ln -s "../$APP_PATH" "$PKG/bin/$APP_CMD"
ln -s "../../../../$APP_PATH" "$PKG/data/deskbar/menu/Applications/${DESKBAR_NAME:-$APP_NAME}"
cp README.md LICENSE "$PKG/documentation/packages/$APP_CMD/"

# 3. .PackageInfo
DESC=$(sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' -e '2,$s/^/\t/' "$DESCRIPTION_FILE")
REQ=""
for r in ${HPKG_REQUIRES_EXTRA:-}; do REQ="$REQ
	$r"; done
cat > "$PKG/.PackageInfo" <<EOI
name			$APP_CMD
version			$VERSION-$REVISION
architecture	$ARCH
summary			"$SUMMARY"
description		"$DESC"
packager		"$PACKAGER"
vendor			"xine for Haiku"
copyrights		{
	"$COPYRIGHT"
}
licenses		{
	"$LICENSE_NAME"
	"GNU GPL font exception"
}
urls			{
	"$HOMEPAGE"
}
provides		{
	$APP_CMD = $VERSION
	app:$APP_NAME = $VERSION
	cmd:$APP_CMD
}
requires		{
	haiku >= r1~beta6$REQ
}
EOI

# 4. Package
rm -f "$OUT"
package create -C "$PKG" "$OUT"
package list -i "$OUT" >/dev/null
echo "Built $OUT"
