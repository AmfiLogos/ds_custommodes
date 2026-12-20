#!/bin/zsh
# Build Units Laboratory (mod id custom-modes; PLAN_V13 section 4 "fixed interfaces"). Output in $OUT (default ../build):
#   custom-modes.dylib      the module: cm_module.c + every custom/<folder>/sources.txt; no link to multiplayer
#                           (title home, My Units, Gallery, Test Fights, Unit Builder). Foreign Expedition and PvP are in
#                           the multiplayer mod since the split (owner 2026-10-20): there is no custom-modes-mp.dylib.
#   mod.json                (with OUT given by the loader build: its mods/custom-modes folder)
# Folder lists: one .c path per line, relative to custom/ ("#" lines and blank lines skipped). Each folder that has a list
# is also an include folder. Lane units owns this script; other lanes edit only their own lists (XM reads the same lists).
# Env: SDK = folder with dsl_sdk.h (default ../sdk), MP_SRC = multiplayer headers (default ../src; mp_api.h for the test
#      commands). MP_DYLIB is not used any more (nothing links multiplayer).
# Called by src/build.sh (rig: next to dsrig.dylib) and by ~/ds_launcher/loader/build.sh (OUT=build/mods/custom-modes).
set -e; H="${0:A:h}"; cd "$H"
OUT=${OUT:-../build}; OUT=${OUT:A}; mkdir -p $OUT
SDK=${SDK:-../sdk}; SDK=${SDK:A}; MP_SRC=${MP_SRC:-../src}; MP_SRC=${MP_SRC:A}
SOLO=(); INC=()
for d in */(N/); do
  d=${d%/}
  [[ -f $d/sources.txt ]] && INC+=(-I$d)
  [[ -f $d/sources.txt ]] && SOLO+=(${(f)"$(grep -v '^[[:space:]]*\(#\|$\)' $d/sources.txt || true)"})
  [[ -f $d/sources_mp.txt ]] && { echo "custom-modes: $d/sources_mp.txt: the multiplayer part moved to the multiplayer mod" >&2; exit 1; }
done
SOLO=(${(u)SOLO})                                       # a file listed by two folders is built once
for f in $SOLO; do [[ -f $f ]] || { echo "custom-modes: listed source $f not found" >&2; exit 1; }; done
CF=(-arch arm64 -mmacosx-version-min=12.0 -O2 -fwrapv -Wall -Wno-unused-function -D_DARWIN_C_SOURCE -I$SDK -I. $INC -I$MP_SRC)   # its own headers before multiplayer's (same names: fe_json.h ...)
# -fwrapv: QuickJS (custom/fights) needs wrapping signed overflow; harmless for the rest
# Cache vendored QuickJS objects into build/libqjs_arm64.a (rebuilt only when QuickJS sources or compiler flags change)
QJS_SRCS=(); APP_SRCS=()
for f in $SOLO; do
  if [[ $f == fights/qjs_*.c ]]; then QJS_SRCS+=($f); else APP_SRCS+=($f); fi
done
QJS_LINK=()
if (( ${#QJS_SRCS} )); then
  QJS_CF=(-arch arm64 -mmacosx-version-min=12.0 -O2 -fwrapv -Wall -Wno-unused-function -D_DARWIN_C_SOURCE -Ifights)
  QJS_DIR=$H/build/qjs_obj; QJS_LIB=$H/build/libqjs_arm64.a; QJS_STAMP_F=$H/build/libqjs_arm64.flags
  QJS_STAMP="${QJS_CF[*]}|$(clang --version | head -1)"
  mkdir -p $QJS_DIR
  QJS_REBUILD=0
  [[ -f $QJS_LIB && -f $QJS_STAMP_F && $(<$QJS_STAMP_F) == $QJS_STAMP ]] || QJS_REBUILD=1
  if (( ! QJS_REBUILD )); then
    for qf in $QJS_SRCS fights/quickjs/*.c(N) fights/quickjs/*.h(N); do
      [[ $qf -nt $QJS_LIB ]] && { QJS_REBUILD=1; break; }
    done
  fi
  if (( QJS_REBUILD )); then
    QJS_OBJS=(); QJS_PIDS=()
    for qf in $QJS_SRCS; do
      qo=$QJS_DIR/${qf:t:r}.o; QJS_OBJS+=($qo)
      nice -n 19 clang $QJS_CF -c $qf -o $qo &
      QJS_PIDS+=($!)
      while (( ${#QJS_PIDS} >= 4 )); do
        wait $QJS_PIDS[1]
        QJS_PIDS=($QJS_PIDS[2,-1])
      done
    done
    for pid in $QJS_PIDS; do wait $pid; done
    libtool -static -o $QJS_LIB.tmp $QJS_OBJS
    mv -f $QJS_LIB.tmp $QJS_LIB
    print -r -- $QJS_STAMP > $QJS_STAMP_F
  fi
  QJS_LINK=($QJS_LIB)
fi
# solo: AppKit / CoreFoundation for the clipboard (units/mu_clip.c), CFNetwork + zlib for wiki short links
nice -n 19 clang $CF -dynamiclib -install_name @rpath/custom-modes.dylib -o $OUT/custom-modes.dylib.tmp cm_module.c $APP_SRCS $QJS_LINK \
  -framework CoreFoundation -framework CFNetwork -lobjc -lz -Wl,-U,_cm_builder_open -Wl,-U,_cm_gallery_pick
codesign -f -s - $OUT/custom-modes.dylib.tmp 2>/dev/null; mv -f $OUT/custom-modes.dylib.tmp $OUT/custom-modes.dylib
if [[ -e $OUT/custom-modes-mp.dylib ]]; then T=$HOME/ToDelete_$(date +%F); mkdir -p $T; mv -f $OUT/custom-modes-mp.dylib $T/custom-modes-mp.dylib.$(date +%H%M%S); fi   # gone since the split (a stale copy would be shipped)
if [[ ${OUT:t} == custom-modes ]]; then
  cp mod.json $OUT/mod.json
  # the language files (lang/<code>.json, read by home/cm_i18n.c): a subfolder, never in mod.json "files" (not hashed)
  if [[ -d lang ]]; then mkdir -p $OUT/lang; for f in lang/*.json(N); do [[ ${f:t} == en.json ]] || cp $f $OUT/lang/; done; fi
  # pictures the windows show (art/, read by path): a subfolder too, never in mod.json "files". Game art stays out of
  # git (.gitignore): it is copied at build time from the wiki site source (DS_WIKI_SITE, default dungeonsettlersdb/site
  # in the home folder). Missing = the card shows without its picture.
  W=${DS_WIKI_SITE:-$HOME/dungeonsettlersdb/site}
  if [[ -f $W/assets/img/tour/sg-dps-map.png ]]; then mkdir -p $OUT/art; cp $W/assets/img/tour/sg-dps-map.png $OUT/art/dps_check.png
  else echo "custom-modes: no DPS check picture (DS_WIKI_SITE/assets/img/tour/sg-dps-map.png): the card shows without it" >&2; fi
fi
echo "built $OUT/custom-modes.dylib (${#SOLO} sources)"
