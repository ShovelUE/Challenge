# Niagara Effect Recipes (UE 5.8)

Practical authoring recipes. Each block: emitter layout + sim type + key modules/behaviors + renderer/material notes. For material blend/dynamic-param detail see `niagara-material-integration.md`; for budgets/bounds see `niagara-performance.md`; for CPU-vs-GPU & communication patterns see `niagara-architecture.md`.

## Conventions & caveats

- **Module display-names are behavioral.** Stack modules (e.g. "Sphere Location", "Add Velocity", "Scale Color", "Gravity Force", "Curl Noise Force") live in Niagara CONTENT (`.uasset` scratch/module scripts), NOT in C++ source, so exact display strings can vary slightly by engine version. Names below describe the FUNCTION — pick the closest module in your version's stack.
- **Renderer classes ARE source-verified (UE 5.8).** UI name -> class:
  - Sprite Renderer -> `UNiagaraSpriteRendererProperties`
  - Mesh Renderer -> `UNiagaraMeshRendererProperties`
  - Ribbon Renderer -> `UNiagaraRibbonRendererProperties`
  - Light Renderer -> `UNiagaraLightRendererProperties`
  - Component Renderer -> `UNiagaraComponentRendererProperties`
- **Sim-type rule:** CPU < 100 particles, GPU > 1,000; measure the middle. Prefer **1 emitter x 1,000 over 10 emitters x 100** — GPU dispatch has fixed per-emitter overhead.
- **Additive materials don't sort** — set Sprite/Ribbon Sort Mode = None (free perf). Only translucent (alpha-blend) needs View-Depth sort.
- **ALWAYS set Fixed Bounds** on the system (and per-emitter for GPU). GPU emitters REQUIRE them or they cull wrong / flicker.
- **Light Renderer (`UNiagaraLightRendererProperties`) is CPU-sim only.** On a GPU emitter it does nothing — use a separate tiny CPU light emitter, OR a Component Renderer (`UNiagaraComponentRendererProperties`) driving a PointLightComponent.
- **Skeletal Mesh GPU sampling = D3D12 only** (Static Mesh sampling is portable). Relevant to blood/gib effects that spawn off a character surface.

## Renderer quick-pick (source-verified classes)

| Look | Renderer | Class | Notes |
|------|----------|-------|-------|
| Flames, smoke, sparks, glow, flash cards | Sprite | `UNiagaraSpriteRendererProperties` | Camera-facing or velocity-aligned/stretch; SubUV flipbooks; the workhorse |
| Debris, gibs, shards, rings, hero chunks | Mesh | `UNiagaraMeshRendererProperties` | Instanced static meshes; opaque; costs more per particle, keep counts low |
| Trails, streaks, swirls, lightning, ribbons of energy | Ribbon | `UNiagaraRibbonRendererProperties` | One ribbon per particle-chain; additive -> Sort None |
| Scene-lighting flash/glow (CPU sim only) | Light | `UNiagaraLightRendererProperties` | CPU emitters only; 1 particle is usually enough |
| Anything needing a real UActorComponent (PointLight, audio, etc.) | Component | `UNiagaraComponentRendererProperties` | GPU-safe light alternative (PointLight); expensive, use sparingly |

---

## Fire (campfire / torch, looping)

5 emitters. Layered translucency + upward buoyancy.

- **Core** (CPU ~30): bright base. Sphere/box small spawn, low velocity up, hot color curve (white->yellow), short life. Sprite, Additive.
- **Flames** (CPU ~60): main body. SubUV flipbook sprite, Add Velocity up + Curl Noise for lick, size-over-life grow-then-shrink, color yellow->orange->dark. Sprite, Additive, camera-facing.
- **Embers** (CPU ~40): rising sparks. Point spawn, upward velocity + Curl Noise + slight Gravity, tiny size, flicker via curve. Sprite, Additive, Sort None.
- **Smoke** (CPU ~25): dark cap above flame. Slow up velocity, large grow-over-life, low opacity, dark gray. Sprite, Translucent (needs sort), SubUV soft.
- **Distortion** (CPU ~15): heat haze. Sprite with refraction/distortion material (no lit color), rise + fade. Sprite, Translucent, distortion material.
- Renderers: Sprite (`UNiagaraSpriteRendererProperties`) x5. Optional 6th CPU Light emitter (`UNiagaraLightRendererProperties`, ~1 particle) flickering orange for scene bounce.
- Material: additive flipbook for flame/core/ember; translucent soft for smoke; distortion for haze. Drive color via Particle Color; flicker via Dynamic Parameter.

## Blood splatter (impact burst)

5 emitters. One-shot, gravity-driven.

- **Droplets** (CPU ~50): cone-out from hit normal, high initial speed + Gravity Force, Collision (die/decal on hit), stretched sprite along velocity. Sprite (velocity-aligned/stretched), Opaque/Masked dark red.
- **Mist** (CPU ~40): fine spray. Cone spawn, drag + short life, soft translucent red. Sprite, Translucent.
- **Gibs/chunks** (CPU ~15): mesh bits. Small mesh instances, gravity + angular velocity (Rotational forces), Collision bounce. Mesh (`UNiagaraMeshRendererProperties`), Opaque.
- **Surface pool/decal seeds** (CPU ~10): droplets that survive collision spawn a decal event or persistent flat sprite on ground. Sprite, Masked.
- **Trails** (CPU ~20): ribbon behind fastest droplets for arc read. Ribbon (`UNiagaraRibbonRendererProperties`), Translucent, Sort None if additive-ish.
- Sim: all CPU (low counts, collision + gravity read better on CPU). GPU only if you push mist into thousands.
- Material: dark-red masked for droplets/gibs, translucent falloff for mist. If sampling character surface for spawn location, Skeletal Mesh GPU sampling is D3D12-only — for CPU emitters use Static Mesh sampling or socket/normal input instead.

## Smoke (ambient plume, looping)

1-2 emitters. Keep it single-emitter for budget.

- **Plume** (CPU ~40): slow upward velocity, Curl Noise for drift, large grow-over-life, opacity ramp in/out, dark->light gray. Sprite, SubUV flipbook, Translucent (View-Depth sort), soft particles ON.
- Optional **wisps** (CPU ~15): thin fast risers for detail.
- Renderer: Sprite (`UNiagaraSpriteRendererProperties`). For volumetric look use 6-way lightmap SubUV material.
- Material: translucent, soft-particle depth fade, subtle receive-lighting via 6-way or normal-mapped sprite. Set Fixed Bounds tall (plumes leave tight bounds fast).

## Muzzle flash (weapon fire, one-shot)

3-4 emitters. Sub-frame lifetime, no bounds guessing — flash is gone in ~2 frames.

- **Flash card** (CPU ~1-3): single big camera-facing sprite, star/flash texture, life ~0.03-0.05s, random roll. Sprite, Additive, Sort None.
- **Muzzle smoke** (CPU ~10): short forward puff, quick fade. Sprite, Translucent.
- **Sparks** (CPU ~20): forward cone, fast, Gravity + short life, stretched. Sprite (velocity-stretch), Additive.
- Optional **flash light** (CPU 1): `UNiagaraLightRendererProperties`, high intensity, life ~0.04s for scene pop.
- Sim: CPU (tiny counts, one-shot). Set Fixed Bounds manually — bursts this short compute bad dynamic bounds.
- Material: additive flash card; drive intensity/color via Dynamic Parameter for weapon variety.

## Sparks (grinder / electrical, burst or loop)

2 emitters. Cheap, additive, stretched.

- **Sparks** (CPU ~60): cone/point spawn, high speed, Gravity Force, Drag, Collision with bounce (restitution < 1), short life, stretched sprite along velocity, hot color->fade. Sprite (velocity-aligned/stretch), Additive, Sort None.
- **Glow/afterglow** (CPU ~20): slower dim trailing motes, no collision. Sprite, Additive.
- Optional **spark trails**: Ribbon (`UNiagaraRibbonRendererProperties`) on a subset for streaks; additive, Sort None.
- Sim: CPU for the collision bounce; go GPU only if raising to thousands (then bounce off GPU distance-field collision, no CPU collision).
- Material: additive, thin stretched sprite, Curve-driven color to cool as they die.

## Explosion (large, one-shot)

8 emitters. The showcase layered burst.

- **Flash** (CPU ~1-3): instant huge additive card, life ~0.05s, first frame. Sprite, Additive, Sort None.
- **Fireball** (GPU or CPU ~60): expanding hot core, fast radial velocity + drag, SubUV fire flipbook, grow-then-fade, white->orange->black. Sprite, Additive.
- **Shockwave** (CPU ~1): single ground-aligned ring mesh or camera-facing sprite scaling outward fast, opacity fade. Mesh (`UNiagaraMeshRendererProperties`) ring OR Sprite; distortion material for the ring pop.
- **Debris** (CPU ~25): mesh chunks, radial + up velocity, Gravity, angular velocity, Collision bounce. Mesh (`UNiagaraMeshRendererProperties`), Opaque, LOD/cull.
- **Smoke** (CPU ~40): rising/expanding dark cloud after fireball, slow drift, long life, grow-over-life. Sprite, Translucent (sort), soft.
- **Embers** (CPU ~50): flung glowing sparks, Gravity + Curl Noise + Drag, flicker, stretched. Sprite, Additive, Sort None.
- **Dust** (CPU ~30): ground-hugging expanding ring of dust kicked outward at base, low, fast-out then settle. Sprite, Translucent.
- **Distortion** (CPU ~15): heat/pressure haze expanding with fireball. Sprite, distortion material, Translucent.
- Optional **light** (CPU 1): `UNiagaraLightRendererProperties` orange flash, decays ~0.3s for scene illumination.
- Sim: mix. Fireball/embers can go GPU if scaled up; debris/shockwave/light stay CPU. Remember 1 big emitter beats many tiny — don't split fireball into 3.
- **Fixed Bounds mandatory** — set generous, explosion expands past any auto-bounds instantly.
- Material: additive for flash/fireball/embers, translucent+soft for smoke/dust, distortion for haze, opaque for debris mesh.

## Dust / debris (footstep, impact kick-up, looping ambient)

2-3 emitters. Ground-anchored, low.

- **Dust puff** (CPU ~25): hemisphere spawn at contact, outward+up low velocity, Drag, grow-over-life, opacity in/out, tan/gray. Sprite, Translucent, soft particles, SubUV.
- **Debris bits** (CPU ~15): small mesh/sprite pebbles, Gravity, angular velocity, Collision. Mesh (`UNiagaraMeshRendererProperties`) or Sprite, Opaque/Masked.
- Optional **fine motes** (CPU ~20): lingering floating dust, Curl Noise drift, long life, very low opacity. Sprite, Translucent.
- Sim: CPU. Ambient dust that fills a big volume and hits thousands -> GPU with Fixed Bounds.
- Material: translucent soft dust; masked/opaque debris. Depth-fade so puffs read against ground.

## Rain (weather, looping, large volume)

2-3 emitters, GPU-first.

- **Raindrops** (GPU ~2,000-10,000): spawn in a box volume above/around camera (Location bound to camera via user param), constant downward velocity + slight wind, stretched sprite along velocity, loop by killing below ground plane or Collision. Sprite (velocity-stretch), Translucent/Masked, Sort None (thin streaks tolerate no sort).
- **Splashes** (CPU ~40 or GPU): on Collision/ground-hit spawn tiny ring/burst. Sprite, Translucent, SubUV ring flipbook. (GPU->CPU splash needs Attribute Reader, not events — events are CPU-only.)
- Optional **mist/fog sheets** (CPU ~15): large faint drifting sprites for atmosphere. Sprite, Translucent.
- Sim: raindrops GPU (this is exactly the >1,000 case; 1 emitter x 10k beats splitting). **Fixed Bounds = box around player**, moved with camera each frame.
- Material: thin translucent streak, camera-facing velocity-stretched; masked for hard drops. Keep overdraw low — thin sprites, no giant soft cards.

## Magic / energy (spell, aura, projectile, looping or one-shot)

3-5 emitters. Additive glow, ribbon trails, mesh core.

- **Core glow** (CPU ~20): bright pulsing center, small, additive, color-cycling via curve. Sprite, Additive, Sort None.
- **Orbiting motes** (CPU ~40): particles on Curl Noise / vortex / orbit-around-point force, additive, flicker. Sprite, Additive.
- **Energy trails** (CPU ~15 ribbons): Ribbon (`UNiagaraRibbonRendererProperties`) following motes or projectile, additive, width-over-life taper, Sort None. Good for swirls/streaks.
- **Runic mesh / shards** (CPU ~10): rotating mesh bits (Mesh `UNiagaraMeshRendererProperties`) with emissive material, angular velocity, orbit. Opaque-emissive or additive-translucent mesh.
- Optional **light** (CPU 1): `UNiagaraLightRendererProperties` colored, pulsing, for scene glow — CPU emitter only; if the rest is GPU, keep this as its own tiny CPU emitter or drive a PointLight via Component Renderer (`UNiagaraComponentRendererProperties`).
- Sim: CPU for typical hero counts; ambient field/aura filling space -> GPU. Curl Noise/vortex forces are the signature look.
- Material: additive emissive for glow/motes/trails; drive hue and pulse via Dynamic Parameter + curves. Distortion sprite optional for a warp/refraction rim.

---

## Sim-type at a glance

| Effect | Default sim | Go GPU when |
|--------|-------------|-------------|
| Fire, smoke, muzzle, sparks, blood, magic (hero) | CPU (counts < 100) | Ambient field fills space & counts push past ~1,000 |
| Dust / debris | CPU | Volumetric ambient dust across a level |
| Explosion | Mixed — fireball/embers scalable to GPU, debris/shockwave/light CPU | Big cinematic blast, fireball/embers in thousands |
| Rain | GPU (2k-10k drops) | Almost always — this is the textbook >1,000 case |

CPU keeps collision/events/light cheap and correct; GPU wins only past the threshold, and one fat emitter beats many thin ones.

## Cross-cutting quick rules

- Split by MATERIAL/behavior, not by whim — every extra emitter is fixed GPU overhead. Merge where one emitter with a curve can do the job.
- Additive layers (flash, fire, embers, sparks, magic) -> Sort Mode None. Only smoke/dust/blood-mist (alpha translucent) pay for View-Depth sort.
- One-shot bursts (muzzle, explosion, blood): set Fixed Bounds by hand — lifetimes are too short for good auto-bounds.
- Light needs: Light Renderer is CPU-sim only; keep flash/glow lights on a 1-particle CPU emitter, or Component Renderer + PointLight when the effect is GPU.
- Character-surface spawn (blood/gibs off a skeletal mesh): GPU Skeletal Mesh sampling is D3D12 only — on other RHIs sample Static Mesh or feed socket/normal via user params.
