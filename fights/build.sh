#!/bin/zsh
# Build the Test Fights / Gallery code from the same lists the module build reads (custom/fights/sources.txt,
# custom/gallery/sources.txt), with the module's flags, then the test tools and a solo test dylib (link check).
# Output in <repo>/build_c4/ (git-ignored). usage: custom/fights/build.sh [win]   (win = llvm-mingw cross compile check)
set -e
# R = the ds_multiplayer root (headers src/ sdk/, build output): MP_ROOT, else the parent folder when this repo sits in it as custom/, else ~/ds_multiplayer
H=${0:A:h}; C=${H:h}; R=${MP_ROOT:-${C:h}}; [[ -n $MP_ROOT || -f $R/src/mp_api.h ]] || R=$HOME/ds_multiplayer; B=$R/build_c4; mkdir -p $B/obj $B/objwin
# the engine, cache and gallery client only (the game windows need custom/home + custom/units: custom/build_module.sh)
SRCS=($(cat $C/fights/sources.txt $C/gallery/sources.txt | grep -v -E 'cm_win|cm_work|cm_gtip|cm_prefs|tf_|gal_ui') fe/fe_json.c units/test/dsi_impl.c)   # dsi_impl: the TR tables (English)
# same as custom/build_module.sh CF (+ -fwrapv, which QuickJS needs)
CF=(-O2 -Wall -Wno-unused-function -fwrapv -I$R/sdk -I$C -I$C/fe -I$C/pvp -I$C/units -I$R/src)
obj() { print -r -- ${1//\//_}; }
if [[ $1 == win ]]; then
  TC=~/tools/llvm-mingw/bin/x86_64-w64-mingw32-clang
  for s in $SRCS; do
    o=$B/objwin/$(obj ${s:r}).o
    [[ $o -nt $C/$s && $o -nt $H/sg_prelude.js && $o -nt $H/sg_glue.js && $o -nt $C/units/pvp_wiki_tables.h && $o -nt $C/units/pvp_unit_tables.h && $o -nt $C/units/mu_card_tables.h ]] || nice -n 19 $TC $CF -D__USE_MINGW_ANSI_STDIO -c $C/$s -o $o
  done
  echo "win objects ok: $B/objwin"
  exit 0
fi
CF=(-arch arm64 -mmacosx-version-min=12.0 -D_DARWIN_C_SOURCE $CF)
OBJS=()
for s in $SRCS; do
  o=$B/obj/$(obj ${s:r}).o; OBJS+=($o)
  [[ $o -nt $C/$s && $o -nt $H/sg_prelude.js && $o -nt $H/sg_glue.js && $o -nt $C/units/pvp_wiki_tables.h && $o -nt $C/units/pvp_unit_tables.h && $o -nt $C/units/mu_card_tables.h ]] || nice -n 19 clang $CF -c $C/$s -o $o &
  while (( $(jobs | wc -l) >= 4 )); do sleep 0.2; done
done
wait
for o in $OBJS; do [[ -f $o ]] || { echo "missing $o" >&2; exit 1; }; done
# solo dylib of these files: proves they link with no multiplayer and no game symbols
nice -n 19 clang $CF -dynamiclib -o $B/fights_solo_check.dylib $OBJS -lm
clang $CF -o $B/sg_cli $H/test/sg_cli.c $OBJS -lm
clang $CF -o $B/sg_cache_test $H/test/sg_cache_test.c $OBJS -lm
clang $CF -o $B/gal_test $C/gallery/test/gal_test.c $OBJS -lm
clang $CF -o $B/wikisave_test $H/test/wikisave_test.c $H/tf_wikisave.c $C/fe/fe_json.c
# World units: a save's units through the generator (test/run_saveunits.sh)
clang $CF -o $B/saveunits_test $H/test/saveunits_test.c $OBJS $C/units/{mu_save,mu_worlds,myunits,pvp_wiki,pvp_build,mu_card}.c $C/fe/fe_save.c -lz -lm
echo "built: $B/sg_cli $B/sg_cache_test $B/gal_test $B/wikisave_test $B/saveunits_test $B/fights_solo_check.dylib"
