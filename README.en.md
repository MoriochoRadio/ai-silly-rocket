<img src="docs/readme/banner_en.jpg" width="100%" alt="ai-silly-rocket, Silly Rocket. An AI learns to land your junk rocket on the moon. Solo personal project, December 2026, built with an AI coding tool (Claude). Landings go from 41% to 79% (48 silly rockets, before and after learning), 872 numbers in the two pilot networks, no server (learning runs in the browser). The picture shows a swarm of rockets exploding at the launch pad">

<div align="center">

![JavaScript](https://img.shields.io/badge/JavaScript-no_external_libraries-F7DF1E?logo=javascript&logoColor=black) ![C](https://img.shields.io/badge/C-physics_and_learning-00599C?logo=c&logoColor=white) ![WebAssembly](https://img.shields.io/badge/WebAssembly-runs_in_browser-654FF0?logo=webassembly&logoColor=white) ![Web Worker](https://img.shields.io/badge/Web_Worker-shared_training-4A6FA5) ![Node.js](https://img.shields.io/badge/Node.js-18_automated_tests-339933?logo=nodedotjs&logoColor=white) ![GitHub Pages](https://img.shields.io/badge/GitHub_Pages-deployed-222222?logo=github&logoColor=white)

**Play now → [moriochoradio.github.io/ai-silly-rocket](https://moriochoradio.github.io/ai-silly-rocket/)** (UI in Korean)

[한국어](README.md) | **English**

</div>

> [!IMPORTANT]
> A solo personal project built with an AI coding tool (Claude). The code and docs were written by AI; what I did and what AI did are listed [below](#work-split-with-ai). It is a two-dimensional toy with a shrunken Earth and moon and simplified rules, not a program for calculating real rockets.

## At a glance

<table>
<tr><th width="130" align="left">Intent</th><td>A game for watching an AI learn to land on the moon by blowing up in the very body it was given, even one with a toilet and a piano attached</td></tr>
<tr><th align="left">Period · Team</th><td>Dec 30 – 31, 2026 · solo (10 commits before this cleanup)</td></tr>
<tr><th align="left">Stack</th><td>JavaScript (no external libraries) · C compiled to WebAssembly · Canvas · Web Worker · evolution strategies · Node.js built-in test runner · GitHub Pages</td></tr>
<tr><th align="left">My role</th><td><b>Picked the game from candidates proposed by AI, created the public repository and deployed it with GitHub Pages</b></td></tr>
<tr><th align="left">Key results</th><td>Share of flights landing alive with 48 silly rockets: 41% before learning, <b>79%</b> after 250 more generations on each rocket (20% for a rule-based autopilot)<br>Simply flying 1,000 rockets of each kind not used in training: <b>60%</b> landed for the sensible ones, <b>39%</b> for the silly ones<br>The pilot is a neural network pair of <b>872 numbers</b> (one for launch, one for landing)</td></tr>
</table>

<p align="center"><a href="#1-why-i-built-it">Why I built it</a> · <a href="#2-what-it-does">What it does</a> · <a href="#3-how-i-built-it">How I built it</a> · <a href="#4-results-and-limits">Results and limits</a> · <a href="#5-review">Review</a> · <a href="#code-and-running-it">Code and running it</a></p>

## 1. Why I built it

I started by picking one of the game candidates proposed by AI. It is a game where the learning itself is visible and failure is also something to watch.

| Problem | Today | This project |
|---|---|---|
| **Learning&nbsp;is&nbsp;hidden** | Often only the finished AI is shown | The swarm on screen is the actual practice flights of the moment, and scores for six stages can be seen rising |
| **Every&nbsp;body&nbsp;differs** | A pilot that learned a single fixed body has trouble with other shapes | The network decides what to tell the whole body, and each part interprets it by its own position and force |
| **Why&nbsp;it&nbsp;fails** | It is unclear whether the body is hopeless or the pilot has not learned enough | A checklist assumes a perfect pilot, calculates thrust and fuel, and first says whether the body can make it |

## 2. What it does

Drag any of 24 parts together and press launch, and the pilots learn by flying and exploding in that body.

<img src="docs/readme/screens_en.jpg" width="100%" alt="Three game screens. 1 Build: a rocket with a blanket roll, umbrellas and a toilet on a chalkboard grid, the parts list in the middle, and a checklist on the right saying the body can just about land on the moon, 12.2 tonnes, silliness 42. 2 Launch: a swarm still in training explodes at the launch pad under big comic lettering. 3 Moon landing: a rocket stands on a moon that looks like puffed rice while confetti falls">

<p align="center"><sub>1 was taken from the deployed page on 2026-12-31. 2 and 3 are game scenes that were already in the repository.</sub></p>

| If you want to | What you can do |
|---|---|
| **Build** | Attach parts yourself or press "아무렇게나" (anything goes). The daily box sets three required parts and a budget each day |
| **Watch** | Choose the trainee, which has practiced beforehand, or the newborn, which knows nothing, and watch it learn from leaving the pad to landing upright |
| **Compete** | Fly the same rocket yourself against the AI |
| **Collect and send** | Landed rockets and big explosions stay in an album, and a rocket can be sent as a single link |

<details>
<summary>Controls</summary>

When flying yourself, turn with the left and right arrows, fire with the up arrow, and drop the lower stage with Space. On a phone, use the on-screen buttons.
</details>

## 3. How I built it

Physics and learning are written in C and run in the browser as WebAssembly. The learning method is evolution strategies: fly 32 twins that are slight variations of the current pilot, move toward the ones that did well, and repeat every generation.

```mermaid
flowchart LR
    R[Pick the game<br/>from AI's candidates] --> A[Build<br/>24 parts]
    A --> B[Checklist<br/>thrust and fuel]
    B --> C[32 twins fly<br/>physics 50 times a second]
    C --> D[Score<br/>height · attitude · distance · landing]
    D --> E[Move the average toward the best<br/>evolution strategies]
    E --> C
    E --> T[Test on unseen rockets<br/>1,000 each, 48 each]
    E --> P[Deploy<br/>GitHub Pages]
    classDef mine fill:#FFFFFF,stroke:#C8322B,stroke-width:3px,color:#C8322B
    classDef plain fill:#FFFFFF,stroke:#9AA0A8,stroke-width:1px,color:#2B3038
    class R,P mine
    class A,B,C,D,E,T plain
```

<p align="center"><sub>Thick red border = steps I did · gray = parts made with the AI coding tool (Claude)</sub></p>

- **Given, not learned:** the pilot's inputs include a formula for the force needed to stop from here. The way commands reach each part is also a designed structure, so the pilot does not have to discover which engine turns the rocket which way.
- **Scores and practice order:** points are given not only for landing but also for height, attitude, distance to the moon, fuel left and staying still after touchdown. Splitting launch from landing and practicing easy landings first are also rules set in advance, not something it found by itself.
- **Extra help for the newborn only:** more points for saving fuel, fuel topped up in easy practice, and a restart from a copy of the launch network if the landing network is stuck for 60 generations. The full list is under [help given](docs/how-it-works.md#배우기를-도와준-것) (Korean).

### Work split with AI

| | Work |
|---|---|
| **AI&nbsp;coding&nbsp;tool** | Game candidates, rule design, code for physics, learning and screens, training the trainee, measurements, pictures and docs, and this README cleanup. All 10 commits carry a Claude co-author line |
| **Me** | Picked this game from AI's candidates, created the public repository and deployed it with GitHub Pages |

<table>
<tr><th width="90" align="left">Situation</th><td>The first checklist assumed that a firework's thrust can be turned down at will. It therefore put 782 more bodies that cannot make it under "can land", and such rockets were mixed into the tests that measured the results.</td></tr>
<tr><th align="left">Action</th><td>The calculation now accounts for fireworks that cannot be throttled once lit, staying still after touchdown earns more points, and everything was measured again on new rockets (commit <code>1667699</code>).</td></tr>
<tr><th align="left">Result</th><td>Scores for silly rockets rose a lot, but only because hopeless bodies left the test. On the same 48 rockets the trainee was almost unchanged (95% and 96% for silly ones), and the docs say so.</td></tr>
</table>

## 4. Results and limits

Measured on December 30 and 31, 2026. Only random rockets that can land on the moon by calculation were used, and the values are the share landing alive. The 1,000-rocket test flies each once; the 48-rocket test averages 40 flights each.

| Item | Sensible | Silly |
|---|---|---|
| 1,000&nbsp;unseen&nbsp;rockets&nbsp;each | Trainee **60%**, rule-based autopilot 27% | Trainee **39%**, autopilot 23% |
| Learning&nbsp;on&nbsp;the&nbsp;spot,&nbsp;48&nbsp;each | 66% to **90%** (autopilot 21%) | 41% to **79%** (autopilot 20%) |
| Never&nbsp;landed&nbsp;once | 4 of 48 | 9 of 48 |
| Newborn&nbsp;pilot,&nbsp;32&nbsp;each | 12 rockets landed at least once | 11 rockets |

Running the 1,000-rocket test again for this cleanup gave the trainee 62 – 64% and 39 – 40%. Changing the compiler alters the flights slightly, and the numbers move by about this much. The **8** physics and learning tests that need no install pass (`node --test`, Node 22, 2026-12-31); the 10 page tests need an install and were not run.

> [!WARNING]
> **Limits:** The two halves of the 48-rocket test, 24 each, differed quite a bit (72% and 86% for silly ones), so read it as a rough figure. The checklist is sometimes wrong too. Of 1,695 bodies said to run out of fuel on the way, 147 (9%) went well beyond the calculation, for example by shedding parts and getting lighter. Earth and moon stand still and there are no orbits. The win rate of people against the AI, the speed on real phones and slow computers, and the sound have not been checked.

## 5. Review

The most useful step was comparing on the same rockets again when the scores rose, to see whether the pilot had improved or the test had become easier. A pilot with 22 inputs was also trained, but it did worse than the old one after learning on the spot, so it was not used.

**If I did it again**, I would measure on more rockets and record the win rate of people against the AI from the start. Both are left as gaps in the [measurements](docs/measurements.md) (Korean).

## Code and running it

| Location | Contents |
|---|---|
| [`src/`](src) | Physics, learning and checklist in C (`rocket.c`, `learn.c`, `budget.c`), and code for screens, building and workers |
| [`native/`](native), [`tools/`](tools) | Training and measuring programs, the WebAssembly build |
| [`data/`](data) | The 872 numbers of the pilot trained beforehand |
| [`tests/`](tests) | 8 physics and learning tests, 10 page tests |

```bash
git clone https://github.com/MoriochoRadio/ai-silly-rocket.git
cd ai-silly-rocket
python3 -m http.server 8080        # open http://localhost:8080 in a browser
node --test tests/sim.test.cjs     # the 8 tests that need no install
```

Playing needs no install and no build. The page tests need `npm install`, and rebuilding after changing the C code needs `npm run build` with clang and lld.

## More

| Document | Contents |
|---|---|
| [How&nbsp;it&nbsp;works](docs/how-it-works.md) | The simplified world, the pilot, how it learns, the help it gets (in Korean) |
| [Measurements](docs/measurements.md) | Scores by stage, the newborn pilot, when the checklist is wrong (in Korean) |
| [Previous&nbsp;README](docs/프로젝트_기록.md) | The entire README up to 2026-12-31 (in Korean) |

<sub>No outside AI service and no external data · fonts Bagel Fat One and Silly Sans, a subset of IBM Plex Sans KR under a new name (both OFL) · code [MIT License](LICENSE) · third-party material [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md)</sub>
