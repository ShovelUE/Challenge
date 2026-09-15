# recipes.md — cutting generated masters to spec

ffmpeg-first (works everywhere). `sips` shown only where it's a shorter macOS one-liner.
Generated masters are oversized on purpose; every recipe here crops **down**.

## Exact-size cover crop (the workhorse)

Scale-to-cover then centre-crop — same semantics as CSS `object-fit: cover`, so what you crop is what
the browser would have shown. Never letterbox, never squash.

```sh
# 1920x1080 master -> a 590x332 card
ffmpeg -y -i master.jpg \
  -vf "scale=590:332:force_original_aspect_ratio=increase,crop=590:332" \
  -q:v 2 card.jpg
```

Off-centre subject? Bias the crop instead of re-rolling the image:

```sh
# keep the top third (crop x=centre, y=10% down)
-vf "scale=590:332:force_original_aspect_ratio=increase,crop=590:332:(iw-590)/2:(ih-332)*0.1"
```

## One master → every aspect

Generate **one 1920×1080 master per slot**, cut the whole family from it. One art direction survives
every platform; a subject centred in the master survives every crop.

```sh
for spec in "1200x630:og" "1080x1080:square" "590x332:card" "400x400:tile"; do
  size=${spec%%:*}; name=${spec##*:}; wh=$(echo "$size" | tr 'x' ':')
  ffmpeg -y -i master.jpg -vf "scale=${wh}:force_original_aspect_ratio=increase,crop=${wh}" \
    -q:v 2 "out-${name}.jpg"
done
```

## srcset ladder

```sh
ffmpeg -y -i master.jpg -vf "scale=400:400:force_original_aspect_ratio=increase,crop=400:400"     -q:v 2 tile.jpg
ffmpeg -y -i master.jpg -vf "scale=1200:1200:force_original_aspect_ratio=increase,crop=1200:1200" -q:v 2 tile@2x.jpg
```

```html
<img src="tile.jpg" srcset="tile.jpg 400w, tile@2x.jpg 1200w" sizes="(max-width:700px) 100vw, 400px">
```

## Poster frame

A `<video>` wants a poster or the hero flashes black on load. Pull it from the clip itself so it
matches frame-for-frame — don't reuse the reference still (the model moved the subject).

```sh
ffmpeg -y -ss 0.5 -i hero.mp4 -frames:v 1 -q:v 2 poster.jpg
```

## Seamless loop (last frame == first frame)

Crossfades the tail back into the head, so the wrap is invisible. Costs `X` seconds of runtime.

```sh
IN=hero.mp4; X=0.6                                    # crossfade length
D=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$IN")
OFF=$(python3 -c "print(round($D - 2*$X, 3))")        # xfade start

ffmpeg -y -i "$IN" -filter_complex \
  "[0:v]split[a][b];\
   [a]trim=start=${X},setpts=PTS-STARTPTS[main];\
   [b]trim=end=${X},setpts=PTS-STARTPTS[head];\
   [main][head]xfade=transition=fade:duration=${X}:offset=${OFF}[v]" \
  -map "[v]" -an -c:v libx264 -pix_fmt yuv420p -movflags +faststart loop.mp4
```

Output runs `D - X`. Verify the wrap by comparing first and last frame:

```sh
ffmpeg -y -v error -i loop.mp4 -frames:v 1 first.png
ffmpeg -y -v error -sseof -0.05 -i loop.mp4 -update 1 last.png
# psnr logs at INFO — do NOT pass -v error here or it prints nothing
ffmpeg -i first.png -i last.png -filter_complex psnr -f null - 2>&1 | sed -n 's/.*average:\([0-9.]*\).*/\1/p'
# >30 = the wrap is clean. A low number means X is too short for how much the shot moves — raise it.
```

## Unconditional audio strip

Autoplaying hero video must be muted, and several video models emit an audio track with **no off
switch** (see SKILL.md traps). Don't *assume* the clip is silent — make it silent:

```sh
ffmpeg -y -i in.mp4 -c:v copy -an hero.mp4      # -an: drop every audio stream, no re-encode of video
```

Then assert it (below). `autoplay muted loop playsinline` in the markup is belt *and* braces.

## Low-bitrate preview

For embedding the set in a review page without shipping 5 MB per card.

```sh
ffmpeg -y -i hero.mp4 -vf "scale=832:-2" -c:v libx264 -crf 32 -preset slow \
  -pix_fmt yuv420p -an -movflags +faststart preview.mp4
```

## Contact sheet (the pick step)

Fan-out gives you M variants per slot. Tile them into one image, look once, choose.

```sh
ffmpeg -y -pattern_type glob -i 'img_*.jpg' \
  -filter_complex "scale=320:180:force_original_aspect_ratio=increase,crop=320:180,tile=4x3" \
  -frames:v 1 sheet.png
```

Read `sheet.png` back to actually look at it. Model id is in each generated filename
(`img_<NN>_<model>.<ext>`) — keep that mapping when you name the picks.

## Preview page

A card only fails **in situ**. Rebuild the target layout — real aspect, real corner radius, real
scrim, real page background — drop the set in, publish as an Artifact, look at it.

```html
<div class="grid">
  <figure><img src="cards/card-01.jpg" alt=""><figcaption>Title sits here</figcaption></figure>
</div>
<style>
  .grid { display:grid; grid-template-columns:repeat(auto-fit,minmax(280px,1fr)); gap:16px; }
  figure { position:relative; margin:0; border-radius:16px; overflow:hidden; aspect-ratio:16/9; }
  img { width:100%; height:100%; object-fit:cover; display:block; }
  figcaption { position:absolute; inset:auto 0 0 0; padding:16px;
               background:linear-gradient(transparent, rgba(16,16,20,.85)); }
</style>
```

This is where you catch the two failures a contact sheet hides: art that dies against the page
background, and junk baked into the band where the title lands.

## Verification

Assert; don't eyeball. Every line should be silent (no output = pass) or print the expected number.

```sh
# exact dimensions, per file
ffprobe -v error -select_streams v -show_entries stream=width,height -of csv=p=0 cards/card-01.jpg
sips -g pixelWidth -g pixelHeight cards/*.jpg          # macOS shorthand for a whole dir
magick identify -format '%f %wx%h\n' cards/*.jpg       # any OS (ImageMagick 7)

# hero: resolution, fps, duration
ffprobe -v error -select_streams v -show_entries stream=width,height,r_frame_rate \
        -show_entries format=duration -of csv=p=0 hero.mp4

# hero has ZERO audio streams  -> must print 0
ffprobe -v error -select_streams a -show_entries stream=index -of csv=p=0 hero.mp4 | grep -c . || true
```
