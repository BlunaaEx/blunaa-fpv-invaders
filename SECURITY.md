# Security

**Supported:** the newest [release](https://github.com/BlunaaEx/blunaa-fpv-invaders/releases). There are no
corrections for older ones.

**Found a weakness?** Please do not describe it in a public issue.

1. [Report it privately](https://github.com/BlunaaEx/blunaa-fpv-invaders/security/advisories/new) (Security →
   Report a vulnerability). Only the owner sees it.
2. If that page is not there: open an issue that says only that you have a security report, without details.

This is a hobby project of one person: there is no promised time for an answer.

**What counts here**
- The game harms the goggles or leaves something behind on them, reads or changes what is not its own, or sends
  something to the drone.
- A prepared music or settings file makes it do something else than play it or refuse it.
- The web page, the workflows or the release archive could be changed by somebody else.

**What belongs elsewhere:** tinkerglass itself → [tinkerglass](https://github.com/tinkerglass-org/tinkerglass);
the goggles and the drone → DJI.

**Check a download:** every release archive is signed by the workflow that built it:

    gh attestation verify tinkerglass-mod.zip --repo BlunaaEx/blunaa-fpv-invaders
