# Round-screen UI concept

Open [the offline concept preview](round-screen-concept.html) in a browser. It uses mock data and shows all three screens side by side when space allows.

The first prototype targets two round touch displays, 480 × 480 and 466 × 466, with shared sports-watch-inspired pages. Each page answers one question:

| Page | Layout |
| --- | --- |
| Quota | Show remaining quota as both an outer arc and a large central percentage. Put the reset countdown beneath it; do not add a second ring. |
| Account | Stack PayGo balance and current session count in two rows so both values have enough room. |
| Requests | Place the 24-hour chart across the widest part of the circle. Show the total and the peak per two-hour bucket below it. |

Start on Quota. Swipe left or right between pages without automatic rotation. Add model usage and allocation later on a separate page. Do not assume provider data is available yet; keep the first UI usable with mock data.

See the [supported hardware targets](../hardware/supported-boards.md) for board differences and bring-up tests.

The [prism aquarium design](prism-aquarium-design.md) covers the 240 × 240 LCD and tap interaction on the 1.3-C.
