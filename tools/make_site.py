#!/usr/bin/env python3
"""The aikellogg.com/deep-light/ page: download, how it plays, install, every creature (from tools/creatures.json).

Copyright (C) 2026 Patrick Kellogg (aikellogg.com). MIT, as the app.

  make_site.py SITE_PUBLIC_DIR FWSC SOUND.wav
"""
import html, json, shutil, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
out_root, fwsc, sound = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
OUT = out_root / "deep-light"
(OUT / "img").mkdir(parents=True, exist_ok=True)
(OUT / "audio").mkdir(exist_ok=True)
FW = "DEEP-LIGHT-1.0.fwsc"
VIDEO = "wIF3z48Wtm4"  # YouTube id of the Deep Light video
shutil.copy(fwsc, OUT / FW)
kb = round((OUT / FW).stat().st_size / 1024)
subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(sound), "-ac", "2", "-b:a", "160k",
                str(OUT / "audio" / "fm1-deep-light.mp3")], check=True)
shots = {"humboldt": "real-humboldt.png", "cockeyed": "real-cockeyed.png", "ejelly": "real-ejelly.png",
         "seafirefly": "real-seafirefly.png"}
src = Path("/Volumes/TOSHIBA USB/video-builds/deep-light/build/fw")
for a, b in [("02-humboldt.png", "real-humboldt.png"), ("03-cockeyed-squid.png", "real-cockeyed.png"),
             ("05-ejelly.png", "real-ejelly.png"), ("04-sea-firefly.png", "real-seafirefly.png"),
             ("01-list.png", "list.png"), ("07-info.png", "info.png"), ("08-quiz.png", "quiz.png"),
             ("09-deep-sea.png", "deep-sea.png")]:
    shutil.copy(src / a, OUT / "img" / b)
light = Path.home() / "claude-apps/deep-light/out/lightshow.html"
if light.exists():
    shutil.copy(light, OUT / "lightshow.html")

cre = json.loads((HERE / "tools/creatures.json").read_text())["creatures"]
E = html.escape
HOW = {"MEASURED": "#3fd18a", "PARTLY MEASURED": "#e8c547", "ESTIMATED": "#ff9a6a"}
items = []
for i, c in enumerate(cre, 1):
    items.append(f"""  <article class="cre" id="k{i}">
    <div class="key">Key {i}</div>
    <h3>{E(c['short'].title())}</h3>
    <p class="latin"><i>{E(c['latin'])}</i></p>
    <p>{E(c['light'])}</p>
    <dl><dt>Where it lives</dt><dd>{E(c['where'])}</dd>
    <dt>How we know</dt><dd><span class="how" style="background:{HOW.get(c['how'], '#888')}">{E(c['how'])}</span> {E(c['howlong'])}</dd>
    <dt>Source</dt><dd>{E(c['source'])}</dd></dl>
  </article>""")
index = "".join(f'<li><a href="#k{i}">{E(c["short"].title())}</a></li>' for i, c in enumerate(cre, 1))

page = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>BIG SCREEN DEEP LIGHT: sea creatures' lights and songs on the FM-1</title>
<meta name="description" content="19 real deep-sea light displays, from Edith Widder's research and others, on the M-VAVE FM-1: each key a creature, its lights on a glowing ring, its song, what it means. Free to download.">
<link rel="icon" href="/favicon.svg">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow+Semi+Condensed:wght@500;600;700;800&family=Source+Sans+3:wght@400;600&display=swap">
<style>
:root{{--bg:#030b16;--panel:#0a1a2c;--fg:#e4efff;--muted:#9fb3d1;--line:#1c3350;--accent:#5cc8ff;--gold:#ffd27a;
  --display:"Barlow Semi Condensed","Arial Narrow",system-ui,sans-serif;--body:"Source Sans 3",system-ui,-apple-system,sans-serif;color-scheme:dark}}
body{{margin:0;background:radial-gradient(ellipse at top,#08213a,var(--bg) 60%);color:var(--fg);font:18px/1.55 var(--body)}}
.wrap{{max-width:1040px;margin:0 auto;padding:2rem max(16px,env(safe-area-inset-left)) 4rem}}
h1,h2,h3{{font-family:var(--display);line-height:1.1;margin:0}}
h1{{font-size:clamp(2.4rem,6.5vw,4.2rem);font-weight:800;color:var(--accent);text-shadow:0 0 24px #1d8fd0}}
h2{{font-size:1.9rem;margin:2.2rem 0 .8rem;color:var(--accent)}}
a{{color:var(--accent)}} .home{{font-family:var(--display);text-decoration:none}}
.lede{{font-size:1.25rem;color:var(--muted);max-width:62ch;margin:.8rem 0}}
.dl{{display:grid;gap:.6rem;background:var(--panel);border:2px solid var(--accent);border-radius:14px;padding:1.1rem 1.2rem;max-width:62ch;margin:1rem 0}}
.dl a.big{{display:inline-block;text-align:center;background:var(--accent);color:#03101e;font-family:var(--display);font-weight:800;font-size:1.8rem;text-decoration:none;padding:.75rem 1.4rem;border-radius:12px}}
.dl a.big:hover,.dl a.big:focus-visible{{outline:3px solid var(--fg);outline-offset:3px}}
.dl small{{color:var(--muted);font-size:.95rem}}
.note{{border-left:4px solid var(--gold);padding:.6rem 1rem;background:var(--panel);max-width:62ch}}
.shots{{display:grid;grid-template-columns:repeat(auto-fill,minmax(220px,1fr));gap:12px;margin:1rem 0}}
.shots figure{{margin:0}} .shots img{{width:100%;height:auto;border-radius:10px;border:1px solid var(--line);image-rendering:pixelated}}
.shots figcaption{{font-size:.9rem;color:var(--muted)}}
table{{border-collapse:collapse}} td{{padding:.35rem .8rem;border-bottom:1px solid var(--line);vertical-align:top}}
td:first-child{{font-family:var(--display);font-weight:700;white-space:nowrap;color:var(--accent)}}
.index{{columns:3 13rem;padding-left:1.4rem;font-family:var(--display);font-size:1.08rem}}
.cre{{padding:1.3rem 0;border-top:1px solid var(--line)}}
.cre h3{{font-size:2rem;color:var(--fg)}} .key{{font-family:var(--display);color:var(--gold);font-weight:700}}
.latin{{color:var(--muted);margin:.1rem 0 .5rem}}
dl{{display:grid;grid-template-columns:max-content 1fr;gap:.3rem 1rem;margin:.6rem 0}}
dt{{font-family:var(--display);font-weight:700;color:var(--accent)}} dd{{margin:0}}
.how{{color:#03101e;font-family:var(--display);font-weight:700;border-radius:6px;padding:.05rem .45rem}}
audio{{width:100%;max-width:480px}}
.cred{{font-size:.95rem;color:var(--muted)}}
@media (max-width:640px){{dl{{grid-template-columns:1fr}}}}
.video{{position:relative;aspect-ratio:16/9;border-radius:12px;overflow:hidden;border:1px solid var(--line);margin:1.2rem 0}}
.video iframe{{position:absolute;inset:0;width:100%;height:100%;border:0}}
</style>
</head>
<body><div class="wrap">
<a class="home" href="/">← aikellogg.com</a>
<h1>BIG SCREEN DEEP LIGHT</h1>
<p class="lede">19 real light displays from the deep sea on the M-VAVE FM-1, from Edith Widder's research and others: one creature on each key. Press a key and its lights glow on a ring, timed to the real animal, the whole screen pulses with its glow, and it plays the creature's song. Squids, jellies, glowing plankton, the sea firefly's courtship code, and the giant squid's lure.</p>
<div class="dl">
<a class="big" href="{FW}" download>⬇ Download Deep Light</a>
<small>{FW} · {kb} KB · free · install it with M-Flasher (<a href="#install">below</a>) · shows big in <a href="/#/make-big-screen">FM-1 Big Screen</a></small>
</div>
<h2>Watch it</h2>
<p>Squid songs from real light displays, the light dialect question, and Deep Light on the real FM-1 (6 minutes).</p>
<div class="video"><iframe src="https://www.youtube-nocookie.com/embed/{VIDEO}" title="Deep Light: squid songs from real light displays" allow="encrypted-media; picture-in-picture; fullscreen" allowfullscreen loading="lazy"></iframe></div>
<h2>Hear it</h2>
<p>The real FM-1 running Deep Light: the Humboldt squid, the cock-eyed squid, Widder's e-jelly lure and the sea firefly.</p>
<audio controls preload="none" src="audio/fm1-deep-light.mp3"></audio>
<p>Or watch the lights and hear the songs in your browser: <a href="lightshow.html">the Deep Light light show</a>.</p>
<div class="shots">
<figure><img src="img/real-humboldt.png" alt="FM-1 screen: key 13, Humboldt squid, a ring of blue lights" width="480" height="480" loading="lazy"><figcaption>Humboldt squid (from the real FM-1)</figcaption></figure>
<figure><img src="img/real-cockeyed.png" alt="FM-1 screen: key 14, cock-eyed squid" width="480" height="480" loading="lazy"><figcaption>Cock-eyed squid (real FM-1)</figcaption></figure>
<figure><img src="img/real-seafirefly.png" alt="FM-1 screen: key 3, sea firefly" width="480" height="480" loading="lazy"><figcaption>Sea firefly (real FM-1)</figcaption></figure>
<figure><img src="img/real-ejelly.png" alt="FM-1 screen: key 19, e-jelly lure" width="480" height="480" loading="lazy"><figcaption>Widder's e-jelly lure (real FM-1)</figcaption></figure>
<figure><img src="img/info.png" alt="FM-1 screen: an info page, how we know" width="480" height="480" loading="lazy"><figcaption>An info page</figcaption></figure>
<figure><img src="img/quiz.png" alt="FM-1 screen: the quiz, who is glowing?" width="480" height="480" loading="lazy"><figcaption>The quiz: who is glowing?</figcaption></figure>
</div>
<h2>How it plays</h2>
<table>
<tr><td>Keys 1 to 19</td><td>The creatures (the squids together on keys 11 to 18). Its lights, its song, its name on the Big Screen banner</td></tr>
<tr><td>Letters</td><td>As it plays, its light is written along the bottom: i a blink, a a flash, O a long glow, U a steady glow, X a burst, / a pause</td></tr>
<tr><td>SELECT</td><td>Seven pages, each read aloud: the light, what it means, where it lives, how we know, the source, the names, the letters. SEL reads them all</td></tr>
<tr><td>PLAY</td><td>Deep sea: creatures glow and sing around you, slow and calm</td></tr>
<tr><td>GLO</td><td>Who is glowing? A creature plays with its name hidden: press its key</td></tr>
<tr><td>ALGORITHM</td><td>The depth: reef, twilight zone, midnight zone, abyss</td></tr>
<tr><td>KNOB 1 to 4</td><td>Speed ×1, ×½, ×¼ · octaves down · echo · tone</td></tr>
<tr><td>OCT- / OCT+</td><td>The previous or next creature</td></tr>
<tr><td>EDIT · LFO · SAVE</td><td>Screen pulse on or off · key lights on or off · keep your settings</td></tr>
</table>
<h2 id="install">Install it</h2>
<ol>
<li>Download <b>{FW}</b> above.</li>
<li>Open <a href="https://github.com/jvitkauskas/m-flasher">M-Flasher</a> (free, Mac, Windows, Linux), plug in the FM-1, click <b>Download mode</b>.</li>
<li><b>Backup full flash › Save full backup</b> first. It's your way back to the firmware you have now.</li>
<li><b>Flash firmware › Choose file › {FW} › Review &amp; flash › Write.</b></li>
</ol>
<p class="note">Going back: M-Flasher › Restore full flash › your backup. Tested on a real FM-1.</p>
<h2>The creatures</h2>
<ol class="index">{index}</ol>
{chr(10).join(items)}
<h2>Credits</h2>
<p class="cred">The light displays come from published research, cited for each creature above: Edith Widder (ORCA, the Ocean Research &amp; Conservation Association) and her colleagues, and others. Facts only: no footage or figures are used, and the light scores and songs are our own. Built on Charles Vestal's fm1-base (MPL-2.0). By Patrick Kellogg, aikellogg.com.</p>
<p class="cred">Support the Patrick Kellogg Foundation for the Performing Arts: <a href="https://ko-fi.com/aikellogg">ko-fi.com/aikellogg</a></p>
</div></body></html>
"""
(OUT / "index.html").write_text(page)
print(OUT / "index.html", kb, "KB fw")
