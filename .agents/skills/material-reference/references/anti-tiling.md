# Anti-Tiling Techniques (UE 5.8)

Break up the visible repetition of a tiled texture. Ordered cheapest → most expensive. All are shader techniques (Custom HLSL / material graph), NOT built-in engine nodes — you author them.

Sibling docs: `hlsl-custom-node-guide.md` (Custom node fields + sampling idiom), `material-performance.md` (budgets, sampler math).

## Custom-node sampling idiom

Texture sampling inside a Custom node uses the material's own helper, not raw `Tex.Sample`:

- `MaterialFloat4 Texture2DSample(Texture2D Tex, SamplerState Sampler, float2 UV)` — defined in `Common.ush`, the same call `MaterialTemplate.ush` emits everywhere.
- Feed a **Texture Object** (or Texture Object Parameter) into a Custom input named e.g. `Tex`. UE auto-generates the companion sampler symbol as `<InputName>Sampler` → `TexSampler`. So: `Texture2DSample(Tex, TexSampler, UV)`.
- Mip-explicit variants exist: `Texture2DSampleBias(Tex,Samp,UV,bias)`, `Texture2DSampleGrad(Tex,Samp,UV,ddx,ddy)`, `Texture2DSampleLevel(...)`. Return type is always `MaterialFloat4`.
- `MaterialFloat == half`. Use `MaterialFloat`/`MaterialFloat2` for locals so mobile stays half-precision. Set Output Type = CMOT Float4 for a color result.
- Sampling the SAME texture N times reuses ONE sampler slot but adds N fetches (instructions + bandwidth). Separate textures (detail, macro mask) each consume a slot vs the **16-sampler limit** — set their Sampler Source = `Shared: Wrap`.

## 1. Iq 2-sample offset — DEFAULT (~15 instructions)

Inigo Quilez's "texture repetition" trick. Cheapest *proper* anti-tiling: two shifted samples of one texture, blended so the seam hides in the noise. One texture, one sampler, two fetches.

Idea: derive a low-frequency variation value `k`, use it to pick two "virtual" pattern instances (indices `ia`/`ib`), offset each sample by a per-index hash, blend by the fractional part.

```hlsl
// Inputs: UV (float2), Tex (Texture2D object). TexSampler auto-generated from Tex.
// Output Type: CMOT Float4
MaterialFloat2 uv = UV;

// Low-freq variation signal. IQ samples a noise texture at 0.005*uv;
// this hashes a coarse cell instead → no extra fetch.
MaterialFloat k = frac(sin(dot(floor(uv * 0.25), MaterialFloat2(127.1, 311.7))) * 43758.5453);

MaterialFloat index = k * 8.0;
MaterialFloat f  = frac(index);
MaterialFloat ia = floor(index);
MaterialFloat ib = ia + 1.0;

// Per-instance UV offset. Any hash works; sin() is cheap + continuous.
MaterialFloat2 offa = sin(MaterialFloat2(3.0, 7.0) * ia);
MaterialFloat2 offb = sin(MaterialFloat2(3.0, 7.0) * ib);

MaterialFloat4 cola = Texture2DSample(Tex, TexSampler, uv + offa);
MaterialFloat4 colb = Texture2DSample(Tex, TexSampler, uv + offb);

// Bias the blend by per-sample luminance diff so the transition sits on similar values.
MaterialFloat blend = smoothstep(0.2, 0.8, f - 0.1 * (cola.x - colb.x));
return lerp(cola, colb, blend);
```

- Derivatives stay correct: both samples share the original UV gradient, so mips/anisotropy are fine (no `SampleLevel` needed).
- Tune the `* 0.25` (variation cell size) and `* 8.0` (instance count) for the surface. Bigger cell = coarser break-up.
- Works for albedo, roughness, AO. For normals, run the same offsets and re-normalize; do NOT blend two normals naively (renormalize after lerp).
- Fails on strong directional features (planks, bricks) where the shift is obvious — use hex tiling or a bespoke pattern there.

## 2. Macro variation (low-freq multiply / overlay)

Cheapest of all — 1 extra fetch. Kills the *value uniformity* that reads as tiling even when the pattern itself is hidden. Does NOT remove geometric repetition.

- Sample a large seamless grayscale noise at very low tiling (`UV * 0.02..0.08`), Sampler Source `Shared: Wrap`.
- Multiply it onto BaseColor/AO, or overlay-blend for contrast:
  `overlay = base < 0.5 ? 2*base*macro : 1 - 2*(1-base)*(1-macro)`
- Also drive subtle Roughness offset (`± 0.1 * (macro-0.5)`) — variation in specular response sells it more than albedo alone.
- Great as a cheap first pass; stack under any other technique.

## 3. Detail overlay (detail texture, different scale)

Adds close-up crispness so the base can be lower-res / lower tiling — indirectly reduces perceived repeat. Separate texture → costs a sampler slot.

- Sample a tileable detail albedo/normal at high frequency (`UV * 8..24`).
- Blend detail normal via UDN / Reoriented Normal Mapping; overlay detail albedo at low strength.
- Fade by camera distance (`PixelDepth`/`saturate`) so far pixels skip the detail fetch cost.
- Engine ships a `DetailTexturing` material function as a starting point.

## 4. Hex tiling (Heitz–Neyret) — large surfaces, higher cost

"High-Performance By-Example Noise using a Histogram-Preserving Blending Operator" (Heitz & Neyret 2018). Use when the 2-sample trick STILL shows structure across a big continuous surface (landscape, large wall).

- Partition UV into a hexagonal grid; each hex samples the texture with a random per-hex offset (and optional rotation).
- Blend the 3 overlapping hexes with weights. Naive lerp lowers contrast → apply histogram-preserving blend: variance-correct the sum, or (for exact contrast) an inverse-histogram / T-invariant lookup texture.
- Cost: **~3 fetches** of the same texture + weight/rotation math → notably heavier than 2-sample. Still one sampler slot (same texture), but watch the instruction budget (Opaque < 150; see `material-performance.md`).
- No native UE hex-tile node — implement in a Custom node or material function. Per-layer hex tiling on a landscape multiplies fetch cost fast; keep an eye on the 16-sampler limit if layers use distinct textures.

## 5. FluidNinja texture recommendations

FluidNinja / FluidNinja LIVE bakes seamless, tileable noise, flow and motion-vector textures — good sources for the passes above:

- Use its **seamless/tileable** exports for the macro-variation mask (§2); single-channel, low-res (256–512) is plenty for low-freq data.
- Flowmap RG → drive a domain-warp: offset UV by `(flow.rg*2-1) * strength` before the tiled sample, optionally scrolled by Time for organic animated break-up.
- Curl-noise / turbulence exports make better warp fields than plain value noise (divergence-free, no pinching).
- Pack masks into unused channels; keep Sampler Source `Shared: Wrap` so they don't eat sampler slots.

## Decision checklist

- Pattern repeats at mid distance, single texture, need it gone → **Iq 2-sample** (default).
- Only brightness/color sameness reads as tiling → **macro variation** (cheapest, 1 fetch).
- Base looks soft/low-res up close → **detail overlay** (+ optionally macro).
- Huge continuous surface, 2-sample still structured, budget allows → **hex tiling**.
- Want animated / organic break-up → **domain warp** with a FluidNinja flowmap.
- Tight instruction OR sampler budget → macro variation only; avoid multi-sample.
- Strong directional pattern (planks/bricks/tiles) → 2-sample offset is visible; prefer hex tiling or a purpose-built non-repeating layout.
- Normal maps → apply the same offsets, then renormalize; never blend normals raw.
- Landscape → macro variation + detail per layer is cheap; hex tiling per layer is costly (fetches × layers, sampler limit 16).
