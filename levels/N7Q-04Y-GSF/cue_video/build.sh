#!/bin/sh
# Rebuild the follow-along video, the play-along cut (video and audio) and the voice auditions from the recording.
# Usage: sh levels/N7Q-04Y-GSF/cue_video/build.sh [work dir]          (default: $TMPDIR/lock_cue; about 250 MB there while it runs)
# Needs: extracted/video/lock_hand_playable.mp4 and extracted/record/lock_hand_playable/ (the recording and its
# timing), .venv (numpy), ffmpeg, swiftc, say. Everything runs at reduced priority, one encode at a time.
set -eu
P=$(cd "$(dirname "$0")/../../.." && pwd); C=$P/levels/N7Q-04Y-GSF/cue_video
WORK=${1:-${TMPDIR:-/tmp}/lock_cue}
VOICE=${VOICE:-Daniel}
SRC=$P/extracted/video/lock_hand_playable.mp4
OUT=$P/extracted/video
FF="nice -n 10 ffmpeg -hide_banner -v error -y"
mkdir -p "$WORK" "$OUT"

echo "== landing table (two methods)"
nice -n 10 "$P/.venv/bin/python" -I "$C/landings.py" "$WORK"

echo "== cues, voice ($VOICE), metronome, mixes"
nice -n 10 "$P/.venv/bin/python" -I "$C/cues.py" "$WORK" "$VOICE"

echo "== renderer"
xcrun swiftc -O -o "$WORK/render" "$C/render.swift"

encode() {   # encode <timeline> <mix.wav> <out.mp4>
    $FF -i "$SRC" -map 0:v:0 -vf "scale=in_color_matrix=bt709:in_range=tv,format=bgra" -f rawvideo -pix_fmt bgra - |
        nice -n 10 "$WORK/render" "$1" |
        $FF -f rawvideo -pix_fmt bgra -s 1920x1080 -framerate 60 -i - -i "$2" -map 0:v -map 1:a \
            -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" \
            -c:v libx264 -preset medium -crf 18 -profile:v high -pix_fmt yuv420p \
            -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv \
            -c:a aac -b:a 256k -movflags +faststart "$3"
}
echo "== follow-along video"
encode "$WORK/timeline_follow.json" "$WORK/follow_mix.wav" "$OUT/lock_hand_follow_along.mp4"
echo "== play-along video"
encode "$WORK/timeline_play.json" "$WORK/play_mix.wav" "$OUT/lock_hand_play_along.mp4"
echo "== play-along audio and auditions"
$FF -i "$WORK/play_mix.wav" -c:a aac -b:a 256k -movflags +faststart "$OUT/lock_hand_play_along.m4a"
for v in Daniel Samantha Moira Karen; do
    $FF -i "$WORK/audition_$v.wav" -c:a aac -b:a 256k -movflags +faststart "$OUT/lock_hand_follow_along_audition_$v.m4a"
done

echo "== checks on the finished files"
nice -n 10 "$P/.venv/bin/python" -I "$C/verify.py" "$WORK"
