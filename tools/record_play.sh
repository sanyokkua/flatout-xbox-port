#!/bin/bash
# SPDX-License-Identifier: MIT
# Record a play session with a gamepad, for a bit-identical replay (the porting kit's record_play, as in the HP1 port).
#   tools/record_play.sh <game id> <folder> [binary] [VAR=value ...]
#       The game starts in a fresh profile (a new HOME in the folder) on an APFS clone of the game files (GAME_DIR,
#       default game/<id>), with the step lock's proof tools: seed 1234 (<P>_SEED), a step log (one line per race
#       batch, from the first race on) and pad 1 recorded from the first read on: a race by its race batch, the
#       menus by the count of the game's pad reads (FlatOut 2) or by the time since the previous press (FlatOut,
#       whose menus and loads follow the Mac's time: wait for each screen before you press). Drive the menus as you
#       like, race one race or several, then quit
#       with Exit Game in the settings menu (or Cmd+Q). The folder then holds pad.rec, steps.log, log.txt, record.txt
#       (the build used), env.txt (the VAR=value pairs, applied to every replay), settings.ini (the settings the
#       recording ended with: the replay starts with them; change settings only before the first race, if at all)
#       and saves-end/ (the saves the run ended with).
#       SAVES_FROM=<folder of an earlier recording> starts with that recording's saves (saves-end/, else
#       replay-saves-end/), kept as saves-start/; every replay starts with them.
#   tools/record_play.sh --replay <game id> <folder> [binary] [VAR=value ...]
#       Plays pad.rec back with the same build (or another binary): the whole session, menus included.
#       VAR=value pairs run the replay at other settings (FO1_SCALE=400: Resolution Scale 4x). The game is stopped
#       once it played as many race batches as the recording, or after REPLAY_IDLE seconds (default 60; 240 before the
#       first race) without a new one; a replay that leaves the recording is stopped at once. Writes replay.steps.log
#       and replay.log.txt, and prints "IDENTICAL: N ticks over R race start(s)" or the first tick that differs (the
#       state fields before '|' of each step line).
# Each run's HOME and game clone are deleted afterwards. RECOMP_NO_DIALOG=1 keeps a fatal message in the log.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MODE=record
[ "${1:-}" = --replay ] && { MODE=replay; shift; }
[ $# -ge 2 ] || { sed -n '3,25p' "$0" | sed 's/^# \{0,1\}//'; exit 2; }
ID="$1"; OUT="$2"; shift 2
BIN="$ROOT/build/release/$ID/${ID}_recomp"
if [ $# -gt 0 ] && [[ "$1" != *=* ]]; then [ -n "$1" ] && BIN="$1"; shift; fi   # "" keeps the default build
EXTRA=("$@")
for kv in ${EXTRA[@]+"${EXTRA[@]}"}; do case "$kv" in *=*) ;; *) echo "not VAR=value: $kv"; exit 2;; esac; done
PREFIX="$(/usr/bin/python3 -IB -c 'import json,sys; print(json.load(open(sys.argv[1]))["prefix"])' "$ROOT/games/$ID/game.json")"
GAME="${GAME_DIR:-$ROOT/game/$ID}"
[ -f "$GAME/default.xbe" ] || { echo "no game files in $GAME (set GAME_DIR)"; exit 2; }
GAME="$(cd "$GAME" && pwd -P)"
[ -x "$BIN" ] || { echo "no build at $BIN"; exit 2; }
BIN="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
if [ $MODE = record ]; then
    [ -e "$OUT/pad.rec" ] && { echo "$OUT/pad.rec exists: use a new folder"; exit 2; }
    PAD=("${PREFIX}_PAD_RECORD=$OUT/pad.rec"); STEPS="$OUT/steps.log"; LOG="$OUT/log.txt"
    printf '%s\n' ${EXTRA[@]+"${EXTRA[@]}"} > "$OUT/env.txt"
    if [ -n "${SAVES_FROM:-}" ]; then
        SRC="$SAVES_FROM/saves-end"; [ -d "$SRC" ] || SRC="$SAVES_FROM/replay-saves-end"
        [ -d "$SRC" ] || { echo "no saves in $SAVES_FROM"; exit 2; }
        cp -c -R "$SRC" "$OUT/saves-start"
    fi
    echo "$(date '+%F %T') $BIN ($(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo '?'))" > "$OUT/record.txt"
else
    [ -f "$OUT/pad.rec" ] && [ -s "$OUT/steps.log" ] || { echo "no recording in $OUT (pad.rec, steps.log)"; exit 2; }
    # the recording's own VAR=value first, the replay's after them (later ones win)
    if [ -s "$OUT/env.txt" ]; then REC_ENV=(); while IFS= read -r kv; do [ -n "$kv" ] && REC_ENV+=("$kv"); done < "$OUT/env.txt"
        EXTRA=(${REC_ENV[@]+"${REC_ENV[@]}"} ${EXTRA[@]+"${EXTRA[@]}"}); fi
    PAD=("${PREFIX}_PAD_REPLAY=$OUT/pad.rec" RECOMP_FULLSCREEN=0); STEPS="$OUT/replay.steps.log"; LOG="$OUT/replay.log.txt"
fi
RUN="$(mktemp -d "$OUT/run.XXXXXX")"
cleanup() { [ -n "${PID:-}" ] && kill -TERM "$PID" 2>/dev/null; rm -rf "$RUN"; }
trap cleanup EXIT
trap 'exit 130' INT TERM
mkdir "$RUN/home"
cp -c -R "$GAME" "$RUN/game"        # an APFS clone: the game cannot change the original files
# The settings the recording ended with go back in place for a replay; VAR=value overrides them.
if [ $MODE = replay ] && [ -f "$OUT/settings.ini" ] && [ -f "$OUT/settings.path" ]; then
    mkdir -p "$RUN/home/$(dirname "$(cat "$OUT/settings.path")")"
    cp "$OUT/settings.ini" "$RUN/home/$(cat "$OUT/settings.path")"
fi
# Saves: the run keeps them in its own folder (XDG_DATA_HOME, as the installed app's player folder does), so they can
# be kept after the run and given to the next one.
SAVES="$RUN/home/saves"
mkdir -p "$SAVES"
[ -d "$OUT/saves-start" ] && cp -c -R "$OUT/saves-start/." "$SAVES/"
keep_saves() {      # $1: folder name in $OUT
    [ -n "$(ls -A "$SAVES" 2>/dev/null)" ] || return 0
    rm -rf "$OUT/$1"; cp -c -R "$SAVES" "$OUT/$1"
}
rm -f "$STEPS"
cd "$RUN/home"
env HOME="$RUN/home" XDG_DATA_HOME="$SAVES" RECOMP_GAME_DIR="$RUN/game" RECOMP_NO_DIALOG=1 "${PREFIX}_SEED=1234" \
    "${PREFIX}_STEP_LOG=$STEPS" "${PAD[@]}" ${EXTRA[@]+"${EXTRA[@]}"} "$BIN" > "$LOG" 2>&1 &
PID=$!

lines() { [ -f "$1" ] && wc -l < "$1" | tr -d ' ' || echo 0; }
if [ $MODE = record ]; then
    wait "$PID" || true; PID=""
    SET="$(cd "$RUN/home" && find . -path '*/player/settings.ini' -print -quit)"
    if [ -n "$SET" ]; then cp "$RUN/home/$SET" "$OUT/settings.ini"; printf '%s' "${SET#./}" > "$OUT/settings.path"; fi
    keep_saves saves-end
    [ -s "$STEPS" ] || { echo "no race was played; the end of $LOG:"; tail -5 "$LOG"; exit 1; }
    echo "recorded: $OUT ($(lines "$STEPS") race batches, $(lines "$OUT/pad.rec") pad changes)"
    exit 0
fi

# Compare the state fields (before '|') line by line over the recording's complete lines. "live" checks only the lines
# written so far and prints nothing while they agree: a replay that has left the recording is stopped at once.
compare() {
/usr/bin/python3 -IB - "$1" "$OUT/steps.log" "$STEPS" <<'EOF'
import sys
def load(p):
    with open(p, errors='replace') as f:
        text = f.read()
    rows = text.split('\n')
    if rows and rows[-1] == '':
        rows.pop()
    elif rows:
        rows.pop()            # a last line without its newline may be cut short
    return [r.split('|')[0].rstrip() for r in rows]
mode = sys.argv[1]
rec, rep = load(sys.argv[2]), load(sys.argv[3])
race = 0
for i, a in enumerate(rec):
    if a.split(' ')[0] == '0':
        race += 1
    if i >= len(rep):
        if mode == 'live':
            sys.exit(0)
        print(f"replay stopped after {len(rep)} of {len(rec)} ticks (no difference before it)")
        sys.exit(1)
    if rep[i] != a:
        print(f"DIFFER at line {i + 1}: race start #{race}, tick {a.split(' ')[0]}")
        print(f"  recorded: {a}\n  replayed: {rep[i]}")
        sys.exit(1)
if mode != 'live':
    print(f"IDENTICAL: {len(rec)} ticks over {race} race start(s)")
EOF
}

WANT=$(lines "$OUT/steps.log"); IDLE=${REPLAY_IDLE:-60}; last=-1; still=0; t=0
while kill -0 "$PID" 2>/dev/null; do
    n=$(lines "$STEPS")
    [ "$n" -ge "$WANT" ] && break
    if [ "$n" -eq "$last" ]; then still=$((still + 1)); else still=0; last=$n; fi
    # before the first race the boot, the menus and the first load run: up to 240 s
    [ "$still" -ge "$([ "$n" -gt 0 ] && echo "$IDLE" || echo 240)" ] && { echo "no new tick for $still s: stopping the replay"; break; }
    t=$((t + 1))
    if [ $((t % 5)) -eq 0 ] && [ "$n" -gt 0 ] && ! compare live; then
        echo "the replay has left the recording: stopped at tick line $n"
        kill -TERM "$PID" 2>/dev/null || true; wait "$PID" 2>/dev/null || true; PID=""
        keep_saves replay-saves-end
        exit 1
    fi
    sleep 1
done
kill -TERM "$PID" 2>/dev/null || true; wait "$PID" 2>/dev/null || true; PID=""
keep_saves replay-saves-end
compare final
