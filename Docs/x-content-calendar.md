# Shovel — X / Twitter content calendar (2026-09-05 → 2026-09-18)

Ready-to-post copy for @ShovelUE covering the next two weeks, plus the pre-flight fixes that have
to land before the first link goes out. Grounded in what actually ships today: **plugin v0.28.0**
(2026-08-23), UE 5.7 + UE 5.8, Win64 + macOS, **1,750+ editor actions / 35+ MCP namespaces / 38
Claude Code skills / 0 external dependencies**, $14.99/mo, 7-day no-card trial.

Companion to `marketing.md` (§3E names the native X thread as the Tier-2 launch asset) and
`outreach-templates.md`. Numbers here come from `themes/shovel/classes/SkillData.php` — the single
source of truth — and from the live `GET /wp-json/shovel/v1/releases`.

> **What I could not verify: the account itself.** x.com blocks unauthenticated reads (402/403),
> every Nitter mirror is dead and XCancel was shut down by X Corp. in August. So I could not read
> @ShovelUE's bio, follower count, or existing posts. This calendar is written for a **cold-start
> account** — which the evidence supports: shovel.to links to no social account anywhere in its
> markup, the theme emits no `twitter:site`, and `marketing.md` §8 still lists "stand up X account"
> as a Days 1–30 task. **If the account already has an audience and a posting history, re-order
> around what already worked and drop the Day-1 introduction posts.**

---

## 0. Pre-flight — fix before the first link goes out

Posting into these is throwing away the traffic.

1. **`/license/` still sells the old product.** The live pricing page says "**1,450+** editor
   actions" and "**33** ready-made Claude Code skills". The site everywhere else says 1,750+ and 38.
   Every tweet below drives at the trial, and the page it lands on undersells by 300 actions and 5
   skills. Fix: run `tests/update-product-description.php` (the 1.6.0 changelog entry exists exactly
   for this — the bullets live in the WooCommerce product description, not in the theme).
2. **`twitter:site` is missing.** OG + `twitter:card` (summary_large_image) now ship correctly,
   `og:image` is the hero poster at 1920×1080 — all good. But no `twitter:site` / `twitter:creator`
   meta, so unfurled cards don't attribute the account and don't earn a profile click. One line in
   the theme's head metadata.
3. **No social links on the site.** Zero `x.com` / `discord` / `youtube` hrefs in the homepage
   markup. Traffic flows one way only. `marketing.md` backlog #9 — settings-driven footer links.
4. **UTM everything.** Every link below should carry `?utm_source=x&utm_medium=social&utm_campaign=<slug>`.
   Without download counting + attribution (backlog #1) you cannot tell whether any of this worked.
5. **Pin a post.** Day 1's thread is the pin until something outperforms it.
6. **Profile basics**: bio = "Unreal Engine plugin + MCP server. Point Claude Code or Cursor at your
   project and let it build. 1,750+ editor actions. UE 5.7/5.8." · link = shovel.to (UTM'd) ·
   header image = a still from `hero.mp4` · location field = "Play-In-Editor".
7. **Verify before you claim seats.** `seat_limit` defaults to 3 in code but the live value isn't
   published on `/license/`. Don't tweet a seat count until you've read the production setting.

---

## 1. Ground rules for this account

- **Native video wins, links lose.** Upload the mp4 to X directly. Never put the link in the first
  post of a thread — put it in the last reply, or in a self-reply on a single post.
- **The money shot is always the same**: prompt on the left, editor doing the thing on the right,
  PIE proof at the end. 15–45 seconds. No intro card, no music bed, no logo sting — the first frame
  should already be the editor.
- **Show, don't promise.** This audience punishes marketing-speak faster than any other. Every claim
  below is one you can film.
- **Uncut or say it's cut.** If a clip is sped up, put `4×` in the corner. One caught exaggeration
  costs more than a week of posts.
- **Hashtags**: 1–2 max, at the end. `#UE5` and `#gamedev` carry; `#screenshotsaturday` only on
  Saturdays; `#unrealengine` on the tech-art posts. Never `#AI`.
- **Reply to everything** for the first hour after posting — early replies are the whole algorithm.
- **Best windows** for this audience (UE devs + AI-tooling crowd, US/EU split): 9–11am ET and
  3–5pm ET on weekdays; Saturday late morning ET for #screenshotsaturday.
- All copy below is ≤280 characters so it posts from any account tier.

---

## 2. The 14-day calendar

One anchor post per day. Threads on Day 3 and Day 10. Weekends are lighter and community-facing.

---

### Sat 2026-09-05 — #screenshotsaturday · landscape

**Media:** 20–30s screen capture — type the prompt, cut to the sculpted terrain, orbit once.

> "Make me a foggy alpine valley with a river cutting through it, erode the slopes."
>
> Then it sculpts, erodes, paints weight layers, and drops the grass. 34 landscape actions, one
> sentence.
>
> #screenshotsaturday #UE5

**Reply (self-thread, carries the link):**
> Shovel is an Unreal plugin + MCP server — Claude Code, Cursor, any MCP client. 7-day trial, no
> card: shovel.to

---

### Sun 2026-09-06 — poll · low effort, high reply volume

**Media:** none. Polls are for building the reply habit and seeding Monday's thread.

> Unreal devs: which discipline eats the most time you'd rather spend on design?
>
> · Blueprint plumbing
> · Animation setup
> · Niagara / materials
> · UI + save systems

**Follow-up (post ~4h later, quoting your own poll):**
> Whichever one you picked, that's the one Shovel was built for. All four, actually — 1,750+ editor
> actions across every domain in the engine.

---

### Mon 2026-09-07 — ★ ANCHOR THREAD #1 · the introduction (pin this)

Full copy in §3. This is the flagship post — the one `marketing.md` §3E calls the Tier-2 launch
asset. Post it natively with the best 45-second clip on tweet 1.

---

### Tue 2026-09-08 — PIE verification · the differentiator nobody else has

**Media:** split screen — assertion list on the left, PIE session running on the right, green
pass/fail table at the end.

> Most AI coding tools stop at "it compiled."
>
> Shovel plays the game. One PIE session, typed assertions — did the ability apply, did the enemy
> aggro inside 2s, did the HUD show the right number — sampled every frame, deterministic
> pass/fail.
>
> Assert on state, not screenshots.

**Reply:**
> It reads real runtime state: UPROPERTYs, GAS attributes, AI blackboard keys, animation variables,
> live UMG text. Screenshots stay reserved for the genuinely visual questions — lighting, materials,
> VFX.

---

### Wed 2026-09-09 — ★ the crash-fix clip · highest-ceiling post of the two weeks

**Media:** the single most important asset to film. Uncut, one take: editor crashes → crash dialog
still on screen → agent reads the dump over MCP → diagnoses → fixes → restarts the editor → PIE
runs clean. If you only shoot one video this fortnight, shoot this one.

> The editor crashed and the AI fixed it before I closed the dialog.
>
> A fatal-error hook writes the dump — stack, error, recent log — and Shovel hands it to your agent
> over MCP while the crash box is still up. It diagnoses, patches, restarts the editor, and carries
> on.
>
> Uncut:

**Reply:**
> The report leads with the verdict — is this crash fresh, where did it come from, which module is on
> top — instead of making the model wade through 8KB of stack. Compact mode trims a 400-frame dump to
> under two.

---

### Thu 2026-09-10 — newsjack · Epic shipped MCP in 5.8, be the honest answer

The single highest-intent search moment available right now: UE 5.8 ships an experimental MCP
server, and every UE dev is currently asking "is this good yet?" Answer it straight — do not
trash Epic. Quote-tweet @UnrealEngine's 5.8 MCP announcement if it's still circulating.

> UE 5.8 ships an experimental MCP server — genuinely good news, it makes "drive the editor with an
> agent" a normal thing to want.
>
> Epic's own docs say many features are incomplete. Ours is the same idea, four years of surface
> area deeper: 1,750+ actions, 35+ namespaces.

**Reply:**
> Spawn actors, set up lighting, make material instances, poke Slate — that's roughly Epic's current
> toolset. Shovel's mesh/level namespace alone is 259 actions. Game AI is 230. Animation 205. Both
> are HTTP-on-loopback, so you can run them side by side.

---

### Fri 2026-09-11 — setup speed · kill the "this'll take an afternoon" objection

**Media:** real-time, no cuts, on-screen timer. Unzip → restart → drop `.mcp.json` → `shovel_discover()`
→ first Blueprint built. If it's under 90 seconds, put the timer on screen.

> Zero to first AI-built Blueprint, real time:
>
> 1. Unzip into your project's Plugins folder
> 2. Restart the editor
> 3. Drop one `.mcp.json` in the project root → localhost:9417/mcp
> 4. `shovel_discover()`
>
> Pure C++, embedded HTTP server. No Python sidecar, nothing else to install.

**Reply:**
> The auto-reconnect proxy keeps the session alive across editor restarts and Live Coding patches —
> your agent doesn't lose its connection every time it rebuilds.

---

### Sat 2026-09-12 — #screenshotsaturday · mesh terrain (caves and overhangs)

**Media:** flythrough of a 5.8 Mesh Partition terrain with a cave carved through it. This one is
visually distinct from every other UE MCP demo out there.

> Heightmaps can't do caves.
>
> UE 5.8's Mesh Partition terrain can — true 3D terrain, overhangs, boolean carving, a full modifier
> stack. Shovel drives all 13 of those actions, so your AI can dig.
>
> #screenshotsaturday #unrealengine

---

### Sun 2026-09-13 — builder's note · for the MCP protocol crowd

Lower reach, higher quality of follower. This is the post that gets you respect from people who
build MCP servers, and they're the ones who write the directory listings.

> v0.28.0 adopts the MCP `io.modelcontextprotocol/tasks` extension.
>
> We'd already hand-rolled two long-running-job protocols before the spec had one. Both now speak
> tasks too — same store underneath, so a task and a legacy poll can't disagree. Old clients keep
> working. Permanently.

**Reply:**
> The subtle one: a job that *failed* is `completed` with `isError:true`, not `failed`. `failed` is
> reserved for a JSON-RPC error during execution — reporting a dead vendor call as `failed` tells the
> client the protocol broke, not the task.

---

### Mon 2026-09-14 — ★ ANCHOR THREAD #2 · the 38 skills / context-window argument

Full copy in §3. Targets the AI-tooling audience specifically (`marketing.md` audience #2) — the
"MCP tool bloat" pain is something they feel weekly.

---

### Tue 2026-09-15 — Game AI · 230 actions, the deepest namespace after meshes

**Media:** behavior tree built from a spec, then the enemy actually fighting back in PIE.

> "Give this enemy a patrol → investigate noise → chase → melee behaviour tree."
>
> Behaviour trees, state trees, EQS, smart objects, perception — all build-from-spec. 230 actions,
> the deepest game-AI tooling on any MCP server.
>
> Then it plays the game to check the enemy fights back.

---

### Wed 2026-09-16 — asset generation · the "whole team" post

**Media:** montage — text-to-image concept → rigged 3D character walking → generated SFX firing in
engine. Everything landing in the content browser as real assets.

> Generated concept art, an auto-rigged 3D character, SFX, a voice line and a music track —
> imported straight into the content browser as project assets, not files in a downloads
> folder.
>
> This is the part where "the rest of your team, for $15/month" stops being a slogan.

---

### Thu 2026-09-17 — objections, answered before they're asked

No media. Plain text, honest, no hedging. This post exists so that the first Reddit/HN thread has
something to quote.

> Fair questions we get, answered straight:
>
> Closed source? Yes — the subscription is what funds full-time work on it.
> Token metering? None. Bring your own AI, use all of it.
> Trial? 7 days, no credit card, ever.
> Phones home? Only to check the licence.
>
> $14.99/mo.

**Reply:**
> Runs as a local HTTP server on loopback. Your project, your source and your prompts never leave
> your machine — Shovel isn't in the path between you and your AI provider.

---

### Fri 2026-09-18 — two-week wrap + forward CTA

**Media:** 30-second cut of the fortnight's best 4 clips, back to back, no narration.

> Two weeks of Shovel, in 30 seconds: terrain from a sentence, an AI that plays the game to prove its
> own work, a crash fixed before the dialog closed.
>
> UE 5.7 and 5.8, Windows and macOS. 7 days free, no card.
>
> What should it try to build next?

**Reply (the only hard-CTA post of the fortnight):**
> shovel.to — 1,750+ editor actions, 38 Claude Code skills, zero dependencies. Reply with the hardest
> thing you think it can't do and I'll film the attempt.

---

## 3. The two anchor threads, written out

### Thread #1 — Mon 2026-09-07 — "Every domain, one plugin" (pin this)

**1/** *(45s clip: prompt → Blueprint graph builds itself → auto-layout tidies it → PIE proof)*
> I put an MCP server inside Unreal Engine.
>
> Not a wrapper around a dozen actions — 1,750+ editor actions across 35+ namespaces, covering every
> domain in the engine. Claude Code or Cursor points at your project and builds. 🧵

**2/** *(still: the skills grid)*
> The scale, honestly: Meshes & level design 259 actions. Game AI 230. Animation 205. GAS 135.
> Niagara 129. Blueprints 126. UMG 124. Audio 98. Landscape 34.
>
> Every one of them is a real editor operation, not a prompt template.

**3/** *(clip: Blueprint graph assembling + auto-layout)*
> Blueprints build from a JSON spec — whole node graphs, variables, components, interfaces, CDO
> properties, DataTables, timelines.
>
> A Sugiyama auto-layout engine tidies the result, so AI-generated graphs actually look like a human
> made them.

**4/** *(clip: symbol check rejecting a hallucinated call)*
> Hallucinated engine calls die before the compiler sees them. It batch-verifies every symbol first —
> does this class exist, does this method exist on it, what's the exact overload, is it deprecated —
> against an index of 960,000+ engine symbols. Works with the editor closed.

**5/** *(clip: PIE assertions running)*
> Then the part that matters: it proves the work. One PIE session, typed assertions on real runtime
> state — GAS attributes, AI blackboard keys, live UMG text — sampled each frame, deterministic
> pass/fail.
>
> Assert on state, not screenshots.

**6/** *(clip: crash → dump → fix → restart)*
> And when the editor dies, a fatal-error hook has already written the dump. Your agent reads it over
> MCP while the crash dialog is still up, fixes the cause, and restarts the editor itself.

**7/** *(no media — the link tweet)*
> Pure C++ with an embedded HTTP server. Nothing else to install, no token metering — bring your own
> AI.
>
> UE 5.7 / 5.8, Windows + macOS. 7-day trial, no credit card:
> shovel.to

---

### Thread #2 — Mon 2026-09-14 — "38 skills, and why your context window survives them"

**1/**
> Most MCP servers dump 200 tool schemas into your model's context and call it integration. Then you
> wonder why the agent got dumber.
>
> Shovel exposes 1,750+ actions and stays small. Here's the trick. 🧵

**2/**
> One query tool per domain, namespace dispatch underneath. The model sees a handful of entry points,
> not seventeen hundred schemas. Capability stays massive, the tool list stays short.
>
> `shovel_discover()` — one call and it knows everything it can do.

**3/**
> On top of that: 38 bundled Claude Code skills. Domain playbooks that teach the model how each part
> of the engine actually works — the gotchas, the perf budgets, the verification steps. It isn't
> learning Niagara the hard way on your project.

**4/**
> Code & Pipeline (12) · World Building (5) · Art & VFX (5) · Animation & Cinematics (3) ·
> Gameplay & AI (6) · UI & Audio (4) · AI Asset Generation (3).
>
> Reference skills sit alongside the action skills — PBR rules, particle budgets, HLSL gotchas.

**5/**
> When the 1,750 don't cover something, your AI writes the missing tool itself: a Python function
> that registers as a live, schema-validated MCP tool in the same session.
>
> No rebuild. No editor restart. The toolbox grows itself.

**6/**
> Plus an escape hatch — one passthrough action that runs Python straight in the editor's
> environment, for the corner of the API nobody's wrapped yet. The typed surface ends somewhere; the
> work doesn't have to.

**7/**
> Works with Claude Code, Cursor, Cline, anything that speaks MCP. Pure C++, zero dependencies.
>
> shovel.to

---

## 4. Reusable plays — run these daily, they cost nothing

These matter more than the calendar for a cold account. The scheduled post is the anchor; these
are how anyone finds it.

- **Reply-with-a-clip.** Search `unreal mcp`, `claude code unreal`, `cursor unreal`, `UE5 AI` daily.
  When someone asks whether AI can do a specific UE thing, reply with a 15-second clip of Shovel
  doing exactly that. No pitch, no link — the profile is the pitch. This is the single highest-yield
  activity on this list.
- **The dare.** "Reply with the hardest thing you think it can't do and I'll film the attempt."
  Then actually film them. Each one is a free post with a built-in audience of one guaranteed
  interested person. Run this weekly.
- **Quote-tweet targets**: @UnrealEngine (5.8 MCP), Epic Dev Community posts, MCP spec releases,
  Anthropic/Claude Code feature launches, and any viral "AI built a game" clip — where the honest
  reply is "here's what that looks like with editor access."
- **Build in public.** Every release gets a post — v0.29 changelog highlights, one clip of the
  headline feature. The releases registry already knows when a build lands (`Downloads::forget()` is
  the natural hook, `marketing.md` backlog #2).
- **Amplify creators.** The moment a seeded creator (`outreach-templates.md` §10.1) posts anything,
  quote it. Never let a mention go unquoted.
- **Don't** auto-DM new followers, don't reply-guy under big accounts with a link, don't buy
  engagement. This audience notices and it's unrecoverable.

---

## 5. Claim sheet — keep the copy honest

Anything in a tweet should be checkable against this table. `SkillData.php` is the source of truth;
when it changes, this table and `/license/` change with it.

| Claim | Value | Source |
|---|---|---|
| Editor actions | 1,750+ | `SkillData::ACTION_COUNT` |
| MCP namespaces | 35+ | `SkillData::NAMESPACE_COUNT` |
| Claude Code skills | 38 | `SkillData::SKILL_COUNT` |
| External dependencies | 0 | pure C++ + embedded HTTP server |
| Current release | v0.28.0 (2026-08-23) | `GET /wp-json/shovel/v1/releases` |
| Engines | UE 5.7, UE 5.8 | same |
| Platforms | Win64, macOS | same — **Linux is empty, don't claim it** |
| Download size | ~16 MB | same |
| Price | $14.99/mo | `/license/` |
| Trial | 7 days, no credit card | `trial_days` setting (default 7) |
| MCP endpoint | `localhost:9417/mcp` | homepage step 2 |
| Engine symbol index | 960,000+ | `unreal-cpp` skill body |
| Biggest namespaces | meshes 259 · game AI 230 · animation 205 · GAS 135 · Niagara 129 · Blueprints 126 · UMG 124 · audio 98 · debugging 77 · materials 66 · Logic Driver 66 · landscape 34 | `SkillData.php` per-skill counts |
| Category totals | Code 238 · World 316 · Art/VFX 195 · Anim 226 · Gameplay/AI 462 · UI/Audio 243 · Asset gen 14+ | `SkillData.php` |
| Seats per licence | **verify in production before tweeting** | `seat_limit` setting, default 3 |

**Never claim**: Linux support, a Fab listing, a Discord (none exists yet), customer counts, or
anything about competitors' internals you haven't personally run.

---

## 6. What to measure

Two weeks is enough to learn format, not to judge the channel. Track:

- **Per-post**: video completion rate (the only metric that predicts reach on X), profile visits,
  link clicks. Impressions are vanity — completion and profile visits are the signal.
- **Which clip type wins**: crash-fix vs. PIE-proof vs. terrain vs. setup-speed. Whichever it is,
  the next fortnight is four more of those.
- **Funnel**: UTM'd sessions → account signups → trials minted → paid. Until download counting
  ships (backlog #1) you're measuring signups, not downloads — signups are still a real number.
- **Reply quality**: how many of the daily reply-with-a-clip plays produced a follow or a trial.
  Track manually; it's usually the biggest source and the last one anyone attributes.

At the end of the fortnight, the decision to make is whether a clip can be produced reliably
enough to sustain 3–4 posts a week. If yes, X becomes a real channel and the YouTube cadence in
`marketing.md` §3A is the next build. If no, the effort belongs in the MCP directory listings
(§10.2) instead — those pay off without a content treadmill.

---

*Related: `marketing.md` (positioning, channels, backlog) · `outreach-templates.md` (creator
seeding) · `themes/shovel/classes/SkillData.php` (claim source of truth) · plugin `README.md`
(release + licensing mechanics).*
