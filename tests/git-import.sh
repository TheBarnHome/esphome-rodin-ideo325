#!/bin/sh
# Sans argument : vérifie la provenance du C++ généré ; --compile : lie aussi le firmware HA.
set -eu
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
mkdir -p "$src/components/rodin_rf" "$consumer/components/rodin_rf"
cp rodin-rx.yaml "$src/"
cp components/rodin_rf/*.py components/rodin_rf/*.h components/rodin_rf/*.cpp "$src/components/rodin_rf/"
# Deux révisions distinctes : ignorer le pin doit aussi faire échouer le test.
git init -q "$src"
git -C "$src" config user.name Fixture
git -C "$src" config user.email fixture@example.invalid
git -C "$src" add .
git -C "$src" -c commit.gpgsign=false commit -qm pinned
pin=$(git -C "$src" rev-parse HEAD)
cp "$src"/components/rodin_rf/* "$consumer/components/rodin_rf/"
printf '\n// consumer shadow\n' >> "$consumer/components/rodin_rf/rodin_rf.cpp"
printf '\n// unpinned HEAD\n' >> "$src/components/rodin_rf/rodin_rf.cpp"
printf '\ninvalid_unpinned_package: {}\n' >> "$src/rodin-rx.yaml"
git -C "$src" -c commit.gpgsign=false commit -qam unpinned
cp rodin-ha.git.example.yaml "$consumer/esp-vmc.yaml"
printf '%s\n' 'wifi_ssid: fixture' 'wifi_password: fixture-only' \
  "esp_vmc_api_key: $(openssl rand -base64 32)" > "$consumer/secrets.yaml"
esphome -s rodin_repo "file://$src" -s rodin_ref "$pin" compile "$@" "$consumer/esp-vmc.yaml"
cmp components/rodin_rf/rodin_rf.cpp "$consumer/.esphome/build/esp-vmc/src/esphome/components/rodin_rf/rodin_rf.cpp"
printf '%s\n' 'OK: rodin_rf.cpp vient de la révision épinglée, ni du consommateur ni de HEAD.'
