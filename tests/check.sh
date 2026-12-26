#!/bin/sh
# Runs every check at once, from the project folder, after a build. Results go to build/checks.
L=build/checks; mkdir -p $L; V="$(pwd -W)/build/full/PluckedSound_artefacts/Release/VST3/Plucked Sound.vst3"; T=build/full/plugin_tests_artefacts/Release/plugin_tests.exe
r() { n=$1; shift; "$@" > "$L/$n.txt" 2>&1; echo "$n: exit $?"; }
r dsp build/full/Release/dsp_tests.exe & r plugin $T & r host build/full/host_test_artefacts/Release/host_test.exe "$V" & r pluginval tools/pluginval/pluginval.exe --strictness-level 10 --validate "$V" &
r trial build/full/Release/trial.exe $L & r picture $T picture $L/ui.png & r picture_small $T picture $L/small.png 0.667 & r picture_chest $T picture $L/chest.png 1 chest & r picture_band $T picture $L/band.png 1 band & r picture_about $T picture $L/about.png 1 about & r picture_ringing $T picture $L/ringing.png 1.5 ringing & wait
grep -h FAIL $L/*.txt; tail -n 1 $L/pluginval.txt
