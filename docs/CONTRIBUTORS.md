# Who contributed what

This is a fork of [GRIDLOCK '02](https://github.com/OminousIndustries/gridlock-02). This page says who made the game, who made this version, and whose work or ideas are in it. As of 26 December 2026; the commit log has the details.

## The game

**Bijan Bowen** ([OminousIndustries](https://github.com/OminousIndustries)) made GRIDLOCK '02: the New York map, skating, driving, traffic, police, the twelve jobs, music and drawing, in one large file, and put it into the public domain. Everything here is built on it.

## This fork

**Ryan Collingwood** ([ryancollingwood](https://github.com/ryancollingwood)) leads this fork and decides what goes into it. The code was written with **Claude**, Anthropic's AI model, which is named as co-author in the commits; 18 commits, on shop fronts, Melbourne's buildings and traffic, have Claude as their author.

What came in this way:

- the source split into parts, with rules and tests for them
- multiplayer for up to eight, with shared jobs, races and chat
- Melbourne, with its trams, quests and buildings
- levels and maps made inside the game
- Windows, through SDL 3, and Android
- many corrections, listed in the commit log and in [FINDINGS.md](FINDINGS.md)

## Taken from pull requests of the original

The original has pull requests by other people. None is merged here as a whole, because this fork has split the file that they change. Three gave this version code or an idea:

| Who | What | Where from | How it got here |
| --- | --- | --- | --- |
| [donpimponnousacondom-afk](https://github.com/donpimponnousacondom-afk) (commits as "choom") | A new coat of paint ends a stuck horn and mends the radiator | [Pull request 4](https://github.com/OminousIndustries/gridlock-02/pull/4), commit abf38c9 | The two lines of the fix, as they are |
| [Exvin2](https://github.com/Exvin2) | F11 for full screen on Windows, and the right key in the help | [Pull request 3](https://github.com/OminousIndustries/gridlock-02/pull/3) | The idea and the name `FULL_KEY`, written anew for SDL |
| donpimponnousacondom-afk | The pattern in car paint stays with the car | [Pull request 4](https://github.com/OminousIndustries/gridlock-02/pull/4), commit ea9c562 | The one expression, as it is |
| donpimponnousacondom-afk | The police do not send a wreck when somebody rings | [Pull request 5](https://github.com/OminousIndustries/gridlock-02/pull/5), commit 3ef1a17 | The idea, written anew |

Both people are co-authors of the commits with their code or idea.

## Faults noticed through pull requests

These faults were noticed while pull requests were compared with this fork. The pull requests did not report them, and their code is not used. The corrections were written here.

| Looking at | By | Led to |
| --- | --- | --- |
| [Pull request 12](https://github.com/OminousIndustries/gridlock-02/pull/12) | [nomanshabbir-NoOneDev](https://github.com/nomanshabbir-NoOneDev) | Phones keep their light start; the tape is not played before it has been made |
| [Pull request 14](https://github.com/OminousIndustries/gridlock-02/pull/14) | [freapsy](https://github.com/freapsy) | The tape again; the north Gravel Ledge; burning motorcycles; the talk that is over; the second guard |

## Read, but nothing used so far

| Pull request | By | About |
| --- | --- | --- |
| [1](https://github.com/OminousIndustries/gridlock-02/pull/1) | [migueljorgeandrade](https://github.com/migueljorgeandrade) | Linux |
| [7](https://github.com/OminousIndustries/gridlock-02/pull/7) | [donpimponnousacondom-afk](https://github.com/donpimponnousacondom-afk) | A phone with apps |
| [8](https://github.com/OminousIndustries/gridlock-02/pull/8) | [theoparis](https://github.com/theoparis) | SDL 3 |
| [11](https://github.com/OminousIndustries/gridlock-02/pull/11), [13](https://github.com/OminousIndustries/gridlock-02/pull/13) | [NanoBotAgent](https://github.com/NanoBotAgent) | Skating, a courier job, seasons, rooms |
| [16](https://github.com/OminousIndustries/gridlock-02/pull/16) | [debamitro](https://github.com/debamitro) | The source split into parts |
| [17](https://github.com/OminousIndustries/gridlock-02/pull/17) | [Rishabh-Bajpai](https://github.com/Rishabh-Bajpai) | Windows |
| [18](https://github.com/OminousIndustries/gridlock-02/pull/18) | [xDragoxboi](https://github.com/xDragoxboi) | Windows programs |

## Other people's work

- **Melbourne's map** was converted from the Minecraft world *Mini-Melbourne 2.0 (Education)*, which belongs to its authors. Check its terms before publishing anything made from it.
- **[SDL 3](https://libsdl.org)** opens the window and plays the sound on Windows and Android.
- **[stb_truetype](../third_party/stb_truetype.h)** by Sean Barrett draws the letters on Android.
- **The fonts** in [fonts](../fonts) are for Android: Anton, Arvo, Barlow Condensed, Cabin Sketch, Fira Sans, Fira Sans Condensed, IBM Plex Mono, Kaushan Script, Marcellus SC and Permanent Marker. Their makers and terms are in [fonts/licences](../fonts/licences).

## When you take something from elsewhere

- Say in the commit message whose it is, which pull request and commit it comes from, and whether you took code or only an idea.
- Name the author with a `Co-Authored-By` line if you took code. Use the name and address of their own commit.
- Write "pull request 4 of OminousIndustries/gridlock-02". The short form with `#` leaves a mark in the other project.
- Add a line to this page.
