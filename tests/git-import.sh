#!/bin/sh
# Sans argument : vérifie la provenance du C++ généré ; --compile : lie aussi le firmware HA.
set -eu
example=rodin-ha.git.example.yaml
modules=rodin_rf
packages=rodin-rx.yaml
if [ "${1:-}" = --active ]; then
  shift
  example=rodin-controls-ha.git.example.yaml
  modules='rodin_rf rodin_controls'
  packages='rodin-rx.yaml rodin-controls.yaml rodin-boost.yaml'
fi
case "$*" in
  '') set -- --only-generate ;;
  --compile) set -- ;;
  *) exit 2 ;;
esac
cd "$(dirname "$0")/.."
fixture=$(mktemp -d "${TMPDIR:-/tmp}/rodin-import.XXXXXXXX")
trap 'rm -rf "$fixture"' EXIT
src=$fixture/source
consumer=$fixture/consumer
for m in $modules; do
  mkdir -p "$src/components/$m" "$consumer/components/$m"
  cp components/"$m"/*.py components/"$m"/*.h components/"$m"/*.cpp "$src/components/$m/"
done
cp $packages "$src/"
# Deux révisions distinctes : ignorer le pin doit aussi faire échouer le test.
git init -q "$src"
git -C "$src" config user.name Fixture
git -C "$src" config user.email fixture@example.invalid
git -C "$src" add .
git -C "$src" -c commit.gpgsign=false commit -qm pinned
pin=$(git -C "$src" rev-parse HEAD)
for m in $modules; do
  cp "$src/components/$m/"* "$consumer/components/$m/"
  printf '\n// consumer shadow\n' >> "$consumer/components/$m/$m.cpp"
  printf '\n// unpinned HEAD\n' >> "$src/components/$m/$m.cpp"
done
printf '\ninvalid_unpinned_package: {}\n' >> "$src/rodin-rx.yaml"
git -C "$src" -c commit.gpgsign=false commit -qam unpinned
cp "$example" "$consumer/esp-vmc.yaml"
printf '%s\n' 'wifi_ssid: fixture' 'wifi_password: fixture-only' \
  "rodin_active_chan: '0x12'" "esp_vmc_api_key: $(openssl rand -base64 32)" > "$consumer/secrets.yaml"
esphome -s rodin_repo "file://$src" -s rodin_ref "$pin" compile "$@" "$consumer/esp-vmc.yaml"
generated="$consumer/.esphome/build/esp-vmc/src/esphome"
for m in $modules; do
  cmp "components/$m/$m.cpp" "$generated/components/$m/$m.cpp"
  printf 'OK: %s.cpp vient de la révision épinglée.\n' "$m"
done
if [ "$example" = rodin-controls-ha.git.example.yaml ]; then
  for flag in USE_RODIN_BOOST_SHARED_GATE USE_RODIN_REQUIRE_SHARED_BOOST_GATE USE_OTA_ENCRYPTION_REQUIRED; do
    grep -qw "$flag" "$generated/core/defines.h" || { printf 'Manque %s\n' "$flag" >&2; exit 1; }
  done
fi
